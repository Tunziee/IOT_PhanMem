"""Sinh docs/REQUIREMENTS_TRACEABILITY.md từ Excel gốc + mapping đã rà soát (PRE-01 mục 14).

Chạy: python -I scripts/gen_traceability.py
Mapping FR↔TC do agent lập theo nội dung Title/Steps/Expected (Excel không có cột FR)
— cần nhóm review. Không sửa Excel; không đổi ID/Expected.
"""
import sys
from pathlib import Path

import openpyxl

ROOT = Path(__file__).resolve().parent.parent
XLSX = ROOT / "docs" / "reference" / "TestCase_SnapDoor_IoT.xlsx"
OUT = ROOT / "docs" / "REQUIREMENTS_TRACEABILITY.md"
APPENDIX = ROOT / "docs" / "testing" / "TRACEABILITY_APPENDICES.md"

FR = {
    "FR01": ("Đọc cảm biến", "DoorSensor", ["TC_SEN_001", "TC_SEN_002"]),
    "FR02": ("Chống nhiễu", "DoorSensor, EventManager",
             ["TC_SEN_002", "TC_SEN_003", "TC_SEN_004", "TC_SEN_005", "TC_SEN_006", "TC_SEN_007"]),
    "FR03": ("Chụp ảnh", "Camera", ["TC_CAM_001", "TC_CAM_002", "TC_CAM_003"]),
    "FR04": ("Điều khiển còi", "Buzzer, AlarmPolicy",
             ["TC_ALM_001", "TC_ALM_002", "TC_ALM_003", "TC_ALM_004", "TC_ALM_005", "TC_ALM_006"]),
    "FR05": ("Wi-Fi", "WiFiManager", ["TC_NET_001", "TC_NET_002", "TC_NET_003", "TC_NET_004"]),
    "FR06": ("Arm/Disarm", "ConfigManager, AlarmPolicy, Buzzer", ["TC_CFG_001", "TC_CFG_003", "TC_ALM_002", "TC_ALM_005"]),
    "FR07": ("Firebase", "FirebaseService, SyncManager", ["TC_CLOUD_001", "TC_CLOUD_003", "TC_CLOUD_005", "TC_CLOUD_006"]),
    "FR08": ("Supabase", "SupabaseService, SyncManager", ["TC_CLOUD_002", "TC_CLOUD_003", "TC_CLOUD_004"]),
    "FR09": ("microSD", "SDStorage, SyncManager",
             ["TC_SD_001", "TC_SD_002", "TC_SD_003", "TC_SD_004", "TC_NET_003", "TC_CLOUD_004"]),
    "FR10": ("Đồng bộ lại", "SyncManager, SDStorage",
             ["TC_SYNC_001", "TC_SYNC_002", "TC_SYNC_003", "TC_SYNC_004", "TC_NET_004"]),
    "FR11": ("Nhật ký", "EventManager, TimeService, Logger",
             ["TC_EVT_001", "TC_EVT_002", "TC_EVT_003", "TC_CAM_002", "TC_SEN_006"]),
    "FR12": ("Test từ xa", "CommandManager, Buzzer, Camera", ["TC_CMD_001", "TC_CMD_002"]),
    "FR13": ("Cấu hình", "ConfigManager", ["TC_CFG_001", "TC_CFG_002", "TC_ALM_003", "TC_ALM_004", "TC_APP_002"]),
    "FR14": ("Heartbeat", "Heartbeat (Network), backend", ["TC_APP_001"]),
    "FR15": ("Khôi phục", "ConfigManager, SDStorage, SyncManager", ["TC_CFG_003", "TC_SYNC_004", "TC_SD_004"]),
}
NFR_ONLY = {
    "TC_ENV_001": "Môi trường build/nạp",
    "TC_PWR_001": "NFR07 nguồn/UPS",
    "TC_PERF_001": "NFR01, NFR08 độ trễ",
    "TC_PERF_002": "NFR03 tài nguyên/queue",
    "TC_SEC_001": "NFR06, NFR09 bảo mật",
}
NFR_EXTRA = {"TC_CLOUD_005": "NFR06", "TC_CLOUD_006": "NFR06", "TC_SEN_007": "NFR02", "TC_ALM_004": "NFR02",
             "TC_NET_002": "NFR02, NFR04", "TC_NET_003": "NFR04"}

# Phân loại phụ thuộc / khả năng kiểm thử sớm (logic) — nghiệm thu thật vẫn cần môi trường theo Precondition.
CLOUD_DEP = {"TC_NET_001", "TC_NET_004", "TC_CLOUD_001", "TC_CLOUD_002", "TC_CLOUD_003", "TC_CLOUD_004",
             "TC_CLOUD_005", "TC_CLOUD_006", "TC_SYNC_001", "TC_SYNC_002", "TC_SYNC_003", "TC_SYNC_004",
             "TC_CFG_001", "TC_CFG_002", "TC_CMD_001", "TC_CMD_002", "TC_APP_001", "TC_APP_002", "TC_ALM_005",
             "TC_PERF_001", "TC_SEC_001"}
APP_DEP = {"TC_APP_001", "TC_APP_002", "TC_EVT_002", "TC_PERF_001", "TC_ALM_005", "TC_CFG_001"}
NATIVE = {
    "TC_SEN_001": "trạng thái đầu, không giả cạnh",
    "TC_SEN_002": "FSM 1 cạnh mở và 1 cạnh đóng", "TC_SEN_003": "giữ mở không lặp", "TC_SEN_004": "lọc xung < debounce",
    "TC_SEN_005": "biên 49/50 ms (logic)", "TC_SEN_006": "tái kích hoạt sau CLOSED; ID riêng (logic)",
    "TC_SEN_007": "queue không chặn, consumer chưa sẵn sàng (logic)",
    "TC_ALM_001": "AlarmPolicy Armed", "TC_ALM_002": "AlarmPolicy Disarmed", "TC_ALM_003": "AlarmPolicy buzzer off",
    "TC_ALM_004": "timer không chặn, rollover", "TC_ALM_005": "Disarm → stop",
    "TC_ALM_006": "timer mặc định inactive; GPIO12 chưa drive",
    "TC_CAM_001": "kiểm tra marker JPEG (chưa chụp thật)",
    "TC_CAM_002": "frame null/JPEG lỗi ở lớp validation (chưa driver HW)",
    "TC_CAM_003": "quyền sở hữu buffer, move/release một lần (chưa 50 ảnh HW)",
    "TC_SD_001": "đọc/ghi JPEG+JSON qua fake FS (chưa GPIO/SD HW)",
    "TC_SD_002": "fake FS unavailable (chưa tháo thẻ HW)",
    "TC_SD_003": "thẻ đầy/ghi dở, không tạo .ready (fake FS)",
    "TC_SD_004": "file chưa hoàn tất bị loại khỏi Pending hợp lệ (fake FS)",
    "TC_CLOUD_003": "phân loại ACK chưa đủ", "TC_CLOUD_006": "TLS guard/fake wire, chưa ESP32 TLS",
    "TC_SYNC_003": "chuỗi backoff", "TC_SYNC_004": "khôi phục hàng đợi (fake FS)",
    "TC_NET_001": "state connected khi có IP (fake)",
    "TC_NET_002": "timeout/backoff khi không có IP (fake)",
    "TC_NET_003": "mất IP không chặn local loop (logic)",
    "TC_NET_004": "reconnect và retry (fake)",
    "TC_EVT_001": "ID duy nhất qua reboot", "TC_EVT_003": "timestamp null/time_valid/NTP fake",
    "TC_CFG_001": "áp dụng JSON/version cục bộ", "TC_CFG_002": "validate schema/range/version/conflict",
    "TC_CFG_003": "last-known-good và lỗi dữ liệu (fake NVS)",
    "TC_CMD_001": "parse/ledger/ACK lệnh test (chưa GPIO/camera HW)",
    "TC_CMD_002": "chống trùng/hết hạn lệnh", "TC_APP_001": "payload heartbeat (chưa App)",
    "TC_APP_002": "notify theo cấu hình", "TC_PERF_002": "queue đầy",
}
MOCK = {"TC_CLOUD_001": "S01", "TC_CLOUD_002": "S02, S11–S14", "TC_CLOUD_003": "S16", "TC_CLOUD_004": "S03",
        "TC_CLOUD_005": "S05, S06, S22", "TC_CLOUD_006": "S23", "TC_SYNC_001": "S24", "TC_SYNC_002": "S17, S18",
        "TC_SYNC_003": "S10, S12", "TC_CFG_001": "config + heartbeat", "TC_CFG_002": "S21",
        "TC_CMD_001": "commands + ack", "TC_CMD_002": "S19, S20", "TC_APP_001": "heartbeat", "TC_NET_004": "S24"}
CONFLICT = {"TC_ALM_002": "D15 (Disarmed chưa chốt)", "TC_CLOUD_001": "D19 (Durable Outbox)",
            "TC_APP_001": "D20 (ngưỡng offline)", "TC_ALM_004": "D21 (dung sai)", "TC_SEN_005": "D22 (độ phân giải)",
            "TC_PWR_001": "D10 (pin)"}
# Bằng chứng hiện có (mức NATIVE, chỉ phần logic; không phải PASS nghiệm thu)
EVIDENCE = {
    "TC_ALM_001": "NATIVE: test_native_policy", "TC_ALM_002": "NATIVE: test_native_policy (P-004 PROVISIONAL)",
    "TC_ALM_003": "NATIVE: test_native_policy", "TC_ALM_005": "NATIVE: test_native_policy (quy tắc stop)",
    "TC_CFG_001": "NATIVE/MOCK: native_prompt08.log, remote_mock_prompt08.log (chưa Cloud/App)",
    "TC_CFG_002": "NATIVE/MOCK: version/schema/range/conflict + S21; chưa Cloud thật",
    "TC_CFG_003": "NATIVE: last-known-good, reboot fake NVS; chưa NVS HW",
    "TC_CMD_001": "NATIVE/MOCK: parse/expiry/ledger/ACK; GPIO12 khóa, chưa camera/Cloud thật",
    "TC_CMD_002": "NATIVE/MOCK: duplicate/lost ACK/reboot in-progress; chưa NVS/Cloud thật",
    "TC_APP_001": "NATIVE/MOCK: heartbeat applied snapshot và received_at; chưa App/Cloud thật",
    "TC_APP_002": "NATIVE: notify theo cấu hình",
    "TC_SEN_001": "NATIVE: native_prompt02.log (chưa HW)",
    "TC_SEN_002": "NATIVE: native_prompt02.log (chưa event_id/HW)",
    "TC_SEN_003": "NATIVE: native_prompt02.log (chưa camera/log HW)",
    "TC_SEN_004": "NATIVE: native_prompt02.log (chưa mô phỏng GPIO HW)",
    "TC_SEN_005": "NATIVE: native_prompt02.log (chưa đo 51 ms trên HW)",
    "TC_SEN_006": "NATIVE: native_prompt04.log (FSM/reopen/ID riêng; chưa HW)",
    "TC_SEN_007": "NATIVE: native_prompt07.log (queue/handoff fail-closed; chưa FreeRTOS/HW)",
    "TC_ALM_004": "NATIVE: native_prompt02.log (chưa đo còi HW)",
    "TC_ALM_006": "BUILD/NATIVE: build_06_prompt02.log, native_prompt02.log (chưa kiểm boot HW)",
    "TC_CAM_001": "NATIVE: native_prompt03.log (chưa JPEG thật/HW)",
    "TC_CAM_002": "NATIVE: native_prompt03.log (chưa lỗi driver/còi HW)",
    "TC_CAM_003": "NATIVE: native_prompt03.log (chưa 50 ảnh/heap HW)",
    "TC_SD_001": "NATIVE: native_prompt03.log (fake FS; chưa GPIO/SD HW)",
    "TC_SD_002": "NATIVE: native_prompt03.log (fake unavailable; chưa SD HW)",
    "TC_SD_003": "NATIVE: native_prompt07.log (fake full/partial, Pending; chưa SD HW)",
    "TC_SD_004": "NATIVE: native_prompt07.log (fake reboot/ack/block marker; chưa SD HW)",
    "TC_EVT_001": "NATIVE: native_prompt04.log (epoch fake NVS; chưa reset board/ảnh thật)",
    "TC_EVT_003": "NATIVE: native_prompt05.log (fake NTP/rollback, timestamp event; chưa NTP/HW)",
    "TC_NET_001": "NATIVE: native_prompt05.log (có IP fake; chưa AP/Cloud thật)",
    "TC_NET_002": "NATIVE: native_prompt05.log (timeout/backoff/jitter; chưa AP/SD thật)",
    "TC_NET_003": "NATIVE/MOCK: offline→Pending; chưa AP/SD HW",
    "TC_NET_004": "NATIVE/MOCK: retry/replay sau lỗi tạm; chưa reconnect HW/Cloud",
    "TC_CLOUD_001": "NATIVE/MOCK: Firebase ingress mock; chưa Cloud thật",
    "TC_CLOUD_002": "NATIVE/MOCK: Firebase 503→Supabase; chưa Cloud thật",
    "TC_CLOUD_003": "NATIVE/MOCK: partial image/metadata, hai provider có cùng ID; chưa Cloud thật",
    "TC_CLOUD_004": "NATIVE/MOCK: hai Cloud 503→Pending fake FS; chưa SD/Cloud thật",
    "TC_CLOUD_005": "NATIVE/MOCK: 401/403/429; chưa token thật",
    "TC_CLOUD_006": "NATIVE/MOCK: guard CA/time + mock TLS S23; chưa TLS ESP32",
    "TC_SYNC_001": "NATIVE/MOCK: Pending replay sau lỗi tạm; chưa Cloud/SD thật",
    "TC_SYNC_002": "NATIVE/MOCK: lost ACK/retry cùng event_id, local ack marker; chưa Cloud thật",
    "TC_SYNC_003": "NATIVE: backoff/jitter/Retry-After/rollover; chưa thời gian board",
    "TC_SYNC_004": "NATIVE: failover→Pending, NoConsumer gate; chưa power-loss HW",
    "TC_SEC_001": "BUILD/NATIVE: không secret trong firmware, CA/time guard; chưa kiểm bucket/board",
    "TC_PERF_002": "NATIVE: queue/handoff/replay batch1; chưa tải FreeRTOS/HW/SD",
    "TC_ENV_001": "BUILD: build_06_prompt02.log (chưa nạp)",
}


def main() -> int:
    ws = openpyxl.load_workbook(XLSX, data_only=True).worksheets[0]
    rows = list(ws.iter_rows(values_only=True))
    h = next(i for i, r in enumerate(rows) if r and r[0] == "TC-ID")
    tcs = [(r[0], r[1], r[6]) for r in rows[h + 1:] if r and r[0]]
    ids = [t[0] for t in tcs]
    assert len(ids) == 49 and len(set(ids)) == 49, "Excel phải có 49 TC-ID duy nhất"
    assert len(FR) == 15

    tc2 = {i: [] for i in ids}
    for f, (_, _, lst) in FR.items():
        for t in lst:
            assert t in tc2, f"{t} không có trong Excel"
            tc2[t].append(f)
    for t, v in NFR_ONLY.items():
        tc2[t].append(v)
    for t, v in NFR_EXTRA.items():
        tc2[t].append(v)
    for d in (CLOUD_DEP, APP_DEP, set(NATIVE), set(MOCK), set(CONFLICT), set(EVIDENCE)):
        assert d <= set(ids), d - set(ids)
    unlinked = [i for i in ids if not tc2[i]]
    assert not unlinked, unlinked
    no_fr = [i for i in ids if not any(x.startswith("FR") for x in tc2[i])]
    thin = [f for f, (_, _, l) in FR.items() if len(l) < 2]

    o = ["# REQUIREMENTS TRACEABILITY — SnapDoor IoT", "",
         "> Sinh bởi `python -I scripts/gen_traceability.py` (đã rà soát lại ở PRE-01). Mapping FR↔TC do agent lập theo "
         "nội dung Title/Steps/Expected — **cần nhóm review**. Không thay đổi ID/Expected/cấu trúc Excel.",
         "", "Trạng thái nghiệm thu: **49/49 NOT RUN.** Cột \"Bằng chứng hiện có\" chỉ là mức BUILD/NATIVE/MOCK cho logic và adapter, "
         "**không** phải PASS (D-009).", "",
         "## 1. Kết quả rà soát", "",
         f"- FR có TC: **{len(FR)}/15**. FR chỉ có 1 TC (phủ mỏng): {', '.join(thin) or 'không'}.",
         f"- TC liên kết ít nhất một FR/NFR: **49/49**. TC chỉ liên kết NFR (không có FR): {', '.join(no_fr)}.",
         f"- TC có mâu thuẫn/điểm chưa chốt với tài liệu: {len(CONFLICT)} — xem cột Mâu thuẫn và `SOURCE_CONFLICTS.md`.",
         "- **Mọi TC đều cần board thật để nghiệm thu** (firmware chạy trên ESP32-CAM).",
         f"- TC phụ thuộc Cloud/backend: {len(CLOUD_DEP)}; phụ thuộc App: {len(APP_DEP)}.",
         f"- TC kiểm thử sớm được phần logic bằng Native Test: {len(NATIVE)}; bằng Mock Integration: {len(MOCK)}.",
         "- Mock Integration với firmware **trên board** cần mock lắng nghe trên LAN (hiện chỉ 127.0.0.1 — thay đổi phải có cờ "
         "opt-in rõ ràng); trước đó, kiểm thử lớp Cloud client bằng bản build native trên PC.",
         "- Thay đổi so với PRE-00: FR06 +TC_CFG_003 (không tự đổi Armed khi mất mạng); FR10 +TC_SYNC_004; "
         "FR11 +TC_CAM_002 (image_status=ERROR), +TC_SEN_006 (event_id riêng).",
         "- Test case bổ sung (không sửa Excel): `docs/testing/SUPPLEMENTARY_TESTS.md`.", "",
         "## 2. FR → module → TC", "", "| FR | Yêu cầu | Module | TC-ID | Số TC |", "|---|---|---|---|---|"]
    for f, (n, m, l) in FR.items():
        o.append(f"| {f} | {n} | {m} | {', '.join(l)} | {len(l)} |")
    o += ["", "## 3. TC → yêu cầu, phụ thuộc, khả năng kiểm thử", "",
          "| TC-ID | Title (Excel) | FR / NFR | Cloud | App | Native (logic) | Mock | Mâu thuẫn | Bằng chứng hiện có | Status Excel |",
          "|---|---|---|---|---|---|---|---|---|---|"]
    for i, t, s in tcs:
        o.append("| " + " | ".join([
            i, t, ", ".join(tc2[i]),
            "x" if i in CLOUD_DEP else "", "x" if i in APP_DEP else "",
            NATIVE.get(i, ""), MOCK.get(i, ""), CONFLICT.get(i, ""), EVIDENCE.get(i, "—"), s]) + " |")
    o += ["", "## 4. Đối chiếu docx 13.1 (TC01–TC20) → TC-ID Excel", "", "| docx | TC-ID Excel |", "|---|---|"]
    for k, v in {"TC01": "TC_SEN_001, TC_SEN_002", "TC02": "TC_SEN_003", "TC03": "TC_SEN_004, TC_SEN_005",
                 "TC04": "TC_ALM_001", "TC05": "TC_ALM_002", "TC06": "TC_ALM_004, TC_ALM_005",
                 "TC07": "TC_CAM_001, TC_SD_001", "TC08": "TC_CLOUD_001", "TC09": "TC_CLOUD_002",
                 "TC10": "TC_CLOUD_004", "TC11": "TC_NET_003", "TC12": "TC_SYNC_001, TC_NET_004",
                 "TC13": "TC_SYNC_002", "TC14": "TC_SD_003", "TC15": "TC_CFG_003, TC_SYNC_004", "TC16": "TC_PWR_001",
                 "TC17": "TC_CFG_001", "TC18": "TC_CMD_001, TC_CMD_002", "TC19": "TC_CAM_002",
                 "TC20": "TC_SEN_006, TC_PERF_002"}.items():
        o.append(f"| {k} | {v} |")
    # The audit evidence has a separate reviewed source. Regeneration replaces
    # the generated portion and appends it once, without losing manual audits.
    appendix = APPENDIX.read_text(encoding="utf-8").strip() if APPENDIX.exists() else ""
    body = "\n".join(o) + "\n"
    OUT.write_text(body + ("\n" + appendix + "\n" if appendix else ""), encoding="utf-8")
    print(f"OK: 49 TC, 15 FR; NFR-only={no_fr}; thin={thin}; native={len(NATIVE)}; mock={len(MOCK)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
