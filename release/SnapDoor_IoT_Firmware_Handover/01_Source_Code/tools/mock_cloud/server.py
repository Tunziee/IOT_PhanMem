"""SnapDoor IoT — Mock Cloud (CHỈ DÙNG KIỂM THỬ CỤC BỘ).

Mô phỏng hai ingress độc lập theo docs/API_CONTRACT.md (bản nháp):
  - "firebase" (kênh chính)   — mặc định cổng 8081
  - "supabase" (kênh dự phòng) — mặc định cổng 8082
Mỗi provider có trạng thái và lỗi cấu hình ĐỘC LẬP.

KHÔNG phải backend Cloud chính thức. Không lưu ảnh thật ra đĩa (chỉ giữ SHA-256
và kích thước trong RAM). Chỉ lắng nghe 127.0.0.1. Token trong fixtures là token
giả dành riêng cho mock (tiền tố "MOCK-ONLY-"); firmware production không được
chấp nhận chế độ này (xem include/config.h: SNAPDOOR_ALLOW_INSECURE_MOCK).

Chạy:
    python -I tools/mock_cloud/server.py
    python -I tools/mock_cloud/server.py --scenario tools/mock_cloud/scenarios/S02_firebase_fail_supabase_ok.json
    python -I tools/mock_cloud/server.py --tls-cert cert.pem --tls-key key.pem

Điều khiển (không cần token, chỉ localhost):
    GET  /__mock/state            trạng thái provider
    POST /__mock/fault            {"fault": "http_503", "endpoints": ["*"], "remaining": null, "delay_s": 0}
    POST /__mock/fault            {"fault": null}            -> tắt lỗi
    POST /__mock/commands         {"device_id": "SD001", "type": "TEST_BUZZER", "expires_in_s": 60}
    POST /__mock/reset            xóa event/heartbeat/lệnh, tắt lỗi
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import socket
import ssl
import sys
import threading
import time
import uuid
from datetime import datetime, timedelta, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent
FIXTURES = HERE / "fixtures"

# ---- Danh mục lỗi hỗ trợ -----------------------------------------------------
HTTP_FAULTS = {f"http_{c}": c for c in (400, 401, 403, 404, 409, 413, 429, 500, 503)}
SPECIAL_FAULTS = {
    "connect_timeout",    # nhận kết nối nhưng không đọc/không trả lời, rồi đóng (xem README: giới hạn mô phỏng)
    "response_timeout",   # xử lý bình thường nhưng trả lời sau delay_s
    "invalid_json",       # trả 200 với thân JSON hỏng
    "token_expired",      # 401 + error=token_expired
    "lost_ack",           # LƯU dữ liệu rồi đóng kết nối, không gửi phản hồi
    "duplicate_command",  # trả mỗi lệnh 2 lần và trả lại cả lệnh đã ACK
    "expired_command",    # trả lệnh với expires_at trong quá khứ
    "invalid_config",     # trả cấu hình sai kiểu/ngoài giới hạn/version cũ
}
ALL_FAULTS = set(HTTP_FAULTS) | SPECIAL_FAULTS
ENDPOINTS = {"config", "heartbeat", "event_image", "event_meta", "commands", "ack", "*"}

EVENT_ID_RE = re.compile(r"^[A-Za-z0-9_-]{1,64}$")
EVENT_TYPES = {"DOOR_OPEN", "BOOT_OPEN", "TEST_CAPTURE"}
IMAGE_STATUSES = {"OK", "ERROR", "NONE"}
ACK_STATUSES = {"EXECUTED", "FAILED", "REJECTED"}
DEFAULT_MAX_IMAGE_BYTES = 512 * 1024
DEFAULT_MAX_JSON_BYTES = 16 * 1024


def utcnow() -> datetime:
    return datetime.now(timezone.utc)


def iso(dt: datetime) -> str:
    return dt.isoformat().replace("+00:00", "Z")


def load_json(path: Path) -> Any:
    return json.loads(path.read_text(encoding="utf-8"))


class FaultError(ValueError):
    pass


class ProviderState:
    """Trạng thái một provider mô phỏng. Mọi truy cập qua self.lock."""

    def __init__(self, name: str, devices: dict, max_image_bytes: int = DEFAULT_MAX_IMAGE_BYTES):
        self.name = name
        self.lock = threading.Lock()
        self.devices_fixture = devices
        self.max_image_bytes = max_image_bytes
        self.reset()

    def reset(self) -> None:
        self.devices = json.loads(json.dumps(self.devices_fixture))
        self.events: dict[str, dict] = {}
        self.images: dict[str, dict] = {}
        self.heartbeats: list[dict] = []
        self.commands: dict[str, dict] = {}
        self.acks: dict[str, dict] = {}
        self.request_log: list[dict] = []
        self.fault: dict | None = None

    # -- lỗi ---------------------------------------------------------------
    def set_fault(self, spec: dict | None) -> None:
        if not spec or spec.get("fault") is None:
            self.fault = None
            return
        name = spec["fault"]
        if name not in ALL_FAULTS:
            raise FaultError(f"unknown fault {name!r}; allowed: {sorted(ALL_FAULTS)}")
        endpoints = spec.get("endpoints", ["*"])
        bad = [e for e in endpoints if e not in ENDPOINTS]
        if bad:
            raise FaultError(f"unknown endpoints {bad}; allowed: {sorted(ENDPOINTS)}")
        remaining = spec.get("remaining")
        if remaining is not None and (not isinstance(remaining, int) or remaining < 1):
            raise FaultError("remaining must be a positive integer or null")
        self.fault = {
            "fault": name,
            "endpoints": endpoints,
            "remaining": remaining,
            "delay_s": float(spec.get("delay_s", 0)),
        }

    def take_fault(self, endpoint: str) -> dict | None:
        """Trả lỗi áp dụng cho endpoint và giảm bộ đếm; hết lượt thì tự khôi phục."""
        f = self.fault
        if not f or ("*" not in f["endpoints"] and endpoint not in f["endpoints"]):
            return None
        applied = dict(f)
        if f["remaining"] is not None:
            f["remaining"] -= 1
            if f["remaining"] <= 0:
                self.fault = None
        return applied

    def snapshot(self) -> dict:
        return {
            "provider": self.name,
            "fault": self.fault,
            "events": self.events,
            "images": self.images,
            "heartbeat_count": len(self.heartbeats),
            "last_heartbeat": self.heartbeats[-1] if self.heartbeats else None,
            "commands": self.commands,
            "acks": self.acks,
            "request_count": len(self.request_log),
        }


def make_handler(state: ProviderState):
    class Handler(BaseHTTPRequestHandler):
        server_version = "SnapDoorMockCloud/0.1 (MOCK ONLY)"
        protocol_version = "HTTP/1.1"

        def log_message(self, fmt, *args):  # yên lặng; xem /__mock/state
            pass

        # -- tiện ích ----------------------------------------------------------
        def _send(self, code: int, body: Any = None, headers: dict | None = None, raw: bytes | None = None):
            payload = raw if raw is not None else (b"" if body is None else json.dumps(body).encode("utf-8"))
            self.send_response(code)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(payload)))
            self.send_header("X-Mock-Provider", state.name)
            for k, v in (headers or {}).items():
                self.send_header(k, v)
            self.end_headers()
            self.wfile.write(payload)

        def _drop(self):
            """Đóng kết nối không gửi phản hồi (mất ACK / treo)."""
            self.close_connection = True
            try:
                self.connection.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass

        def _read_body(self, limit: int) -> bytes | None:
            length = int(self.headers.get("Content-Length") or 0)
            if length > limit:
                # Đọc bỏ để giữ kết nối sạch rồi trả 413.
                remaining = length
                while remaining > 0:
                    chunk = self.rfile.read(min(65536, remaining))
                    if not chunk:
                        break
                    remaining -= len(chunk)
                return None
            return self.rfile.read(length) if length else b""

        def _auth(self, device_id: str | None) -> tuple[str | None, tuple[int, dict] | None]:
            auth = self.headers.get("Authorization", "")
            if not auth.startswith("Bearer "):
                return None, (401, {"error": "missing_token"})
            token = auth[len("Bearer "):]
            for dev_id, dev in state.devices.items():
                if dev["token"] == token:
                    if dev.get("token_expired"):
                        return None, (401, {"error": "token_expired"})
                    if device_id is not None and dev_id != device_id:
                        return None, (403, {"error": "forbidden_device"})
                    return dev_id, None
            return None, (401, {"error": "invalid_token"})

        def _route(self, method: str):
            path = self.path.split("?", 1)[0]
            m = re.fullmatch(r"/api/devices/([^/]+)/(config|heartbeat|commands)", path)
            if m:
                ep = m.group(2)
                ok = (ep == "config" and method == "GET") or (ep == "heartbeat" and method == "POST") or \
                     (ep == "commands" and method == "GET")
                return (ep, m.group(1)) if ok else (None, None)
            m = re.fullmatch(r"/api/events/([^/]+)/image", path)
            if m and method == "PUT":
                return "event_image", m.group(1)
            m = re.fullmatch(r"/api/events/([^/]+)", path)
            if m and method == "PUT":
                return "event_meta", m.group(1)
            m = re.fullmatch(r"/api/commands/([^/]+)/ack", path)
            if m and method == "POST":
                return "ack", m.group(1)
            return None, None

        # -- điều khiển mock -------------------------------------------------
        def _admin(self, method: str, path: str):
            if method == "GET" and path == "/__mock/state":
                with state.lock:
                    return self._send(200, state.snapshot())
            body = self._read_body(DEFAULT_MAX_JSON_BYTES) or b"{}"
            try:
                data = json.loads(body or b"{}")
            except json.JSONDecodeError:
                return self._send(400, {"error": "invalid_json"})
            with state.lock:
                if method == "POST" and path == "/__mock/reset":
                    state.reset()
                    return self._send(200, {"reset": True})
                if method == "POST" and path == "/__mock/fault":
                    try:
                        state.set_fault(data)
                    except FaultError as e:
                        return self._send(400, {"error": str(e)})
                    return self._send(200, {"fault": state.fault})
                if method == "POST" and path == "/__mock/commands":
                    cid = data.get("command_id") or f"CMD-{uuid.uuid4()}"
                    now = utcnow()
                    cmd = {
                        "command_id": cid,
                        "device_id": data.get("device_id", "SD001"),
                        "type": data.get("type", "TEST_BUZZER"),
                        "issued_at": iso(now),
                        "expires_at": iso(now + timedelta(seconds=int(data.get("expires_in_s", 60)))),
                    }
                    state.commands[cid] = cmd
                    return self._send(200, cmd)
            return self._send(404, {"error": "unknown_admin_path"})

        # -- xử lý API ----------------------------------------------------------
        def _handle(self, method: str):
            path = self.path.split("?", 1)[0]
            if path.startswith("/__mock/"):
                return self._admin(method, path)

            endpoint, key = self._route(method)
            if endpoint is None:
                return self._send(404, {"error": "not_found"})

            with state.lock:
                state.request_log.append({"t": iso(utcnow()), "method": method, "endpoint": endpoint, "key": key})
                fault = state.take_fault(endpoint)

            name = fault["fault"] if fault else None
            if name == "connect_timeout":
                time.sleep(fault["delay_s"])
                return self._drop()
            if name in HTTP_FAULTS:
                code = HTTP_FAULTS[name]
                headers = {"Retry-After": "5"} if code == 429 else None
                self._read_body(state.max_image_bytes * 2)
                return self._send(code, {"error": f"mock_forced_{code}", "provider": state.name}, headers)
            if name == "token_expired":
                self._read_body(state.max_image_bytes * 2)
                return self._send(401, {"error": "token_expired"}, {"WWW-Authenticate": 'Bearer error="invalid_token"'})

            # Xử lý thật (có thể kèm lỗi sau xử lý: lost_ack, response_timeout, invalid_json, ...)
            code, body = self._process(endpoint, key, fault)

            if name == "lost_ack":
                return self._drop()
            if name == "response_timeout":
                time.sleep(fault["delay_s"])
            if name == "invalid_json":
                return self._send(200, raw=b'{"event_id": "broken", "committed": tru')
            return self._send(code, body)

        def _process(self, endpoint: str, key: str, fault: dict | None) -> tuple[int, Any]:
            name = fault["fault"] if fault else None
            device_scoped = key if endpoint in ("config", "heartbeat", "commands") else None
            limit = state.max_image_bytes if endpoint == "event_image" else DEFAULT_MAX_JSON_BYTES
            raw = self._read_body(limit)
            dev_id, err = self._auth(device_scoped)
            if err:
                return err
            if raw is None:
                return 413, {"error": "payload_too_large", "limit": limit}

            with state.lock:
                if endpoint == "config":
                    cfg = dict(state.devices[dev_id]["config"])
                    if name == "invalid_config":
                        cfg.update({"armed": "yes", "buzzer_duration": -5, "config_version": 0})
                    return 200, cfg

                if endpoint == "heartbeat":
                    data, e = _parse_json(raw)
                    if e:
                        return e
                    missing = [k for k in ("door_status", "armed_applied", "pending_count") if k not in data]
                    if missing:
                        return 400, {"error": "missing_fields", "fields": missing}
                    rec = dict(data, received_at=iso(utcnow()), device_id=dev_id)
                    state.heartbeats.append(rec)
                    return 200, {"received_at": rec["received_at"]}

                if endpoint == "commands":
                    now = utcnow()
                    pending = [c for c in state.commands.values()
                               if c["device_id"] == dev_id and (c["command_id"] not in state.acks or name == "duplicate_command")]
                    out = []
                    for c in pending:
                        c = dict(c)
                        if name == "expired_command":
                            c["expires_at"] = iso(now - timedelta(seconds=10))
                        out.append(c)
                        if name == "duplicate_command":
                            out.append(dict(c))
                    return 200, {"commands": out, "server_time": iso(now)}

                if endpoint == "ack":
                    data, e = _parse_json(raw)
                    if e:
                        return e
                    cmd = state.commands.get(key)
                    if not cmd or cmd["device_id"] != dev_id:
                        return 404, {"error": "unknown_command"}
                    status = data.get("status")
                    if status not in ACK_STATUSES:
                        return 400, {"error": "invalid_status", "allowed": sorted(ACK_STATUSES)}
                    prev = state.acks.get(key)
                    if prev:
                        if prev["status"] == status:
                            return 200, {"command_id": key, "status": status, "duplicate": True}
                        return 409, {"error": "ack_conflict", "previous": prev["status"]}
                    state.acks[key] = {"status": status, "error_code": data.get("error_code"), "t": iso(utcnow())}
                    return 200, {"command_id": key, "status": status, "duplicate": False}

                if not EVENT_ID_RE.fullmatch(key) or not key.startswith(f"{dev_id}-"):
                    return 400, {"error": "invalid_event_id", "expected_prefix": f"{dev_id}-"}

                if endpoint == "event_image":
                    ctype = (self.headers.get("Content-Type") or "").split(";")[0].strip()
                    if ctype != "image/jpeg":
                        return 400, {"error": "content_type_must_be_image/jpeg"}
                    # Chỉ kiểm tra dấu SOI/EOI — không giải mã ảnh.
                    if len(raw) < 4 or raw[:2] != b"\xff\xd8" or raw[-2:] != b"\xff\xd9":
                        return 400, {"error": "not_a_jpeg"}
                    digest = hashlib.sha256(raw).hexdigest()
                    prev = state.images.get(key)
                    if prev and prev["sha256"] != digest:
                        return 409, {"error": "image_conflict", "event_id": key}
                    state.images[key] = {"sha256": digest, "size": len(raw),
                                         "put_count": (prev["put_count"] + 1) if prev else 1}
                    return 200, {"event_id": key, "object_path": f"events/{key}.jpg", "committed": True,
                                 "duplicate": bool(prev), "provider": state.name}

                if endpoint == "event_meta":
                    data, e = _parse_json(raw)
                    if e:
                        return e
                    problems = _validate_event(data, key, dev_id)
                    if problems:
                        return 400, {"error": "invalid_event", "problems": problems}
                    image_committed = key in state.images
                    if data["image_status"] == "OK" and not image_committed:
                        return 409, {"error": "image_missing", "event_id": key}
                    created = key not in state.events
                    put_count = 1 if created else state.events[key]["put_count"] + 1
                    state.events[key] = {"metadata": data, "put_count": put_count, "stored_at": iso(utcnow())}
                    return 200, {"event_id": key, "committed": True, "image_committed": image_committed,
                                 "created": created, "provider": state.name}

            return 500, {"error": "unhandled"}

        def do_GET(self):
            self._handle("GET")

        def do_POST(self):
            self._handle("POST")

        def do_PUT(self):
            self._handle("PUT")

    return Handler


def _parse_json(raw: bytes):
    try:
        data = json.loads(raw or b"")
    except (json.JSONDecodeError, UnicodeDecodeError):
        return None, (400, {"error": "invalid_json"})
    if not isinstance(data, dict):
        return None, (400, {"error": "json_object_required"})
    return data, None


def _validate_event(d: dict, path_id: str, dev_id: str) -> list[str]:
    p = []
    if d.get("event_id") != path_id:
        p.append("event_id must equal path")
    if d.get("device_id") != dev_id:
        p.append("device_id must match token")
    if d.get("event_type") not in EVENT_TYPES:
        p.append(f"event_type must be one of {sorted(EVENT_TYPES)}")
    if d.get("image_status") not in IMAGE_STATUSES:
        p.append(f"image_status must be one of {sorted(IMAGE_STATUSES)}")
    if not isinstance(d.get("time_valid"), bool):
        p.append("time_valid must be boolean")
    elif d["time_valid"] is False and d.get("timestamp") is not None:
        p.append("timestamp must be null when time_valid=false")
    elif d["time_valid"] is True and not isinstance(d.get("timestamp"), str):
        p.append("timestamp required when time_valid=true")
    return p


class _QuietServer(ThreadingHTTPServer):
    daemon_threads = True

    def handle_error(self, request, client_address):
        # Client bỏ kết nối (timeout ở phía client) là hành vi mong đợi trong
        # các kịch bản timeout; không in traceback. Lỗi khác vẫn in.
        exc = sys.exc_info()[1]
        if isinstance(exc, (ConnectionAbortedError, ConnectionResetError, BrokenPipeError, ssl.SSLError)):
            return
        super().handle_error(request, client_address)


class MockCloud:
    """Hai server provider độc lập trong một tiến trình."""

    def __init__(self, firebase_port=8081, supabase_port=8082, tls_cert=None, tls_key=None,
                 devices_path: Path = FIXTURES / "devices.json", max_image_bytes=DEFAULT_MAX_IMAGE_BYTES):
        devices = load_json(devices_path)
        self.states = {
            "firebase": ProviderState("firebase", devices, max_image_bytes),
            "supabase": ProviderState("supabase", devices, max_image_bytes),
        }
        self.servers: dict[str, ThreadingHTTPServer] = {}
        self.threads: list[threading.Thread] = []
        ctx = None
        if tls_cert:
            ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
            ctx.load_cert_chain(tls_cert, tls_key)
        self.tls = ctx is not None
        for name, port in (("firebase", firebase_port), ("supabase", supabase_port)):
            srv = _QuietServer(("127.0.0.1", port), make_handler(self.states[name]))
            if ctx:
                srv.socket = ctx.wrap_socket(srv.socket, server_side=True)
            self.servers[name] = srv

    def port(self, name: str) -> int:
        return self.servers[name].server_address[1]

    def base_url(self, name: str) -> str:
        return f"{'https' if self.tls else 'http'}://127.0.0.1:{self.port(name)}"

    def apply_scenario(self, scenario: dict) -> None:
        for name in ("firebase", "supabase"):
            with self.states[name].lock:
                self.states[name].set_fault(scenario.get(name))

    def start(self) -> None:
        for srv in self.servers.values():
            t = threading.Thread(target=srv.serve_forever, daemon=True)
            t.start()
            self.threads.append(t)

    def stop(self) -> None:
        for srv in self.servers.values():
            srv.shutdown()
            srv.server_close()


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description="SnapDoor Mock Cloud (test only, localhost)")
    ap.add_argument("--firebase-port", type=int, default=8081)
    ap.add_argument("--supabase-port", type=int, default=8082)
    ap.add_argument("--scenario", type=Path)
    ap.add_argument("--tls-cert")
    ap.add_argument("--tls-key")
    ap.add_argument("--max-image-bytes", type=int, default=DEFAULT_MAX_IMAGE_BYTES)
    args = ap.parse_args(argv)
    if bool(args.tls_cert) != bool(args.tls_key):
        ap.error("--tls-cert and --tls-key must be given together")

    mc = MockCloud(args.firebase_port, args.supabase_port, args.tls_cert, args.tls_key,
                   max_image_bytes=args.max_image_bytes)
    if args.scenario:
        mc.apply_scenario(load_json(args.scenario))
    mc.start()
    print(f"[MOCK ONLY] firebase={mc.base_url('firebase')} supabase={mc.base_url('supabase')}", flush=True)
    try:
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        pass
    finally:
        mc.stop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
