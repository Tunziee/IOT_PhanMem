# IMPLEMENTATION STATUS — SnapDoor IoT

Cập nhật: 2026-12-05 | Mốc hiện tại: **Prompt 15.2 PARTIAL; Live Camera production DISABLED.** Pure FSM/Auth/slot và ưu tiên camera đã có Native/build evidence; HTTPS MJPEG/board/Cloud/App thật còn BLOCKED. V1.0 host regression 195/195 PASS; 49 TC nghiệm thu gốc và 32 TC Live vẫn NOT RUN. Quyết định PROVISIONAL/OPEN giữ nguyên.

Trạng thái: READY / PROVISIONAL / BLOCKED / OPEN / VERIFIED; mức bằng chứng BUILD / NATIVE / MOCK / HW / CLOUD / APP.

## 1. Mốc

| Mốc | Nội dung | Trạng thái | Bằng chứng |
|---|---|---|---|
| PRE-00 | Môi trường, workspace, tài liệu, khung dự án, build tối thiểu | Hoàn tất (nạp board BLOCKED) | `docs/reports/PREPARATION_REPORT.md` |
| PRE-01 | Xử lý tồn đọng, cấu hình tập trung, chính sách, Mock Cloud, checklist, yêu cầu Cloud | Hoàn tất phần READY/PROVISIONAL | `docs/reports/PRE01_RESOLUTION_REPORT.md` |
| 00 | Audit + kế hoạch | Gate đạt (kế hoạch trong PRE01 report mục 8) | — |
| 01 | Khởi tạo project, đặc tả | Gate đạt: build OK, cấu trúc, trace 15 FR/49 TC; TC_ENV_001 phần nạp BLOCKED | `build_05_pre01.log` |
| 02 | MC-38, FSM, Buzzer, ConfigManager | BUILD + NATIVE VERIFIED; GPIO/NVS/driver thực BLOCKED | `docs/reports/PROMPT02_REPORT.md` |
| 03 | Camera, microSD | BUILD + NATIVE VERIFIED cho module; hoạt động driver trên board BLOCKED (HW-05/06/10) | `docs/reports/PROMPT03_REPORT.md` |
| 04 | EventManager, đa nhiệm | BUILD + NATIVE VERIFIED; Cloud handoff/HW scheduling BLOCKED; không có event bền vững khi chưa có consumer | `docs/reports/PROMPT04_REPORT.md` |
| 05 | Wi-Fi, NTP, HTTPS | BUILD + NATIVE/MOCK VERIFIED phần logic; DNS/TLS/NTP trên board BLOCKED; chưa có Cloud consumer | `docs/reports/PROMPT05_REPORT.md` |
| 06 | Firebase/Supabase adapter | BUILD + NATIVE/MOCK VERIFIED theo hợp đồng nháp; Cloud thật và handoff runtime BLOCKED | `docs/reports/PROMPT06_REPORT.md` |
| 07 | Failover, Pending | BUILD + NATIVE/MOCK VERIFIED theo API draft; production upload/HW/Cloud BLOCKED | `docs/reports/PROMPT07_REPORT.md` |
| 08 | Arm/Disarm từ xa, lệnh, heartbeat | BUILD + NATIVE/MOCK theo API draft; production Cloud/HW/App BLOCKED | `docs/reports/PROMPT08_REPORT.md` |
| 09 | Developer Testing | BUILD/NATIVE/MOCK VERIFIED (112/112, 27/27, 10/10, 8/8, 9/9); nghiệm thu HW/Cloud/App BLOCKED, 49 TC NOT RUN | `docs/reports/PROMPT09_REPORT.md` |
| 10 | Final audit, release readiness | Hoàn tất audit trong phạm vi BUILD/NATIVE/MOCK; production NOT READY | `docs/reports/PROMPT10_FINAL_AUDIT_REPORT.md` |
| 11 | Bug fixing, tài liệu, regression | Hai defect RESOLVED ở mức BUILD/NATIVE/MOCK, chưa CLOSED; production NOT READY | `docs/reports/PROMPT11_BUG_FIX_REPORT.md` |
| 12 | Independent QC Testing | BUILD/NATIVE/MOCK được QC chạy lại; 49 TC nghiệm thu NOT RUN, production BLOCKED | `docs/reports/PROMPT12_INDEPENDENT_QC_REPORT.md` |
| 12.1 | Final QC Bug Report | Ba defect có hồ sơ Markdown; Excel theo mẫu BLOCKED vì `Bug_Report(5).xlsx` chưa được cung cấp | `docs/reports/PROMPT12_1_BUG_REPORT.md` |

## 2. Module

| Module | Trạng thái |
|---|---|
| `src/main.cpp` | Control loop Prompt 05: sensor/timer/EventManager, snapshot UTC hợp lệ từ TimeService; network task riêng — BUILD; chưa chạy board |
| `include/config.h` | Cấu hình phát triển tập trung (PRE-01 mục 5), `static_assert` ràng buộc, chặn chế độ mock ở production — BUILD + NATIVE (5/5) |
| `include/models.h` | Kiểu chung + `ArmMode`, `ConfigSnapshot` — BUILD |
| `src/services/AlarmPolicy` | Chính sách Armed/Disarmed/BOOT_OPEN tách riêng; **chưa nối phần cứng** — NATIVE 11/11 |
| `tools/mock_cloud` | Mock Firebase/Supabase độc lập, 24 kịch bản — MOCK self-test 27/27 |
| `src/hardware/DoorSensor` | GPIO13 INPUT_PULLUP + CHANGE ISR-safe counter + polling FSM hai cạnh; mức logic chưa đo — BUILD + NATIVE core |
| `src/hardware/Buzzer` | Timer không chặn, stop khi Disarm/disabled; GPIO12 bị khóa khi active level/driver chưa xác nhận — BUILD + NATIVE timer |
| `src/services/ConfigManager` | Validate JSON/version, NVS last-known-good và factory-safe; control loop nay nhận desired config qua queue từ network task, Cloud production chưa provision — BUILD + NATIVE/MOCK |
| `src/hardware/Camera`, `CameraFrame` | Cấu hình OV2640, PSRAM/fallback, JPEG validation, ownership và giới hạn in-flight; chưa capture trên board — BUILD + NATIVE frame |
| `src/storage/SDStorage`, `PendingStore`, `PendingCodec`, `SDPendingRepository` | SD_MMC 1-bit, `.tmp`→`.ready`, đọc/recover; ACK `.ack` và lỗi dữ liệu `.blocked` là sidecar không phá hủy; replay JPEG cấp phát đúng kích thước trong PSRAM; chưa thử thẻ thật — BUILD + NATIVE fake FS |
| `src/services/EventPipeline`, `CaptureWorker`, `EventRuntime` | Event ID epoch NVS + counter, queue hữu hạn; handoff đồng bộ giữ frame tới khi network task xong, semaphore loại trừ replay JPEG; consumer bị gate khi chưa Cloud provisioning — BUILD + NATIVE logic, runtime HW chưa xác minh |
| `src/network/WiFiManager`, `NetworkPolicy` | Station mode, trạng thái, reconnect/backoff/jitter/timeout, phân biệt có IP với Cloud — BUILD + NATIVE logic; AP thật chưa thử |
| `src/network/TimeService` | NTP UTC, validity/holdover/rollback, snapshot timestamp event; trước sync vẫn null — BUILD + NATIVE logic; NTP board chưa thử |
| `src/network/HttpsTransport`, `TlsWire`, `NetworkRuntime` | TLS CA/hostname; network task sở hữu transport, adapter, SyncManager, config/command polling, ACK, heartbeat; queue trao đổi với control/capture. Không có provisioning production nên không gửi request; board NOT VERIFIED |
| `src/cloud/CloudAdapter`, `FirebaseService`, `SupabaseService` | Interface/kết quả có cấu trúc, serialize metadata, JPEG trước metadata, kiểm ACK đầy đủ, partial/idempotency theo `event_id`; Mock-first theo API draft. Chưa có endpoint/token/CA/device_id chính thức — BUILD + NATIVE 9 + MOCK integration 10 |
| `src/services/SyncManager` | Firebase→Supabase→SD, phân loại lỗi, Pending/replay 1 record/lượt, backoff/jitter/Retry-After, dấu local ACK sau Cloud ACK; chưa runtime board/Cloud thật — BUILD + NATIVE 15 + MOCK integration 8 |
| `src/services/RemoteControl`, `NvsCommandLedger` | Parse/expiry/duplicate, ledger 16 slot IN_PROGRESS→result→ACK, reboot UNVERIFIED; Firebase config/command/heartbeat client, Mock-first; GPIO/Cloud thật BLOCKED |

## 3. Build / test

| # | Lệnh | Kết quả | Log |
|---|---|---|---|
| 1–4 | `pio run -e esp32cam` (PRE-00) | SUCCESS | `artifacts/build_logs/build_01…04*.log` |
| 5 | `pio run -e esp32cam` (PRE-01) | SUCCESS, exit 0; RAM 6.6%, Flash 8.9% | `artifacts/build_logs/build_05_pre01.log` |
| probe | `pio run -d scripts/compat_probe` (thêm FRAMESIZE_VGA, fb_count=1, HTTP timeouts) | SUCCESS, exit 0; Flash 23.3% | `artifacts/build_logs/compat_probe.log` |
| native | `pio test -e native` | 16/16 đạt (config 5, policy 11) | `artifacts/test_logs/native_pre01.log` |
| mock | `python -I -m unittest discover -s tools/mock_cloud/tests -v` | 27/27 OK (gồm S23 TLS) | `artifacts/test_logs/mock_cloud_selftest.log` |
| quality | SUP-SEC-01, quét secret, `.gitignore`, hardcode | đạt | `artifacts/test_logs/quality_pre01.log` |
| 6 | `pio run -e esp32cam` (Prompt 02) | SUCCESS, exit 0; RAM 6.8%, Flash 9.7% | `artifacts/build_logs/build_06_prompt02.log` |
| hw profile | `pio run -e esp32cam_hw_test` (chỉ build, không upload) | SUCCESS, exit 0; RAM 6.9%, Flash 9.9% | `artifacts/build_logs/build_06_hw_test_profile.log` |
| native 02 | `pio test -e native` | 30/30 đạt (16 hồi quy + 14 mới) | `artifacts/test_logs/native_prompt02.log` |
| 7 | `pio run -e esp32cam` (Prompt 03) | SUCCESS, exit 0; RAM 6.8%, Flash 10.2% | `artifacts/build_logs/build_07_prompt03.log` |
| hw profile 03 | `pio run -e esp32cam_hw_test` (chỉ build, không upload) | SUCCESS, exit 0; RAM 6.9%, Flash 10.3% | `artifacts/build_logs/build_07_hw_test_profile.log` |
| native 03 | `pio test -e native` | 42/42 đạt (30 hồi quy + 12 mới) | `artifacts/test_logs/native_prompt03.log` |
| 8 | `pio run -e esp32cam` (Prompt 04) | SUCCESS; RAM 27.844 B, Flash 469.213 B | `artifacts/build_logs/build_08_prompt04.log` |
| hw profile 04 | `pio run -e esp32cam_hw_test` (chỉ build) | SUCCESS; RAM 28.116 B, Flash 473.689 B | `artifacts/build_logs/build_08_hw_test_profile.log` |
| native 04 | `pio test -e native` | 52/52 đạt (42 hồi quy + 10 mới) | `artifacts/test_logs/native_prompt04.log` |
| 9 | `pio run -e esp32cam` (Prompt 05) | SUCCESS; RAM 53.200 B, Flash 1.083.645 B | `artifacts/build_logs/build_09_prompt05.log` |
| hw profile 05 | `pio run -e esp32cam_hw_test` (chỉ build) | SUCCESS; RAM 53.472 B, Flash 1.088.305 B | `artifacts/build_logs/build_09_hw_test_profile.log` |
| native 05 | `pio test -e native` | 66/66 đạt (52 hồi quy + 14 mới) | `artifacts/test_logs/native_prompt05.log` |
| mock 05 | `python -I -m unittest discover -s tools/mock_cloud/tests -v` | 27/27 OK (hồi quy Mock, không phải ESP32 TLS) | `artifacts/test_logs/mock_cloud_prompt05.log` |
| 10 | `pio run -e esp32cam` (Prompt 06) | SUCCESS; RAM 53.232 B, Flash 1.098.969 B, firmware.bin 1.105.552 B | `artifacts/build_logs/build_10_prompt06.log` |
| hw profile 06 | `pio run -e esp32cam_hw_test` (chỉ build) | SUCCESS; RAM 53.504 B, Flash 1.100.701 B, firmware.bin 1.107.280 B | `artifacts/build_logs/build_10_hw_test_profile.log` |
| native 06 | `pio test -e native` | 75/75 đạt (66 hồi quy + 9 adapter) | `artifacts/test_logs/native_prompt06.log` |
| mock adapter 06 | `python -I tools/cloud_adapter_integration/test_adapter_mock.py` | 10/10 OK; Native adapter + HttpsTransport qua localhost Mock Cloud, plaintext chỉ trong test | `artifacts/test_logs/cloud_adapter_mock_prompt06.log` |
| mock server 06 | `python -I -m unittest discover -s tools/mock_cloud/tests -v` | 27/27 OK (hồi quy server) | `artifacts/test_logs/mock_cloud_prompt06.log` |
| 11 | `pio run -e esp32cam` (Prompt 07) | SUCCESS; RAM 53.424 B, Flash 1.111.517 B, firmware.bin 1.118.096 B | `artifacts/build_logs/build_11_prompt07.log` |
| hw profile 07 | `pio run -e esp32cam_hw_test` (chỉ build) | SUCCESS; RAM 53.696 B, Flash 1.113.249 B, firmware.bin 1.119.824 B | `artifacts/build_logs/build_11_hw_test_profile.log` |
| native 07 | `pio test -e native` | 96/96 đạt (75 hồi quy + 21 mới) | `artifacts/test_logs/native_prompt07.log` |
| mock server 07 | `python -I -m unittest discover -s tools/mock_cloud/tests -v` | 27/27 OK | `artifacts/test_logs/mock_cloud_prompt07.log` |
| mock adapter 07 | `python -I tools/cloud_adapter_integration/test_adapter_mock.py` | 10/10 OK | `artifacts/test_logs/cloud_adapter_mock_prompt07.log` |
| mock sync 07 | `python -I tools/sync_integration/test_sync_mock.py` | 8/8 OK; SyncManager + adapters + PendingStore qua localhost Mock | `artifacts/test_logs/sync_mock_prompt07.log` |
| 12 | `pio run -e esp32cam` (Prompt 08) | SUCCESS; RAM 54.880 B, Flash 1.131.177 B, firmware.bin 1.137.760 B | `artifacts/build_logs/build_12_prompt08.log` |
| hw profile 08 | `pio run -e esp32cam_hw_test` (chỉ build) | SUCCESS; RAM 55.144 B, Flash 1.131.557 B, firmware.bin 1.138.128 B | `artifacts/build_logs/build_12_hw_test_profile.log` |
| native 08 | `pio test -e native` | 109/109 đạt (96 hồi quy + 13 mới) | `artifacts/test_logs/native_prompt08.log` |
| mock server 08 | `python -I -m unittest discover -s tools/mock_cloud/tests -v` | 27/27 OK | `artifacts/test_logs/mock_cloud_prompt08.log` |
| mock adapter 08 | `python -I tools/cloud_adapter_integration/test_adapter_mock.py` | 10/10 OK | `artifacts/test_logs/cloud_adapter_mock_prompt08.log` |
| mock sync 08 | `python -I tools/sync_integration/test_sync_mock.py` | 8/8 OK | `artifacts/test_logs/sync_mock_prompt08.log` |
| mock remote 08 | `python -I tools/remote_control_integration/test_remote_mock.py` | 9/9 OK; config/commands/ACK/heartbeat qua localhost Mock | `artifacts/test_logs/remote_mock_prompt08.log` |

`firmware.bin` (Prompt 08) **chưa nạp lên board**. Config/command/heartbeat chỉ phát sau provisioning hợp lệ; hiện chưa có caller production cho `configureCloud()`. Local MAC-derived ID chưa phải Cloud ID, nên config/capture sẽ fail-closed nếu chưa có ánh xạ được duyệt. Số build không chứng minh heap/PSRAM/stack/TLS runtime.

## 4. Test case
49/49 Status nghiệm thu = NOT RUN; không ghi PASS từ build/native/mock. Bằng chứng Prompt 08 mức NATIVE/MOCK cho TC_CFG_001–003, TC_CMD_001/002, TC_APP_001 và TC_ALM_005 một phần; chưa thỏa precondition HW/Cloud/App. Xem `docs/reports/PROMPT08_REPORT.md`.

## 5. Blocker
- Board/COM: TC_ENV_001 phần nạp, toàn bộ HW-01…HW-14.
- Cloud thật: `docs/CLOUD_INTEGRATION_REQUEST.md` (28 mục chưa có).
- Quyết định nghiệp vụ: P-004 (Disarmed chụp ảnh), O-001 (BOOT_OPEN), SCOPE_PENDING_APPROVAL (SP-01…SP-11), D-008 thứ tự ưu tiên tài liệu.
- Thiếu ảnh phân công nhóm. `Bug_Report(5).xlsx` chưa được cung cấp vào workspace.
- Mức logic MC-38, active level/driver còi GPIO12, strap boot và NVS trên board chưa được kiểm chứng. `BUZZER_LEVEL_VERIFIED=false` nên firmware không điều khiển GPIO12.
- Mốc 07 đã nối consumer/handoff/SyncManager vào network task, nhưng chưa có Cloud provisioning chính thức. `readyFor()` từ chối capture khi ID/endpoint không hợp lệ; không giả Cloud failure để ép SD, không bật Durable Outbox. Offline Pending chỉ hoạt động sau provisioning và khi có event hợp lệ.
- Mốc 08 đã nối config/command/heartbeat qua queue nhưng chưa có provisioning production. ConfigManager đang ràng buộc local MAC-derived ID; Cloud ID, CA/token, quyền lệnh và desired/applied contract cần nhóm Cloud/App chốt. GPIO12 vẫn khóa; TEST_BUZZER không thể được xác nhận trên board. Ledger 16 slot không tự evict; đầy sẽ block lệnh mới. Chính sách lệnh khi DISARMED là O-007 OPEN.
- Chưa có `include/secrets.h` tại thời điểm build; Wi-Fi ở trạng thái Unconfigured. Chưa có CA/host/token thật và chưa thử DNS/TLS/NTP trên board; Native fake wire và Mock Cloud server không phải bằng chứng TLS ESP32.
- Camera, PSRAM, SD_MMC 1-bit, JPEG thật, mount/reboot và GPIO12/13 đồng thời chưa được thử trên board. `.tmp` và bản ghi chưa hoàn tất được giữ lại để chẩn đoán, không xóa tự động (R-33).

## 6. Prompt 09 — Developer Testing (04/12/2026)

- Production build và HW test profile build: SUCCESS, exit 0; RAM/Flash/bin lần lượt 54.880/1.131.177/1.137.760 B và 55.144/1.131.557/1.138.128 B. Chỉ build, không upload.
- Native regression 112/112 (109 baseline + 3 fault/stress); Mock Server 27/27, Cloud Adapter 10/10, SyncManager 8/8, Remote Control 9/9, exit 0. Log mới tại `artifacts/build_logs/build_13_*.log` và `artifacts/test_logs/*prompt09.log`.
- 49/49 TC có bản đối chiếu riêng `docs/testing/PROMPT09_49_TC_EVIDENCE.md`; 49/49 vẫn NOT RUN nghiệm thu. Checklist HW/E2E ở `docs/testing/PROMPT09_HW_E2E_CHECKLIST.md`.
- Hai defect ghi trong `docs/testing/PROMPT09_DEFECTS.md`: marker `.ack` ghi dở làm local ACK không tự hồi phục (Native tái hiện); command có thể hết hạn trong queue trước side effect (đường mã). Chưa sửa mã sản phẩm; cần chốt chính sách khôi phục/expiry rồi kiểm thử board.
- Gate Prompt 09: tài liệu/bằng chứng mức được phép đã hoàn tất; không chuyển Prompt 10 tự động. HW/Cloud/App vẫn BLOCKED.

## 7. Prompt 10 — Final Audit & Release Readiness (04/12/2026)

- Build `esp32cam` và `esp32cam_hw_test`: SUCCESS, chỉ build, không upload. Native regression 112/112; Mock Server 27/27, Cloud Adapter 10/10, Sync 8/8, Remote 9/9. Tất cả lệnh exit 0; log mới tại `artifacts/build_logs/build_14_*.log` và `artifacts/test_logs/*prompt10.log`.
- Traceability generator đọc 49 TC/15 FR; evidence generator đọc 49 TC Excel và 49 dòng trace. 49/49 TC nghiệm thu vẫn NOT RUN. Không dùng kết quả thành phần để ghi PASS cho nghiệm thu.
- P09-DEF-01 tái hiện bằng Native fault injection; P09-DEF-02 xác nhận qua đường mã, chưa tái hiện runtime với clock/board. Cả hai vẫn OPEN; backlog sửa và retest ở `docs/testing/PROMPT11_FIX_BACKLOG.md`.
- Không có cấu hình Cloud production: `configureCloud()` chưa có caller, thiếu endpoint/CA/token/device ID chính thức; local ID MAC-derived có thể không khớp ID Cloud. GPIO12 chưa được phép drive, thiếu board/SD/camera/NVS thật và Mobile App E2E.
- Gate Prompt 10: báo cáo kiểm toán hoàn tất; **production release NOT READY**. Chỉ chuyển sang sửa lỗi Prompt 11 sau khi chốt các quyết định liên quan, rồi kiểm thử lại và nghiệm thu HW/Cloud/App với bằng chứng thật. Xem `docs/reports/PROMPT10_FINAL_AUDIT_REPORT.md`.

## 8. Prompt 11 — Bug Fixing & Regression (05/12/2026)

- P09-DEF-01: Pending ACK qua `.ack.tmp`/readback/rename, quarantine marker hỏng không phá hủy sau ACK Cloud mới; provider xung đột fail-closed. P09-DEF-02: deadline UTC + monotonic truyền qua control/capture queue, kiểm ngay trước còi/camera; expired/clock invalid không tạo side effect. Mã và retest chi tiết ở `docs/reports/PROMPT11_BUG_FIX_REPORT.md`.
- Hai profile build SUCCESS, không upload. Full Native và Mock localhost đều PASS theo log P11; test cũ tái hiện lỗi được thay bằng assertion kết quả đã sửa, log Before Fix vẫn giữ. Hai defect **RESOLVED ở mức BUILD/NATIVE/MOCK**, chưa CLOSED/QC độc lập.
- README, Architecture, API Contract được đồng bộ với code; `gen_traceability.py` lấy phụ lục P09/P10/P11 từ `docs/testing/TRACEABILITY_APPENDICES.md`, chạy lặp không mất/nhân đôi; Excel gốc giữ nguyên SHA-256 `8c41e154b902788993ce3ada8045f5ba2b8dcccdf310e0a682c99691eef21b96`.
- Ledger 16 slot, O-007/D-018/D-019/P-030 và Cloud provisioning vẫn PROVISIONAL/OPEN; GPIO12 khóa. 49/49 TC nghiệm thu **NOT RUN**. Board, SD/NVS, camera, TLS/Cloud và App thật còn BLOCKED; production NOT READY.

## 9. Prompt 13 — Software Handover Preparation (05/12/2026)

- Có bộ 9 tài liệu tại `docs/handover/`, script hồi quy portable `scripts/handover/run_checks.ps1`, manifest SHA-256 trước/sau và báo cáo `docs/reports/PROMPT13_SOFTWARE_HANDOVER_PREPARATION.md`. Hướng dẫn dùng root chứa `platformio.ini`, không yêu cầu đường dẫn máy Developer.
- `esp32cam_hw_test` thêm lệnh Serial `DIAG STATUS/SD/CAMERA/CAM_SD/BUZZER_TIMER/BUZZER`; camera và SD test chỉ theo lệnh rõ ràng, chạy trong worker, không cần Cloud. `DIAG BUZZER` vẫn khóa vì `BUZZER_LEVEL_VERIFIED=false`; không upload/chụp/còi thật trong Prompt 13. Production binary đã kiểm không chứa ba marker chẩn đoán.
- Production build SUCCESS 54.888 B RAM / 1.133.577 B Flash / 1.140.160 B bin, không đổi baseline P12. HW profile SUCCESS 55.168 / 1.137.293 / 1.143.872 B. Native 122/122, Mock Server 27/27, Cloud Adapter 10/10, Sync 8/8, Remote 9/9, QC harness 19/19: tổng 195/195 ở mức host. Traceability generator exit 0. Log tại `artifacts/handover/prompt13/`.
- Verifier Prompt 12.1 exit 1 chỉ do bảy hash source/config thay đổi hợp lệ; assertion giữ nguyên và có manifest P13 riêng. QC-DOC-01 còn OPEN một phần: D-001 đã ghi bị D-015 thay thế, `CLAUDE.md` vẫn giữ nguyên đường D: theo AGENTS. `Bug_Report(5).xlsx` TEMPLATE MISSING; 49 TC gốc **NOT RUN**.
- Chưa có Cloud provisioning/caller `configureCloud()`, identity/CA/token/schema staging, HW/UPS/GPIO/camera/SD/NTP thật, App/FCM. Production release vẫn **NOT READY**. Gate Prompt 13 chờ người dùng xem, chưa chuyển Prompt 14.

## 10. Prompt 14 — Final Software Packaging & Handover (05/12/2026)

- Đã tạo gói `release/SnapDoor_IoT_Firmware_Handover/` và ZIP bàn giao phục vụ tích hợp. Source PlatformIO, hai binary, hướng dẫn HW/Cloud/App, QC, tài liệu, log, manifest và biên bản đi kèm. Không nạp board, không dùng Cloud thật, không commit/push.
- Hồi quy từ source chính: production/HW profile build SUCCESS; Native 122/122, Mock Server 27/27, Cloud Adapter 10/10, Sync 8/8, Remote 9/9, QC độc lập 19/19; tổng 195/195 host. Bản sao staging cùng máy build hai profile, Native 122/122, Mock Server 27/27. Đây không phải kiểm thử trên Windows thứ hai hoặc trên board.
- Workbook `docs/testing/qc/final/SnapDoor_IoT_Software_Test_Results.xlsx` có từng bài/log và Summary công thức, 195 PASS phần mềm. Excel nghiệm thu gốc giữ nguyên SHA-256, 49/49 NOT RUN. Bug Report Excel được điền từ mẫu trống `Bug_Report.xlsx` tìm thấy trong Downloads; mẫu đích danh `(5)` vẫn thiếu, xem addendum QC.
- P09-DEF-01 và P09-DEF-02 vẫn RESOLVED ở mức BUILD/NATIVE/MOCK, QC-DOC-01 OPEN một phần; không CLOSED. GPIO12 vẫn khóa, Cloud contract DRAFT, `configureCloud()` chưa có caller production. Firmware bàn giao phục vụ tích hợp; Production Release NOT READY.
- Manifest Prompt 14 và verifier riêng xác nhận file/hash, không có `secrets.h`/private key payload, workbook và ZIP giải nén. Verifier Prompt 12.1 vẫn FAIL vì snapshot lịch sử P13 khác; không sửa để ép PASS. Chi tiết tại `docs/reports/PROMPT14_FINAL_SOFTWARE_HANDOVER.md`.

## 11. Prompt 15.1 — Live Camera V1.1 Design (05/12/2026)

- **DESIGN ONLY:** 10 tài liệu V1.1 tại `docs/live_camera/` và báo cáo `docs/reports/PROMPT15_1_LIVE_CAMERA_DESIGN.md`. Đề xuất MJPEG qua HTTPS LAN, một client, điều phối camera event → remote → Live, capability ký và fail closed; mọi API/thông số chưa duyệt là DRAFT/PROVISIONAL.
- ZIP bàn giao V1.0 giữ SHA-256 `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`; release verifier exit 0. So sánh 123 file source/config/test/tham chiếu với snapshot V1.0: 0 khác biệt. Log riêng ở `artifacts/live_camera/prompt15_1/`.
- 32 TC Live mới: Actual trống, 32/32 NOT RUN. 195/195 host V1.0 là kết quả lịch sử, 49/49 TC nghiệm thu V1.0 vẫn NOT RUN. Chưa build/chạy Live, chưa board/Cloud/App, không sửa firmware hay gói V1.0.
- Gate Prompt 15.2: LIVE-O01–O06, L-01–L-05, cert/key/App pin, revocation, HTTPS control/stream concurrency, RAM/stack/TLS và event latency cần phê duyệt/đo trước khi bật production. Live giữ DISABLED cho tới khi đủ bằng chứng. Chi tiết trong báo cáo Prompt 15.1.

## 12. Báo cáo bàn giao và hướng dẫn tích hợp V1.0 (05/12/2026)

- Tạo Word và Markdown tại `release/handover_documents/V1.0/`, **ngoài ZIP V1.0**. Báo cáo 10 chương, 6 phụ lục, 75 trang A4 Word; mục lục/page fields đã cập nhật bằng Word. Có 10 bài HW, 28 mục Cloud/App, 49 TC gốc nguyên nội dung, sáu endpoint DRAFT và ba defect đúng trạng thái.
- Nguồn lấy từ snapshot `release/SnapDoor_IoT_Firmware_Handover/`; release verifier exit 0 (manifest 576 data + 2 manifest, source 372, workbook 195/49, evidence/secret scan). ZIP giữ SHA-256 `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`.
- Không sửa firmware, source snapshot, binary, workbook hoặc kết quả kiểm thử lịch sử; không nạp board/Cloud thật. 195/195 chỉ là host baseline, 49/49 TC nghiệm thu NOT RUN. Production Release NOT READY; Live Camera V1.1 không nằm trong V1.0.
## Prompt 15.2 — Live Camera firmware implementation (05/12/2026)

- **PARTIAL / Live production DISABLED.** Proof riêng hai HTTPS listener, mbedTLS P-256, PSRAM và socket config compile/link PASS trên toolchain pinned; chưa chạy TLS/stream/Stop/Status trên board. Không có `CameraStreamingService` hoặc endpoint Live production vì LIVE-O02/O03/O04/L-05 chưa đủ.
- Code mới: `StreamSessionManager`, `StreamAuth`, `LiveCaptureCredit`, `CapturePriority`, `LiveFrameSlot`, `PsramLiveBufferAllocator`; `EventRuntime` ưu tiên Door Event → Remote → Live credit, credit bị `LIVE_CAMERA_ENABLED=false` khóa. `main.cpp` enqueue Door Event trước remote cùng vòng.
- Build cả hai profile SUCCESS; Native 135/135 = 122 cũ + 13 Live mới; Mock/Integration 54/54, QC 19/19. V1.0 regression 195/195 PASS mức host; 49 TC gốc và 32 TC_LIVE vẫn NOT RUN. Log `artifacts/live_camera/prompt15_2/final_checks/`, báo cáo `docs/reports/PROMPT15_2_LIVE_CAMERA_IMPLEMENTATION.md`.
- ZIP V1.0 SHA-256 `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`, release verifier PASS. Không upload, Cloud/App thật, commit/push hoặc đóng gói V1.1.

## Prompt 15.2A — Live Camera streaming transport (05/12/2026)

- Đã triển khai `CameraStreamingService` hai listener HTTPS, API local Start/Stop/Status/capabilities/MJPEG, `StreamCapabilityCodec`, `LiveTransportCore` và `LiveSendPolicy`; test profile `esp32cam_live_test` compile/link toàn transport nhưng không provision hoặc mở listener. Production `LIVE_CAMERA_ENABLED=false`, GPIO12 khóa.
- Hồi quy host: **145/145 Native** (122 V1 + 13 Live cũ + 10 Live transport mới), **54/54 Mock/Integration**, **19/19 QC**; tổng 218/218. Ba build profile SUCCESS, profile isolation/traceability/release verifier PASS. Old snapshot verifier P12.1 exit 1 do assertion thiếu Bug Report tại dòng 43 không còn đúng sau P13/14; không sửa lịch sử. Log ở `artifacts/live_camera/prompt15_2a/`.
- 49 TC V1 và 32 TC Live nghiệm thu vẫn NOT RUN; board HTTPS/TLS/PSRAM/Stop đồng thời, Cloud revocation/provisioning và DoorGuard App pin chưa kiểm. LIVE-O01–O06 chưa duyệt/giải quyết; L-07 PROVISIONAL, L-05 OPEN. ZIP V1 giữ SHA-256 `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`.
- Gate **SOFTWARE TRANSPORT IMPLEMENTED ở mức code/build/Native**, chưa LIVE OPERATIONAL hoặc PRODUCTION READY. Chi tiết tại `docs/reports/PROMPT15_2A_LIVE_CAMERA_TRANSPORT.md`; chờ người dùng đánh giá trước Prompt 15.3.

## Prompt 15.3 — Developer Testing Live Camera (05/12/2026)

- Sửa `LIVE-DEF-001` duplicate JSON claim/body (test đỏ trước sửa, 17/17 Native Transport sau sửa) và `LIVE-DEF-002` shutdown handler lifecycle (source/build, HW concurrency NOT RUN). Thêm hook provisioning chỉ cho `esp32cam_live_test`, không có credential/provider trong repo và không tự mở listener.
- Ba profile build SUCCESS; Native 152/152, Mock/Integration 54/54, QC 19/19, tổng host **225/225 PASS**. Profile isolation/traceability/ZIP V1 verifier PASS; historical verifier P12.1 exit 1 do assertion Bug Report cũ. Excel kết quả V1.1 riêng có 14 sheet, 49 V1 + 32 Live TC nghiệm thu NOT RUN.
- Gate **DEVELOPER TESTING COMPLETE ở mức phần mềm host**; Live production DISABLED, GPIO12 khóa, Cloud/App/HW không chạy. LIVE-O01–O06 và L-05/L-07 giữ trạng thái; xem `docs/reports/PROMPT15_3_LIVE_CAMERA_DEVELOPER_TESTING.md` trước khi quyết định Prompt 15.4.

## Prompt 15.2B — Integration merge sau hồ sơ 15.3 (05/12/2026)

- Root firmware là source V1.1 chính; đối chiếu 13 file HW `f806b22` với V1.0 và V1.1, snapshot an toàn tại `artifacts/integration/prompt15_2b/prechange/`. Hợp nhất GC2145 RGB565→JPEG ownership, MH-FMD Active-LOW/High-Z **nhưng GPIO12 vẫn khóa**, Cloud HTTPS base_path/parser với `CLOUD_INTEGRATION_ENABLED=false`, NTP fallback. Không nhận Wi-Fi thay trusted UTC hoặc Supabase ACK thay Firebase ACK.
- DoorGuard raw/anonymous stream URL fail closed vì chưa có capability, Authorization và App pin. Cloud/App schema/ACK/authority vẫn DRAFT; GC2145, buzzer, SD và Live trên board NOT RUN. V1 ZIP giữ SHA-256 bất biến; thư mục release local có secret ignore ngoài manifest nên verifier dùng bản ZIP giải nén sạch.
- Kết quả build/Native/Mock/QC và gate cuối trong `docs/reports/PROMPT15_2B_INTEGRATION_MERGE.md`. Prompt 15.3 đã thực hiện trước khi nhận prompt này; workbook 15.3 là snapshot lịch sử 225 host test, kết quả merge mới lưu riêng.

## Prompt 15.2C — Software integration & compatibility (06/12/2026)

- Snapshot an toàn trước thay đổi ở `artifacts/integration/prompt15_2c/prechange/`; root firmware/Backend/App canonical, Supabase Edge copy source sạch vào `supabase_ingress/` dưới nhãn DRAFT; Firebase ingress source sạch chưa có. ZIP V1 và HW f806b22 giữ nguyên.
- Backend `npm ci` exit 0, test localhost cô lập Cloud **7/7 PASS**. Sửa heartbeat/event demo giả, schema firmware ISO/door/buzzer, ACK ảnh đúng provider, FCM dispatched flag và credential mặc định/log mật khẩu. Flutter `pub get` exit 0, analyzer 0 issue, unit/widget **7/7 PASS**; sửa offline/local status và Live dispose. APK debug **FAIL môi trường** thiếu dung lượng C; không tuyên bố App build PASS.
- Firmware ba profile build SUCCESS, Native/Mock/Adapter/Sync/Remote/QC **228/228 PASS**, profile isolation/traceability/ZIP V1 clean verifier/secret scan exit 0. Workbook 14 sheet: **242 host PASS**, 49 V1 + 32 Live acceptance **NOT RUN**. Chi tiết `docs/reports/PROMPT15_2C_FINAL_SOFTWARE_INTEGRATION.md` và `docs/integration/prompt15_2c/`.
- SOFTWARE HOST INTEGRATION **PARTIAL** (APK debug và Cloud/App contract còn mở); INTEGRATION HANDOVER **PARTIAL** (Firebase ingress source thiếu); PRODUCTION **NOT READY**. Giữ ba gate firmware khóa, không nạp board/Cloud thật/commit/push.

## Prompt 15.4A — Independent QC defect fix & retest (06/12/2026)

- `QC-V11-001` và `QC-V11-002` đã sửa ở Backend, retest harness QC gốc 4/4 PASS (trước sửa 2 FAIL). Khi rà wire schema xác nhận thêm `QC15A-001` (heartbeat/config/command), ba contract test FAIL trước và PASS sau sửa. Cả ba **RESOLVED HOST**, chưa CLOSED Cloud/board. Bổ sung 13 regression test; source firmware/App không đổi.
- Full regression baseline 242/242, Independent QC 23/23, test mới 13/13: **278/278 PASS** host. Ba firmware build SUCCESS, Flutter Analyze 0 issue, debug APK build SUCCESS; 81 acceptance NOT RUN. Historical Prompt 12.1 verifier exit 1 do assertion cũ về Bug Report, không sửa log/source lịch sử.
- Workbook 17 sheet và Bug Report riêng tại `docs/integration/testing/`; ZIP V1 hash giữ nguyên. Cloud/Live/buzzer production gate vẫn false. **Software Quality Gate đạt ở mức host**, handover tích hợp PARTIAL, production NOT READY. Xem `docs/reports/PROMPT15_4A_BUG_FIX_AND_RETEST.md`.

## Prompt 15.5 — V1.1 Integration Candidate packaging & handover (06/12/2026)

- Đóng gói `release/SnapDoor_IoT_V1.1_Integration_Candidate/` và ZIP cùng tên: **335 file**, **74,688,397 B**, SHA-256 `99AF1FF9EAEDD5E54025CA122B1CEA8245AA4C790573E7A968933C04A5826106`. Manifest/verifier, ZIP CRC và xác minh sau giải nén PASS. 212/212 source mapping khớp; ZIP V1.0 hash giữ nguyên.
- Từ staging source trong gói: ba firmware profile build SUCCESS, Native 155/155, Backend localhost 20/20, Flutter test 10/10, Analyze 0 issue. `npm ci --offline` không hoàn tất do npm cache thiếu một tarball; Backend test dùng dependency workspace có lockfile hash trùng. Đây là giới hạn clean-install portability, không phải functional PASS.
- Word bàn giao 10 chương, mục lục tự động, 8 trang đã render/kiểm trực quan; Excel 17 sheet với 278 host ID duy nhất PASS, 81 acceptance NOT RUN và Bug Report 12 defect được verifier đối chiếu. Secret pattern scan PASS; không đóng gói credential/cache. Ba production flag vẫn false.
- **INTEGRATION CANDIDATE PACKAGING COMPLETE; SOFTWARE QUALITY GATE PASS ở mức host; FULL INTEGRATION HANDOVER PARTIAL; PRODUCTION NOT READY.** Firebase ingress sạch, Cloud/Live authority/ACK/provisioning, GPIO12/camera/SD/runtime HW, phone APK/FCM và 81 nghiệm thu còn chờ các nhóm tiếp nhận. Xem `docs/reports/PROMPT15_5_FINAL_INTEGRATION_HANDOVER.md`.
