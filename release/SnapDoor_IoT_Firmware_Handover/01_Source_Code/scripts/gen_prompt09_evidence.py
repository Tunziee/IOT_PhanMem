"""Read-only Excel-to-evidence mapping for Prompt 09; never edits the source workbook."""
from __future__ import annotations

from pathlib import Path
import hashlib
import re
from openpyxl import load_workbook

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "docs/reference/TestCase_SnapDoor_IoT.xlsx"
TRACE = ROOT / "docs/REQUIREMENTS_TRACEABILITY.md"
OUTPUT = ROOT / "docs/testing/PROMPT09_49_TC_EVIDENCE.md"

MODULES = {
    "ENV": "PlatformIO, main.cpp", "SEN": "DoorSensor, DoorSensorCore, EventRuntime",
    "ALM": "Buzzer, BuzzerTimer, AlarmPolicy, ConfigManager",
    "CAM": "Camera, CameraFrame, CaptureWorker", "SD": "SDStorage, PendingStore, SDPendingRepository",
    "NET": "WiFiManager, NetworkRuntime, TimeService", "CLOUD": "CloudAdapter, FirebaseService, SupabaseService, HttpsTransport",
    "SYNC": "SyncManager, PendingStore, SDPendingRepository", "EVT": "EventPipeline, EventRuntime, TimeService",
    "CFG": "ConfigManager, NvsConfigStore, NetworkRuntime", "CMD": "CommandManager, NvsCommandLedger, NetworkRuntime",
    "APP": "NetworkRuntime, RemoteControlClient, Cloud/App backend", "PWR": "Power/UPS hardware",
    "PERF": "EventRuntime, NetworkRuntime, Cloud/App", "SEC": "HttpsTransport, TlsWire, Cloud/App security",
}

BASE = {
    "ENV": ("BUILD, HW", "Board, USB-UART, Serial", "Upload, boot log, reset observation"),
    "SEN": ("NATIVE, HW", "ESP32-CAM, MC-38, GPIO13", "GPIO logic, actual edge/ISR timing and event log"),
    "ALM": ("NATIVE, HW", "ESP32-CAM, validated GPIO12 driver", "Physical buzzer behavior and boot safety"),
    "CAM": ("NATIVE, HW", "OV2640, PSRAM, board", "Real JPEG and heap/PSRAM/driver evidence"),
    "SD": ("NATIVE, HW", "microSD, SD_MMC 1-bit, board", "Real card contents, GPIO concurrency, reboot recovery"),
    "NET": ("NATIVE, HW, CLOUD", "2.4 GHz AP, device, staging endpoint", "Wi-Fi/IP/reconnect and real request observations"),
    "CLOUD": ("NATIVE, MOCK, HW, CLOUD", "Provisioned device, real staging contract/TLS", "Real provider image+metadata ACK and fallback trace"),
    "SYNC": ("NATIVE, MOCK, HW, CLOUD", "Provisioned device, SD, staging Cloud", "Real SD replay, Cloud ACK and reboot trace"),
    "EVT": ("NATIVE, HW", "Board, NVS; NTP/App where stated", "Real event ID, timestamp and image correlation"),
    "CFG": ("NATIVE, MOCK, HW, CLOUD, APP", "Board, NVS, desired config endpoint/App", "Actual apply, persistence, GPIO result and applied status"),
    "CMD": ("NATIVE, MOCK, HW, CLOUD, APP", "Board, Cloud command authority, GPIO/camera", "Physical side effect, durable ledger and real ACK"),
    "APP": ("NATIVE, MOCK, HW, CLOUD, APP, END-TO-END", "Board, Cloud backend, Mobile App", "App receipt/status/notification and FCM evidence"),
    "PWR": ("HW", "Approved UPS/power setup", "Voltage/current/uptime/reset log under safe power cut"),
    "PERF": ("NATIVE, HW, CLOUD, APP, END-TO-END", "Board, instrumented signal, Cloud/App", "Measured t0–t4, queue high-water and resource samples"),
    "SEC": ("STATIC, BUILD, HW, CLOUD", "Provisioned board and private staging backend", "Real TLS validation, access control and secret scan"),
}

SUPPLEMENT = {
    "SEN": "Noise/boundary/rollover and queue saturation; repeat with GPIO13 instrumented.",
    "ALM": "Timer/retrigger/config race; measure GPIO12 boot and active level.",
    "CAM": "NULL/invalid/oversize JPEG and ownership; repeat 50 captures with memory samples.",
    "SD": "Full/partial/rename/marker corruption and reboot; verify actual SD contents.",
    "NET": "AP loss, DNS/TLS stall, timeout, NTP rollback and jitter on board.",
    "CLOUD": "HTTP 4xx/429/5xx, partial commit, lost ACK, mismatched ID/provider; validate contract.",
    "SYNC": "Mixed corrupt/valid Pending, lost/local ACK, 429 and reboot with same event_id.",
    "EVT": "NVS failure/reboot, untrusted NTP and timestamp null; correlate real JPEG.",
    "CFG": "Version race, bad schema, NVS write failure and reboot offline.",
    "CMD": "Expiry/replay/ledger full, queue failure and Disarm/capture race.",
    "APP": "Lost heartbeat, App offline window, FCM duplicate/dedup and privacy permissions.",
    "PWR": "Reboot/power interruption only after hardware team approves UPS setup.",
    "PERF": "Queue burst and 20 t0–t4 cycles; report median/max from instrumented runs.",
    "SEC": "TLS wrong CA/host, token expiry, secret scan, private bucket access.",
    "ENV": "Repeat boot and monitor reset reason with safe wired board.",
}


def cell(value: object) -> str:
    return str(value or "").replace("|", "\\|").replace("\r", "").replace("\n", "<br>")


def main() -> None:
    trace = {}
    for line in TRACE.read_text(encoding="utf-8").splitlines():
        if re.match(r"^\| TC_[A-Z]+_\d{3} \|", line):
            parts = [part.strip() for part in line.strip("|").split("|")]
            trace[parts[0]] = {"req": parts[2], "evidence": parts[8]}
    workbook = load_workbook(SOURCE, read_only=True, data_only=True)
    rows = [row for row in workbook.active.values if row and row[0] and re.fullmatch(r"TC_[A-Z]+_\d{3}", str(row[0]))]
    assert len(rows) == 49 and len({r[0] for r in rows}) == 49
    assert set(trace) == {r[0] for r in rows}
    sha = hashlib.sha256(SOURCE.read_bytes()).hexdigest()
    lines = [
        "# Prompt 09 — Đối chiếu bằng chứng 49 Test Case",
        "",
        f"Nguồn đọc nguyên vẹn: `docs/reference/TestCase_SnapDoor_IoT.xlsx` (SHA-256 `{sha}`).",
        "Bản này không sửa 7 cột gốc. Cột Expected Result và Precondition dưới đây chép từ Excel. "
        "Mọi TC vẫn **NOT RUN ở mức nghiệm thu**; BUILD/NATIVE/MOCK chỉ là bằng chứng thành phần.",
        "Log mới: `artifacts/build_logs/build_13_*.log`, `artifacts/test_logs/*prompt09.log`, "
        "`artifacts/test_logs/native_sync_fault_prompt09.log`. Các liên kết FR/NFR theo "
        "`docs/REQUIREMENTS_TRACEABILITY.md`, chưa được nhóm duyệt (D-008).",
        "",
        "| TC-ID | FR/NFR | Module | Precondition gốc | Steps gốc | Expected Result gốc | Mức cần | Bằng chứng thành phần hiện có | Còn thiếu / phụ thuộc | Khả năng hiện tại | Test bổ sung | Nghiệm thu |",
        "|---|---|---|---|---|---|---|---|---|---|---|---|",
    ]
    for row in rows:
        tc, _, precondition, steps, expected, _, status = row
        assert status == "NOT RUN", (tc, status)
        group = tc.split("_")[1]
        levels, deps, missing = BASE[group]
        existing = trace[tc]["evidence"]
        if existing == "—":
            existing = "Chưa có test thành phần riêng."
        else:
            existing = existing.replace("native_prompt08.log", "native_prompt09.log")
            existing = existing.replace("remote_mock_prompt08.log", "remote_mock_prompt09.log")
            existing = existing.replace("build_06_prompt02.log", "build_13_prompt09.log")
            existing += " (log Prompt09 tương ứng; chỉ mức thành phần)"
        ability = "Có kiểm thử thành phần; nghiệm thu BLOCKED" if group not in {"PWR"} else "Chỉ checklist; BLOCKED"
        if tc == "TC_ENV_001": ability = "BUILD đạt; upload/boot BLOCKED"
        if tc == "TC_EVT_002":
            levels = "NATIVE, HW, APP"
            deps = "Board, NTP, đồng hồ tham chiếu, App"
        if tc == "TC_APP_002": missing += "; FCM/backend và chính sách notification"
        if tc == "TC_ALM_002": missing += "; P-004 chưa chốt"
        if tc == "TC_PERF_001": missing += "; 20 lần mở, median/max t0–t4"
        if tc == "TC_CAM_003": missing += "; 50 ảnh thực"
        values = [tc, trace[tc]["req"], MODULES[group], precondition, steps, expected, levels,
                  existing, f"{missing}; cần {deps}", ability, SUPPLEMENT[group], "NOT RUN"]
        lines.append("| " + " | ".join(cell(v) for v in values) + " |")
    lines += ["", "**Tổng:** 49/49 TC có mapping; 49/49 nghiệm thu NOT RUN; 0 PASS/FAIL nghiệm thu. "
              "Một số logic Native/Mock đã PASS ở log riêng. Kịch bản có lỗi Native giả lập được ghi trong "
              "`docs/testing/PROMPT09_DEFECTS.md`, không chuyển thành FAIL nghiệm thu nếu chưa chạy Steps gốc."]
    OUTPUT.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"OK: {len(rows)} Excel TC, {len(trace)} trace rows, SHA-256 {sha}")


if __name__ == "__main__":
    main()
