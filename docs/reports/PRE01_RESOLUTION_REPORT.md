# PRE-01 RESOLUTION REPORT — SnapDoor IoT

Ngày: 2026-12-02 | Workspace: `D:\DoAn_IoT` | Phạm vi: xử lý vấn đề tồn đọng (`docs/reports/VanDe_Mo.txt`), thống nhất cấu hình phát triển, chuẩn bị Mock Cloud. **Không nạp board, không kết nối Cloud thật, không sửa tài liệu gốc.**

Trạng thái: **READY** (làm ngay được) · **PROVISIONAL** (làm với thông số tạm) · **BLOCKED** (phụ thuộc phần cứng/nhóm khác) · **OPEN** (chưa có quyết định) · **VERIFIED** (đã kiểm chứng bằng bằng chứng phù hợp). Không mục nào APPROVED.

## 1. Tài liệu đã đọc
| Tài liệu | Kết quả |
|---|---|
| `docs/reports/VanDe_Mo.txt` | Đã đọc đủ (A1–A8, B1–B8, C1–C10, D1–D18) — là `OPEN_ISSUES.txt` của PRE-00, người dùng đổi tên |
| File quy tắc agent (cục bộ), iot.pptx, docx, Excel, Prompt Pack, SOURCE_CONFLICTS, DECISIONS, RISK_REGISTER, REQUIREMENTS_TRACEABILITY, PREPARATION_REPORT | Đã đọc (pptx/docx/xlsx đọc đầy đủ ở PRE-00; dùng bản trích `docs/reference/extracted/`) |
| `Bug_Report(5).xlsx` | **Chưa được cung cấp** trong workspace. Thư mục Downloads có `Bug_Report.xlsx` (tên khác) — **không đọc** vì chưa được đưa vào dự án; cần người dùng xác nhận |
| `# 1. VAI TRÒ VÀ NHIỆM VỤ.txt` | **Không đọc** — tiếp tục tạm hoãn theo yêu cầu người dùng |

## 2. Phân loại toàn bộ VanDe_Mo.txt

| Mục | Nội dung | Trạng thái | Xử lý ở PRE-01 |
|---|---|---|---|
| A1 | Chưa có COM/board | BLOCKED | HW-13 trong checklist |
| A2 | Chưa chạy thật PSRAM/camera/SD/Wi-Fi/TLS | BLOCKED | HW-10, HW-05/06/07; probe biên dịch bổ sung FRAMESIZE_VGA, fb_count=1, HTTP timeout |
| A3 | Thiếu ảnh phân công | BLOCKED (người dùng) | — |
| A4 | Thiếu thông tin Cloud thật | BLOCKED | `docs/CLOUD_INTEGRATION_REQUEST.md` (28 mục) |
| A5 | Chưa chọn công cụ mock | **VERIFIED** (mức MOCK) | `tools/mock_cloud` — stdlib Python; 27/27 self-test (D-012) |
| A6 | FR↔TC, ARCHITECTURE, TEST_RESULTS cần review | READY (đã rà soát) → chờ nhóm | Traceability rà soát lại, sinh bằng script; ARCHITECTURE cập nhật |
| A7 | Chưa đọc VAI TRÒ VÀ NHIỆM VỤ | OPEN (người dùng tạm hoãn) | — |
| A8 | Push, tài liệu nội bộ trong git, đường dẫn máy trong log, quy ước nhánh, cách chạy prompt | OPEN (người dùng) | Chưa push, chưa commit PRE-01 |
| B1 | GPIO12 strapping | BLOCKED | HW-01; không ghi eFuse |
| B2 | Còi hú khi boot / active level | BLOCKED | HW-02; `BUZZER_LEVEL_VERIFIED = false` |
| B3 | GPIO13 ↔ SD D3 | BLOCKED | HW-05 (cửa đóng), HW-06 (cửa mở), SUP-HW-02/03 |
| B4 | Driver còi 3,3V | BLOCKED | HW-03 |
| B5 | Mức logic MC-38 | BLOCKED | HW-04; `DOOR_LEVEL_VERIFIED = false` |
| B6 | Nguồn/brownout | BLOCKED | HW-09; không tắt brownout |
| B7 | UPS tín hiệu, thời lượng pin | BLOCKED | HW-11; không giả lập, không công bố số pin |
| B8 | Đi dây nguồn còi | BLOCKED | HW-08 |
| C1–C3, C5, C6 | Debounce, còi, backoff, REST, VGA | PROVISIONAL | `include/config.h` P-001…P-006 |
| C4 | DISARMED chụp ảnh | OPEN (chính sách) / PROVISIONAL (giá trị) | Tách `AlarmPolicy` + cờ `DISARMED_CAPTURE_ENABLED`; chưa nối camera |
| C7 | BOOT_OPEN | OPEN | Mặc định chỉ báo trạng thái ban đầu, không giả lập cạnh, không tạo DOOR_OPEN |
| C8 | Giới hạn queue/timeout/heartbeat/poll/expiry/còi | PROVISIONAL | Giá trị PRE-01 mục 5 → P-007…P-011 |
| C9 | Durable Outbox | OPEN (mặc định tắt) | Cửa sổ rủi ro phân tích ở R-20; chừa giao diện (ARCHITECTURE mục 8) |
| C10 | Authority cấu hình hai Cloud | PROVISIONAL | P-014: Firebase chính, Supabase không ghi đè, NVS last-known-good + `config_stale` |
| D1–D18 | Mâu thuẫn tài liệu | Xem mục 3 | Bảng đủ 10 cột trong `SOURCE_CONFLICTS.md` |

## 3. Mâu thuẫn tài liệu (tóm tắt — chi tiết `docs/requirements/SOURCE_CONFLICTS.md`)
- **RESOLVED (nội bộ, có căn cứ):** D14 (vị trí TEST_CASES), D16 (workspace — PRE-01 xác nhận).
- **PROVISIONAL (dùng tạm cho phát triển):** D1 REST, D2 chỉ Supabase, D3 bucket riêng tư, D4/D5 không tuyên bố tuyệt đối, D7 Wi-Fi duy trì, D9 VGA, D12 sơ đồ, D17 nhãn trạng thái, D18 checklist/gate.
- **OPEN:** D6 (Telegram/email/khung giờ/mất điện → Scope Pending), D8 (độ nhạy từ xa), D10 (pin), D11 (truy cập Cloud trực tiếp vs ingress), D13 (dây còi), D15 (Disarmed).
- **Mới phát hiện:** D19 (TC_CLOUD_001 vs Durable Outbox), D20 (ngưỡng offline), D21 (dung sai còi), D22 (độ phân giải đo debounce).
- Thứ tự ưu tiên tài liệu D-008 đã **hạ xuống PROVISIONAL** (trước đây ghi ACCEPTED) vì chưa được nhóm phê duyệt.

## 4. Cấu hình phần mềm ban đầu (PRE-01 mục 5)
- `include/config.h`: toàn bộ 21 giá trị theo PRE-01 mục 5, namespace `snapdoor::cfg`, biên dịch được ở native.
- Thêm `MAX_JPEG_IN_FLIGHT = 1` (P-008, agent đề xuất) vì queue không được chứa nhiều framebuffer.
- `static_assert`: còi min ≤ default ≤ max; `HTTP_RESPONSE_TIMEOUT_MS ≤ 65535` vì `HTTPClient::setTimeout(uint16_t)`; offline > heartbeat; retry bounds.
- Tương thích Arduino-ESP32 2.0.17 đã kiểm: `FRAMESIZE_VGA`, `PIXFORMAT_JPEG`, `SD_MMC.begin(mount, mode1bit)`, `HTTPClient::setConnectTimeout(int32_t)`/`setTimeout(uint16_t)`, `WiFiClientSecure::setCACert/setHandshakeTimeout`, `Preferences::putBytes/getBytes`. Probe biên dịch + link thành công.
- Active level cảm biến/còi: giữ là giả định, `*_VERIFIED = false`.
- Không còn hardcode giá trị cấu hình trong `src/` (kiểm tra bằng grep — `quality_pre01.log`).

## 5. Chính sách Arm/Disarm và BOOT_OPEN (mục 6–7)
- `src/services/AlarmPolicy.{h,cpp}`: `decideActions(EventType, ConfigSnapshot, PolicySettings)`, tách khỏi EventManager; đổi chính sách bằng `PolicySettings` (mặc định từ `config.h`).
- ARMED: event + ảnh + còi (nếu `buzzer_enabled`) + notification intent (nếu `notification_enabled`).
- DISARMED (P-004 PROVISIONAL, **chưa chấp thuận**): không còi, không push; ảnh/log theo cờ. **Không nối camera thật** theo chính sách này.
- Disarm áp dụng khi còi đang hú → `mustStopBuzzerOnModeChange()` = tắt ngay.
- BOOT_OPEN (O-001 OPEN): mặc định không tạo event/còi/ảnh/push; sẵn cờ để bật riêng khi được duyệt.
- Bằng chứng: `test_native_policy` 11/11 (mức NATIVE, không phải PASS nghiệm thu TC_ALM_*).

## 6. Mock Cloud (mục 9–10)
- `tools/mock_cloud/`: `server.py`, `README.md`, `fixtures/` (devices, event mẫu), `scenarios/` (S01–S24), `tests/`.
- Hai provider độc lập (cổng riêng, trạng thái lỗi riêng). Hỗ trợ: config, heartbeat, ảnh JPEG, metadata (upsert theo `event_id`), lệnh, ACK, token giả `MOCK-ONLY-`.
- Đủ 24 kịch bản PRE-01 mục 10: S01–S03 failover; S04–S12 HTTP 400/401/403/404/409/413/429/500/503; S13 treo kết nối; S14 phản hồi chậm; S15 JSON hỏng; S16 ảnh OK/metadata lỗi; S17 mất ACK; S18 trùng event; S19 lệnh trùng; S20 lệnh hết hạn; S21 cấu hình sai; S22 token hết hạn; S23 TLS không tin cậy; S24 khôi phục.
- Self-test: **27/27 OK** (`artifacts/test_logs/mock_cloud_selftest.log`), gồm S23 với chứng chỉ tự ký tạo tạm (không lưu vào repo).
- An toàn:
  - Chỉ lắng nghe 127.0.0.1.
  - Không lưu ảnh ra đĩa.
  - Firmware production không thể biên dịch với `SNAPDOOR_ALLOW_INSECURE_MOCK` nếu thiếu `SNAPDOOR_TEST_PROFILE` (SUP-SEC-01 đạt).
- Giới hạn trung thực:
  - S13 không phải timeout TCP handshake thật.
  - S23 mới kiểm bằng client Python, chưa kiểm bằng mbedTLS.
  - Muốn thử với firmware trên board, mock phải lắng nghe trên LAN qua một cờ opt-in (chưa làm).
- **Không** dùng kết quả mock làm PASS cho Cloud thật.

## 7. Dự phòng, chống mất dữ liệu, cấu hình hai Cloud (mục 11–12)
- Giữ Firebase → Supabase → microSD; chỉ SYNCED khi ACK đủ ảnh + metadata (API_CONTRACT mục 5); retry giữ `event_id`; không xóa Pending trước ACK.
- Durable Outbox: không đổi kiến trúc; ARCHITECTURE mục 8 chừa giao diện; **R-20** phân tích cửa sổ mất dữ liệu (có thể > 30 s trong trường hợp xấu do timeout hai Cloud).
- Trùng giữa hai Cloud do mất ACK: **R-28**, O-006 (App hợp nhất theo `event_id`, backend đối soát); không tuyên bố exactly-once.
- P-014: Firebase nguồn cấu hình chính; Supabase không ghi đè; offline dùng NVS last-known-good, báo `config_stale`; không chấp nhận lệnh không rõ nguồn; `config_version` đơn điệu (P-017). PROVISIONAL chờ Cloud & App.

## 8. Requirement Traceability (mục 14)
Sinh lại bằng `scripts/gen_traceability.py` (kèm kiểm tra tự động):
- 15/15 FR có TC. **FR14 (Heartbeat) chỉ có 1 TC** (TC_APP_001) — phủ mỏng.
- 49/49 TC liên kết FR/NFR. 5 TC chỉ có NFR, không có FR: TC_ENV_001, TC_PWR_001, TC_PERF_001, TC_PERF_002, TC_SEC_001.
- 6 TC có mâu thuẫn/điểm chưa chốt: TC_ALM_002, TC_CLOUD_001, TC_APP_001, TC_ALM_004, TC_SEN_005, TC_PWR_001.
- Phụ thuộc: mọi TC cần board để nghiệm thu; 21 TC phụ thuộc Cloud, 6 TC phụ thuộc App.
- Kiểm thử sớm: 22 TC kiểm được phần logic bằng Native, 15 TC bằng Mock.
- Sửa mapping so với PRE-00: FR06 +TC_CFG_003; FR10 +TC_SYNC_004; FR11 +TC_CAM_002, +TC_SEN_006.
- Test bổ sung riêng (không sửa Excel): `docs/testing/SUPPLEMENTARY_TESTS.md` (15 mục; đã chạy SUP-NAT-01/02, SUP-SEC-01).

## 9. Kiểm tra chất lượng baseline (mục 16)

| Kiểm tra | Kết quả | Bằng chứng |
|---|---|---|
| PlatformIO build `esp32cam` | exit 0; RAM 6.6%, Flash 8.9%; không warning | `artifacts/build_logs/build_05_pre01.log` |
| Compat probe | exit 0; Flash 23.3% | `artifacts/build_logs/compat_probe.log` |
| Native unit test | 16/16 đạt | `artifacts/test_logs/native_pre01.log` |
| Mock server test | 27/27 OK | `artifacts/test_logs/mock_cloud_selftest.log` |
| Cấu trúc mã nguồn | `include/` + `src/services/AlarmPolicy`; `main.cpp` không chứa logic | — |
| `.gitignore` | `secrets.h`, `.env`, `*.pem`, `*.key`, `.pio` bị ignore | `quality_pre01.log` |
| Secrets | Không có file/chuỗi bí mật; token mock tiền tố `MOCK-ONLY-` | `quality_pre01.log` |
| Cấu hình tập trung | Không hardcode trong `src/`; không `setInsecure()`/`http://`/`delay(` trong code firmware | `quality_pre01.log` |
| Traceability | Script assert 49 TC / 15 FR | `docs/REQUIREMENTS_TRACEABILITY.md` |
| Tài liệu | DECISIONS, RISK, SOURCE_CONFLICTS, API_CONTRACT, ARCHITECTURE, README, IMPLEMENTATION_STATUS cập nhật | — |

## 10. File tạo / sửa ở PRE-01
**Mới:**
- `src/services/AlarmPolicy.{h,cpp}`, `test/test_native_policy/test_main.cpp`
- `tools/mock_cloud/` (server.py, README.md, fixtures ×2, scenarios ×24, tests)
- `scripts/gen_traceability.py`
- `docs/HARDWARE_VERIFICATION_CHECKLIST.md`, `docs/CLOUD_INTEGRATION_REQUEST.md`
- `docs/requirements/SCOPE_PENDING_APPROVAL.md`, `docs/testing/SUPPLEMENTARY_TESTS.md`
- Báo cáo này
- Log: `build_05_pre01.log`, `native_pre01.log`, `mock_cloud_selftest.log`, `quality_pre01.log`

**Sửa:**
- `include/config.h`, `include/models.h`, `src/main.cpp`, `platformio.ini` (native: `-I src`, `test_build_src`, `build_src_filter`)
- `scripts/compat_probe/src/probe.cpp`
- `test/test_native_sanity` → `test/test_native_config` (đổi tên, mở rộng)
- `docs/DECISIONS.md`, `RISK_REGISTER.md`, `REQUIREMENTS_TRACEABILITY.md`, `API_CONTRACT.md`, `IMPLEMENTATION_STATUS.md`, `requirements/SOURCE_CONFLICTS.md`, `architecture/ARCHITECTURE.md`
- `README.md`, file quy tắc agent (chỉ ở máy)

**Không sửa:** tài liệu gốc (gốc workspace và `docs/reference/`), Excel 49 TC. **Chưa commit, chưa push.**

## 11. Module triển khai được ngay (không bị BLOCKED)

| Module | Phần làm ngay | Phần BLOCKED |
|---|---|---|
| DoorSensor + FSM | Debounce/FSM logic với đồng hồ giả lập, rollover, BOOT_OPEN (native) | Mức logic thật, ISR trên board (HW-04) |
| Buzzer | Timer không chặn, retrigger, stop khi Disarm (native) | Active level, GPIO12 boot (HW-01/02/03) |
| ConfigManager | Validate JSON, version, conflict, last-known-good với NVS giả (native) | NVS thật |
| EventManager | `event_id` (UUID/bộ đếm bền), snapshot, metadata, timestamp nullable (native) | — |
| SDStorage | Giao thức `.tmp` → rename → `.ready`, phục hồi, không xóa trước ACK (với FS giả) | SD thật, GPIO13 (HW-05/06) |
| SyncManager | Failover, backoff, phân loại lỗi HTTP, ưu tiên mới/backlog (native + mock) | Cloud thật |
| Firebase/SupabaseService | Client theo API_CONTRACT nháp, kiểm thử với Mock | URL/token/CA thật |
| CommandManager / Heartbeat | Chống trùng, hết hạn, ledger, ACK (native + mock) | Cloud/App thật |
| Camera, WiFiManager, TimeService | Code theo API framework đã kiểm (biên dịch) | Chạy thật trên board |

## 12. Kế hoạch tiếp theo (Prompt 00/01 → 02)
- **Prompt 00 (audit + kế hoạch):** đạt bằng PRE-00 + PRE-01. Kế hoạch là bảng mục 11 theo thứ tự 02 → 03 (logic SD) → 04 → 05 → 06 → 07 → 08.
- **Prompt 01 (gate):** đạt. Build OK, cấu trúc rõ, trace 15 FR / 49 TC. Riêng TC_ENV_001 phần nạp board vẫn BLOCKED.
- **Dừng trước Prompt 02** theo D-011: các thông số P-007…P-017 mới thêm ở PRE-01 cần người dùng xem lại. Một số do agent đề xuất: `MAX_JPEG_IN_FLIGHT`, P-014, P-017.
- Sau khi người dùng đồng ý, Prompt 02 bắt đầu bằng DoorSensor/FSM, Buzzer timer và ConfigManager, kèm native test.

## 13. Cần người dùng / nhóm quyết định
1. Xem và chấp nhận (hoặc sửa) P-007…P-017; xác nhận bắt đầu Prompt 02.
2. Chính sách DISARMED chụp ảnh (P-004) và BOOT_OPEN (O-001).
3. Thứ tự ưu tiên tài liệu D-008.
4. Scope Pending SP-01…SP-11.
5. `Bug_Report(5).xlsx`: cung cấp vào workspace nếu cần đọc.
6. Commit/push các thay đổi PRE-01.
7. Gửi `docs/CLOUD_INTEGRATION_REQUEST.md` cho nhóm Cloud & App và `docs/HARDWARE_VERIFICATION_CHECKLIST.md` cho nhóm phần cứng.
