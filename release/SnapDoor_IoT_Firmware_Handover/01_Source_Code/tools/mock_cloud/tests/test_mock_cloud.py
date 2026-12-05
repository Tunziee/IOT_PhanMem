"""Kiểm thử Mock Cloud (tự kiểm tra MOCK, không phải kiểm thử firmware hay Cloud thật).

Chạy:  python -I -m unittest discover -s tools/mock_cloud/tests -v
Mỗi test xác nhận mock tái hiện đúng một kịch bản S01–S24 để dùng cho kiểm thử
tích hợp firmware sau này. Kết quả ở đây KHÔNG được dùng làm PASS cho TC_CLOUD_*.
"""
import http.client
import json
import shutil
import socket
import ssl
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(ROOT))

import server as mock  # noqa: E402

TOKEN = "MOCK-ONLY-sd001-not-a-real-token"
EXPIRED_TOKEN = "MOCK-ONLY-sd002-expired-token"
EVENT = json.loads((ROOT / "fixtures" / "event_door_open.json").read_text(encoding="utf-8"))
EID = EVENT["event_id"]
JPEG = b"\xff\xd8\xff\xe0" + b"\x00" * 64 + b"\xff\xd9"   # chỉ có dấu SOI/EOI, không phải ảnh thật


def scenario(sid: str) -> dict:
    path = next((ROOT / "scenarios").glob(f"{sid}_*.json"))
    return json.loads(path.read_text(encoding="utf-8"))


class Client:
    def __init__(self, port, timeout=5.0, tls_ctx=None):
        self.port, self.timeout, self.tls_ctx = port, timeout, tls_ctx

    def req(self, method, path, body=None, ctype="application/json", token=TOKEN):
        if self.tls_ctx:
            c = http.client.HTTPSConnection("127.0.0.1", self.port, timeout=self.timeout, context=self.tls_ctx)
        else:
            c = http.client.HTTPConnection("127.0.0.1", self.port, timeout=self.timeout)
        headers = {}
        if token:
            headers["Authorization"] = f"Bearer {token}"
        if body is not None:
            if not isinstance(body, (bytes, bytearray)):
                body = json.dumps(body).encode()
            headers["Content-Type"] = ctype
        try:
            c.request(method, path, body=body, headers=headers)
            r = c.getresponse()
            raw = r.read()
            return r.status, raw, dict(r.getheaders())
        finally:
            c.close()

    def json(self, method, path, body=None, **kw):
        st, raw, h = self.req(method, path, body, **kw)
        return st, json.loads(raw) if raw else None, h

    # API hợp đồng
    def put_image(self, eid=EID, data=JPEG):
        return self.json("PUT", f"/api/events/{eid}/image", data, ctype="image/jpeg")

    def put_meta(self, meta=None):
        meta = meta or EVENT
        return self.json("PUT", f"/api/events/{meta['event_id']}", meta)

    def state(self):
        return self.json("GET", "/__mock/state", token=None)[1]


class MockCloudTestBase(unittest.TestCase):
    tls = None

    def setUp(self):
        kw = {}
        if self.tls:
            kw = {"tls_cert": self.tls[0], "tls_key": self.tls[1]}
        self.mc = mock.MockCloud(0, 0, **kw)
        self.mc.start()
        self.fb = Client(self.mc.port("firebase"))
        self.sb = Client(self.mc.port("supabase"))

    def tearDown(self):
        self.mc.stop()

    def apply(self, sid, **override):
        sc = scenario(sid)
        for k, v in override.items():
            sc[k] = v
        self.mc.apply_scenario(sc)


class TestContractBasics(MockCloudTestBase):
    def test_all_24_scenarios_load_and_apply(self):
        files = sorted((ROOT / "scenarios").glob("S*.json"))
        self.assertEqual(24, len(files))
        for f in files:
            sc = json.loads(f.read_text(encoding="utf-8"))
            self.mc.apply_scenario(sc)  # không ném FaultError
            self.assertIn("firmware_expectation", sc)

    def test_listens_on_localhost_only(self):
        for srv in self.mc.servers.values():
            self.assertEqual("127.0.0.1", srv.server_address[0])

    def test_missing_and_wrong_token(self):
        self.assertEqual(401, self.fb.json("GET", "/api/devices/SD001/config", token=None)[0])
        self.assertEqual(401, self.fb.json("GET", "/api/devices/SD001/config", token="bogus")[0])
        self.assertEqual(403, self.fb.json("GET", "/api/devices/SD002/config")[0])

    def test_config_heartbeat_roundtrip(self):
        st, cfg, _ = self.fb.json("GET", "/api/devices/SD001/config")
        self.assertEqual((200, 1), (st, cfg["config_version"]))
        st, body, _ = self.fb.json("POST", "/api/devices/SD001/heartbeat",
                                   {"door_status": "CLOSED", "armed_applied": True, "pending_count": 0})
        self.assertEqual(200, st)
        self.assertIn("received_at", body)
        self.assertEqual(400, self.fb.json("POST", "/api/devices/SD001/heartbeat", {"door_status": "CLOSED"})[0])

    def test_event_requires_image_before_ok_metadata(self):
        st, body, _ = self.fb.put_meta()
        self.assertEqual((409, "image_missing"), (st, body["error"]))

    def test_event_validation(self):
        bad = dict(EVENT, time_valid=False)  # timestamp phải null khi time_valid=false
        self.fb.put_image()
        st, body, _ = self.fb.put_meta(bad)
        self.assertEqual(400, st)
        ok_unsynced_time = dict(EVENT, time_valid=False, timestamp=None)
        self.assertEqual(200, self.fb.put_meta(ok_unsynced_time)[0])
        self.assertEqual(400, self.fb.put_image(eid="OTHER-123")[0])  # sai tiền tố device
        self.assertEqual(400, self.fb.put_image(data=b"not a jpeg")[0])

    def test_error_metadata_only_event(self):
        meta = dict(EVENT, image_status="ERROR", image_path=None)
        st, body, _ = self.fb.put_meta(meta)
        self.assertEqual(200, st)
        self.assertFalse(body["image_committed"])


class TestScenarios(MockCloudTestBase):
    def full_upload(self, client):
        s1, b1, _ = client.put_image()
        s2, b2, _ = client.put_meta()
        return s1, b1, s2, b2

    def test_S01_firebase_ok(self):
        self.apply("S01")
        s1, b1, s2, b2 = self.full_upload(self.fb)
        self.assertEqual((200, 200), (s1, s2))
        self.assertTrue(b2["committed"] and b2["image_committed"] and b2["event_id"] == EID)
        self.assertEqual(0, self.sb.state()["request_count"])

    def test_S02_firebase_fail_supabase_ok_independent(self):
        self.apply("S02")
        self.assertEqual(503, self.fb.put_image()[0])
        s1, _, s2, b2 = self.full_upload(self.sb)
        self.assertEqual((200, 200), (s1, s2))
        self.assertEqual(EID, b2["event_id"])
        self.assertEqual({}, self.fb.state()["events"])

    def test_S03_both_fail(self):
        self.apply("S03")
        self.assertEqual(503, self.fb.put_image()[0])
        self.assertEqual(503, self.sb.put_image()[0])

    def _forced(self, sid, code):
        self.apply(sid)
        if sid == "S08":  # lỗi áp cho event_meta → cần ảnh trước
            self.fb.put_image()
            st, _, _ = self.fb.put_meta()
        else:
            st, _, _ = self.fb.put_image()
        self.assertEqual(code, st)

    def test_S04_to_S12_forced_http_codes(self):
        for sid, code in (("S04", 400), ("S05", 401), ("S06", 403), ("S07", 404), ("S08", 409),
                          ("S09", 413), ("S11", 500), ("S12", 503)):
            with self.subTest(sid=sid):
                self.mc.states["firebase"].reset()
                self._forced(sid, code)

    def test_S09_real_size_limit(self):
        self.mc.states["firebase"].max_image_bytes = 100
        big = b"\xff\xd8" + b"\x00" * 200 + b"\xff\xd9"
        self.assertEqual(413, self.fb.put_image(data=big)[0])

    def test_S10_429_retry_after_then_recovers(self):
        self.apply("S10")
        st, _, h = self.fb.put_image()
        self.assertEqual(429, st)
        self.assertEqual("5", h.get("Retry-After"))
        self.assertEqual(429, self.fb.put_image()[0])
        self.assertEqual(200, self.fb.put_image()[0])  # remaining=2 hết → khôi phục

    def test_S13_connect_stall_times_out(self):
        self.apply("S13", firebase={"fault": "connect_timeout", "delay_s": 1.5})
        self.fb.timeout = 0.5
        with self.assertRaises((socket.timeout, TimeoutError)):
            self.fb.put_image()

    def test_S14_response_timeout(self):
        self.apply("S14", firebase={"fault": "response_timeout", "delay_s": 1.5})
        self.fb.timeout = 0.5
        with self.assertRaises((socket.timeout, TimeoutError)):
            self.fb.put_image()

    def test_S15_invalid_json_body(self):
        self.apply("S15")
        st, raw, _ = self.fb.req("PUT", f"/api/events/{EID}/image", JPEG, ctype="image/jpeg")
        self.assertEqual(200, st)
        with self.assertRaises(json.JSONDecodeError):
            json.loads(raw)

    def test_S16_image_ok_metadata_fail(self):
        self.apply("S16")
        self.assertEqual(200, self.fb.put_image()[0])
        self.assertEqual(500, self.fb.put_meta()[0])
        st = self.fb.state()
        self.assertIn(EID, st["images"])
        self.assertNotIn(EID, st["events"])  # chưa đủ để coi là SYNCED

    def test_S17_lost_ack_then_idempotent_retry(self):
        self.apply("S17")
        self.fb.put_image()
        with self.assertRaises((http.client.RemoteDisconnected, ConnectionError, http.client.BadStatusLine)):
            self.fb.put_meta()
        self.assertIn(EID, self.fb.state()["events"])   # Cloud đã lưu dù client không nhận ACK
        st, body, _ = self.fb.put_meta()                # retry cùng ID
        self.assertEqual(200, st)
        self.assertFalse(body["created"])
        self.assertEqual(1, len(self.fb.state()["events"]))

    def test_S18_duplicate_event_upsert(self):
        self.apply("S18")
        self.fb.put_image()
        self.assertTrue(self.fb.put_meta()[1]["created"])
        st, body, _ = self.fb.put_meta()
        self.assertFalse(body["created"])
        _, img, _ = self.fb.put_image()
        self.assertTrue(img["duplicate"])
        other = JPEG[:-2] + b"\x01\xff\xd9"
        self.assertEqual(409, self.fb.put_image(data=other)[0])   # cùng ID, khác ảnh → xung đột
        self.assertEqual(1, len(self.fb.state()["events"]))

    def _enqueue(self, **kw):
        return self.fb.json("POST", "/__mock/commands", dict({"device_id": "SD001"}, **kw), token=None)[1]

    def test_S19_duplicate_command(self):
        cmd = self._enqueue(type="TEST_BUZZER")
        self.apply("S19")
        cmds = self.fb.json("GET", "/api/devices/SD001/commands")[1]["commands"]
        self.assertEqual(2, len(cmds))
        self.assertEqual(cmds[0]["command_id"], cmds[1]["command_id"])
        ack = {"status": "EXECUTED"}
        self.assertFalse(self.fb.json("POST", f"/api/commands/{cmd['command_id']}/ack", ack)[1]["duplicate"])
        self.assertTrue(self.fb.json("POST", f"/api/commands/{cmd['command_id']}/ack", ack)[1]["duplicate"])
        self.assertEqual(409, self.fb.json("POST", f"/api/commands/{cmd['command_id']}/ack", {"status": "FAILED"})[0])
        # vẫn được trả lại dù đã ACK (lệnh trùng)
        self.assertGreater(len(self.fb.json("GET", "/api/devices/SD001/commands")[1]["commands"]), 0)

    def test_S20_expired_command(self):
        self._enqueue(type="TEST_CAPTURE")
        self.apply("S20")
        body = self.fb.json("GET", "/api/devices/SD001/commands")[1]
        self.assertLess(body["commands"][0]["expires_at"], body["server_time"])

    def test_S21_invalid_config(self):
        self.apply("S21")
        cfg = self.fb.json("GET", "/api/devices/SD001/config")[1]
        self.assertEqual("yes", cfg["armed"])
        self.assertLess(cfg["buzzer_duration"], 1)

    def test_S22_token_expired(self):
        self.apply("S22")
        st, body, h = self.fb.json("GET", "/api/devices/SD001/config")
        self.assertEqual((401, "token_expired"), (st, body["error"]))
        self.mc.apply_scenario({"firebase": None})
        st, body, _ = self.fb.json("GET", "/api/devices/SD002/config", token=EXPIRED_TOKEN)
        self.assertEqual((401, "token_expired"), (st, body["error"]))

    def test_S24_recovery_after_failures(self):
        self.apply("S24")
        codes = [self.fb.put_image()[0] for _ in range(4)]
        self.assertEqual([503, 503, 503, 200], codes)
        self.assertIsNone(self.fb.state()["fault"])

    def test_unknown_fault_rejected(self):
        st, body, _ = self.fb.json("POST", "/__mock/fault", {"fault": "nope"}, token=None)
        self.assertEqual(400, st)


def _make_self_signed(tmp: Path):
    """Tạo chứng chỉ tự ký tạm (không commit). Ưu tiên thư viện cryptography, sau đó openssl CLI."""
    cert, key = tmp / "cert.pem", tmp / "key.pem"
    try:
        import datetime as dt
        from cryptography import x509
        from cryptography.hazmat.primitives import hashes, serialization
        from cryptography.hazmat.primitives.asymmetric import ec
        from cryptography.x509.oid import NameOID
        import ipaddress
        k = ec.generate_private_key(ec.SECP256R1())
        name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, "snapdoor-mock-untrusted")])
        now = dt.datetime.now(dt.timezone.utc)
        c = (x509.CertificateBuilder().subject_name(name).issuer_name(name).public_key(k.public_key())
             .serial_number(x509.random_serial_number()).not_valid_before(now - dt.timedelta(minutes=1))
             .not_valid_after(now + dt.timedelta(days=1))
             .add_extension(x509.SubjectAlternativeName([x509.IPAddress(ipaddress.ip_address("127.0.0.1"))]), False)
             .sign(k, hashes.SHA256()))
        cert.write_bytes(c.public_bytes(serialization.Encoding.PEM))
        key.write_bytes(k.private_bytes(serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8,
                                        serialization.NoEncryption()))
        return cert, key
    except ImportError:
        pass
    exe = shutil.which("openssl")
    if not exe:
        return None
    subprocess.run([exe, "req", "-x509", "-newkey", "ec", "-pkeyopt", "ec_paramgen_curve:prime256v1", "-nodes",
                    "-keyout", str(key), "-out", str(cert), "-days", "1", "-subj", "/CN=snapdoor-mock-untrusted",
                    "-addext", "subjectAltName=IP:127.0.0.1"], check=True, capture_output=True)
    return cert, key


class TestS23Tls(MockCloudTestBase):
    @classmethod
    def setUpClass(cls):
        cls._tmp = tempfile.TemporaryDirectory()
        made = _make_self_signed(Path(cls._tmp.name))
        if not made:
            raise unittest.SkipTest("không có cryptography/openssl để tạo chứng chỉ thử")
        cls.tls = (str(made[0]), str(made[1]))

    @classmethod
    def tearDownClass(cls):
        cls._tmp.cleanup()

    def test_S23_untrusted_cert_rejected_by_verifying_client(self):
        strict = Client(self.mc.port("firebase"), tls_ctx=ssl.create_default_context())
        with self.assertRaises(ssl.SSLCertVerificationError):
            strict.json("GET", "/api/devices/SD001/config")

    def test_S23_pinned_test_ca_accepted(self):
        ctx = ssl.create_default_context(cafile=self.tls[0])
        pinned = Client(self.mc.port("firebase"), tls_ctx=ctx)
        st, cfg, _ = pinned.json("GET", "/api/devices/SD001/config")
        self.assertEqual(200, st)


if __name__ == "__main__":
    unittest.main(verbosity=2)
