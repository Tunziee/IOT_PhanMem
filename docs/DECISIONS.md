# DECISIONS — SnapDoor IoT

Trạng thái (PRE-01 mục 3):
- `ACCEPTED` — quyết định nội bộ về **công cụ/quy trình**, đã áp dụng và có bằng chứng; không thay đổi yêu cầu sản phẩm.
- `PROVISIONAL` — đang dùng cho phát triển với giá trị tạm; **chưa** được nhóm phê duyệt.
- `OPEN` — chưa có quyết định.
- `VERIFIED` — đã kiểm chứng bằng bằng chứng phù hợp (chưa có mục nào ở mức phần cứng/Cloud).

Không mục nào ở trạng thái `APPROVED` (chưa có phê duyệt chính thức của nhóm). Agent không tự chuyển PROVISIONAL/OPEN thành APPROVED.

## 1. Quyết định công cụ / quy trình

| ID | Ngày | Quyết định | Trạng thái | Căn cứ / ghi chú |
|---|---|---|---|---|
| D-001 | 2026-12-01 | Thư mục gốc dự án lúc đó = `D:\DoAn_IoT` | ACCEPTED tại 01/12; đã được thay thế bởi D-015 | Lưu lịch sử PRE-00/PRE-01; từ 03/12 dùng workspace C: theo xác nhận người dùng, không dùng D: để làm việc hiện tại |
| D-002 | 2026-12-01 | PlatformIO Core trong penv; đã thêm vào PATH user | ACCEPTED | `env_check.log`; phụ lục A PREPARATION_REPORT |
| D-003 | 2026-12-01 | Cố định `platformio/espressif32 @ 7.1.3` (Arduino-ESP32 2.0.17) và `bblanchon/ArduinoJson @ 7.4.3` | ACCEPTED | `build_01_unpinned.log`, `build_02_pinned.log`, `build_05_pre01.log` |
| D-004 | 2026-12-01 | `huge_app.csv` (app0 3 MB, không OTA) | ACCEPTED | docx 4.2; OTA ngoài phạm vi |
| D-005 | 2026-12-01 | `monitor_speed`/`upload_speed` = 115200 | ACCEPTED | docx 4.2 |
| D-006 | 2026-12-01 | Test case tại `docs/testing/TEST_CASES.md`, sinh từ Excel bằng `scripts/extract_reference.py` | ACCEPTED | SOURCE_CONFLICTS D14 |
| D-007 | 2026-12-01 | Mâu thuẫn nguồn ghi tại `docs/requirements/SOURCE_CONFLICTS.md` | ACCEPTED | Prompt Pack A.2 |
| D-008 | 2026-12-01 | Thứ tự tham chiếu khi mâu thuẫn: docx (baseline phát triển tạm) > Excel > Pics > pptx | **PROVISIONAL** | Người dùng chỉ xác nhận "pptx là thông tin bổ sung". Thứ tự đầy đủ **chưa** được nhóm phê duyệt (PRE-01 mục 13) — hạ từ ACCEPTED xuống PROVISIONAL |
| D-009 | 2026-12-01 | Kết quả test ở file riêng; Status chỉ NOT RUN/PASS/FAIL/BLOCKED; mức bằng chứng ở cột riêng | ACCEPTED (quy trình) | Data validation Excel G11:G59 |
| D-010 | 2026-12-01 | Test native: WinLibs GCC 16.2.0 + `platformio/native @ 1.2.1` + Unity | ACCEPTED | `native_pre01.log` 16/16 |
| D-011 | 2026-12-01 | Gate duyệt tham số: tham số PROVISIONAL/OPEN phải có dòng ở đây trước khi dùng; báo người dùng trước khi sang mốc mới | ACCEPTED (quy trình) | — |
| D-012 | 2026-12-02 | Mock Cloud: Python 3.11 thư viện chuẩn, `tools/mock_cloud/`, chỉ 127.0.0.1, token tiền tố `MOCK-ONLY-` | ACCEPTED (công cụ test) | PRE-01 mục 9–10; Flask không cần vì phải điều khiển socket (mất ACK, treo). `mock_cloud_selftest.log` 27/27 |
| D-013 | 2026-12-02 | Chính sách sự kiện tách thành `src/services/AlarmPolicy` (logic thuần, cấu hình qua `config.h`), độc lập EventManager | ACCEPTED (kiến trúc nội bộ) | PRE-01 mục 6; test `test_native_policy` 11/11 |
| D-014 | 2026-12-02 | Firmware production không được chạy chế độ mock: `SNAPDOOR_ALLOW_INSECURE_MOCK` chỉ biên dịch được cùng `SNAPDOOR_TEST_PROFILE` | ACCEPTED (an toàn) | PRE-01 mục 9; `#error` trong `include/config.h` |
| D-015 | 2026-12-03 | Workspace làm việc hiện tại: `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`; giữ nguyên đường dẫn D: trong báo cáo lịch sử | ACCEPTED (địa điểm làm việc) | Người dùng xác nhận trực tiếp khi tiếp nhận bằng Codex |
| D-016 | 2026-12-03 | ID cục bộ mốc 02 lấy từ MAC đọc qua `ESP.getEfuseMac()` để ràng buộc cấu hình NVS; chưa dùng làm định danh Cloud chính thức | PROVISIONAL | Chờ nhóm Cloud & App thống nhất `device_id`/provisioning trước Prompt 08; không ghi eFuse |
| D-017 | 2026-12-03 | Adapter Firebase/Supabase dùng ingress HTTPS REST độc lập theo `API_CONTRACT.md` nháp: `PUT` JPEG rồi metadata, ACK `event_id`/provider/commit/object_path; metadata gửi `sync_status=NEW`, `timestamp=null` khi chưa có giờ hợp lệ | PROVISIONAL (Mock-first) | Prompt 06; Native 9/9, Mock adapter 10/10. Chờ Cloud/App xác nhận endpoint, auth, schema, ACK, `device_id` và metadata-only; không coi mock là production |
| D-018 | 2026-12-04 | Failover Prompt 07: Firebase→Supabase→SD khi lỗi tạm/ACK chưa rõ; 400/404/409/413 hoặc payload sai dừng gửi cùng payload; Pending đã có lỗi xác định được gắn `.blocked` không phá hủy. ACK Cloud đầy đủ mới ghi sidecar `.ack`, không xóa `.ready`/JPEG/JSON. Khi chưa provisioning, consumer suy giảm và không chụp/lưu giả. | PROVISIONAL (Mock-first) | Native 96/96, Sync Mock 8/8; chờ Cloud/App xác nhận chính sách failover, ACK/upsert, xử lý blocked/cleanup và board/SD thật |
| D-019 | 2026-12-04 | Prompt 08: Firebase là nguồn desired config/commands/heartbeat; network task chỉ gửi yêu cầu qua queue, control loop áp dụng NVS và GPIO, capture worker xử lý TEST_CAPTURE bất đồng bộ. Lệnh test cần UTC NTP hợp lệ; ledger NVS ghi IN_PROGRESS trước side effect, kết quả trước ACK; reboot IN_PROGRESS thành UNVERIFIED/FAILED và không thực thi lại. | PROVISIONAL (Mock-first) | Native 109/109, Remote Mock 9/9; schema/ACK/quyền, Cloud ID và HW chưa được xác nhận |

## 2. Baseline kỹ thuật (PRE-01 mục 4) — PROVISIONAL

| ID | Nội dung | Trạng thái | Nguồn |
|---|---|---|---|
| B-01 | VS Code + PlatformIO; AI Thinker ESP32-CAM; Arduino + C/C++ | PROVISIONAL (đã dùng thực tế, build OK) | docx 4 |
| B-02 | Module-based; event-driven; ngắt phần cứng + debounce phần mềm; FSM | PROVISIONAL | docx 5–6 |
| B-03 | FreeRTOS producer–consumer; queue chứa mô tả sự kiện, không chứa framebuffer | PROVISIONAL | docx 8.3; PRE-01 mục 5 |
| B-04 | HTTPS REST (P-005); Firebase chính → Supabase dự phòng → microSD | PROVISIONAL | docx 9, 11 |
| B-05 | SD_MMC 1-bit | PROVISIONAL (chờ HW-05/06) | docx 3.2 |
| B-06 | Wi-Fi duy trì khi khả dụng (P-012) | PROVISIONAL | SOURCE_CONFLICTS D7 |
| B-07 | Bucket ảnh riêng tư (P-013); backend gửi FCM (P-015) | PROVISIONAL | docx 9.1, 9.3 |
| B-08 | NVS lưu cấu hình; NTP UTC; `event_id` duy nhất + idempotency (upsert) | PROVISIONAL | docx 10 |

## 3. Thông số (PRE-01 mục 5) — tất cả PROVISIONAL, tập trung trong `include/config.h`

| ID | Thông số | Giá trị | Trạng thái | Căn cứ |
|---|---|---|---|---|
| P-001 | `DOOR_DEBOUNCE_MS` | 50 | PROVISIONAL | docx 6.1; cần đo |
| P-002 | `BUZZER_DEFAULT_DURATION_SEC` | 30 | PROVISIONAL | docx 7.2 |
| P-003 | `RETRY_INITIAL_DELAY_MS` / `RETRY_MAX_DELAY_MS` | 5000 / 60000 (nhân đôi → 5/10/20/40/60 s) + jitter | PROVISIONAL | docx 11.3; test native xác nhận chuỗi |
| P-004 | DISARMED: chụp ảnh + ghi log, không còi, không push (`DISARMED_CAPTURE_ENABLED`, `DISARMED_LOG_ENABLED`) | true / true | PROVISIONAL — **chưa được chấp thuận**, chưa nối camera thật | docx 6.2; SOURCE_CONFLICTS D15 |
| P-005 | Giao thức | HTTPS REST | PROVISIONAL | D1 |
| P-006 | `CAMERA_DEFAULT_FRAME_SIZE` / `CAMERA_FORMAT` | VGA / JPEG | PROVISIONAL | docx 8.1; D9 |
| P-007 | `BUZZER_MIN/MAX_DURATION_SEC` | 1 / 60 | PROVISIONAL | PRE-01 mục 5 |
| P-008 | `EVENT_QUEUE_SIZE`; `MAX_JPEG_IN_FLIGHT` | 8; 1 | PROVISIONAL | PRE-01 mục 5 ("không queue nhiều framebuffer"); `MAX_JPEG_IN_FLIGHT` do agent đề xuất |
| P-009 | `WIFI_CONNECT_TIMEOUT_MS`; `HTTP_CONNECT_TIMEOUT_MS`; `HTTP_RESPONSE_TIMEOUT_MS` | 10000; 5000; 10000 | PROVISIONAL | PRE-01 mục 5; `HTTPClient::setTimeout(uint16_t)` ≤ 65535 ms |
| P-010 | `HEARTBEAT_INTERVAL_MS`; `OFFLINE_THRESHOLD_MS` | 30000; 90000 | PROVISIONAL | PRE-01 mục 5; SOURCE_CONFLICTS D20 |
| P-011 | `CONFIG_POLL_INTERVAL_MS`; `COMMAND_POLL_INTERVAL_MS`; `COMMAND_EXPIRY_SEC` | 5000; 3000; 60 | PROVISIONAL | PRE-01 mục 5. Lưu ý: poll 3–5 s làm tăng lưu lượng/chi phí Cloud — cần nhóm Cloud đánh giá |
| P-012 | Wi-Fi duy trì khi khả dụng | — | PROVISIONAL | D7 |
| P-013 | Ảnh ở bucket riêng tư, trả `object_path` | — | PROVISIONAL | D3 |
| P-014 | **Nguồn cấu hình chính = Firebase.** Supabase không ghi đè cấu hình Firebase. Không truy cập được nguồn chính → dùng cấu hình hợp lệ gần nhất trong NVS, ghi thời điểm cập nhật cuối, đánh dấu "có thể đã cũ"; không chấp nhận lệnh không rõ nguồn gốc | — | PROVISIONAL — chờ Cloud & App | PRE-01 mục 12 (thay O-004) |
| P-015 | Backend gửi FCM; firmware chỉ ghi "notification intent" | — | PROVISIONAL | docx 9.1 |
| P-016 | Mức logic: cửa mở = HIGH; còi active HIGH | giả định | PROVISIONAL — **chưa đo** (`*_VERIFIED = false`) | HW-02, HW-04 |
| P-017 | `config_version` đơn điệu tăng; từ chối version cũ hơn/khác nội dung cùng version | — | PROVISIONAL | docx 10.3; PRE-01 mục 12 |
| P-018 | Retrigger khi còi đang hú: khởi động lại timer từ sự kiện mới (`BUZZER_RETRIGGER_RESTARTS_TIMER`) | true | PROVISIONAL — chỉ để triển khai và test logic; chờ nhóm duyệt | Prompt 02 yêu cầu có hành vi xác định; không thay P-004/O-001 |
| P-019 | Giới hạn capture cục bộ: thiếu PSRAM dùng QVGA/DRAM; JPEG quality 12; XCLK 20 MHz; tối đa 512 KiB/frame | QVGA / 12 / 20 MHz / 512 KiB | PROVISIONAL — giới hạn an toàn phát triển, chưa đo trên board; **không phải** giới hạn ảnh Cloud (O-002) | Prompt 03, docx 8.1; giữ VGA/JPEG khi có PSRAM |
| P-020 | Giới hạn metadata JSON Pending trong RAM | 2048 byte | PROVISIONAL — giới hạn bộ nhớ cục bộ, chờ đo trên board | Prompt 03, để tránh parse/đọc vô hạn |
| P-021 | `CAPTURE_TASK_STACK_BYTES`; `CAPTURE_TASK_PRIORITY` | 8192 byte; 1 | PROVISIONAL — build được, stack high-water/độ trễ runtime chưa đo | Prompt 04; cần đo trên ESP32-CAM thật |
| P-022 | Giới hạn HTTPS transport: tổng 20 s, response body 4096 B, header 1024 B | 20000 ms / 4096 B / 1024 B | PROVISIONAL — giới hạn cục bộ, không phải Cloud contract; DNS/TLS/socket call còn phụ thuộc thư viện | Prompt 05; đo độ trễ và heap trên board |
| P-023 | NTP UTC: `pool.ntp.org`, min epoch 2024-01-01, timeout 10 s, resync 6 h, holdover 24 h, rollback tolerance 2 s, drift tolerance 120 s | như mô tả | PROVISIONAL — chờ kiểm thử board/NTP và nguồn thời gian chuẩn | Prompt 05; không xác nhận thời gian trước NTP |
| P-024 | Network task stack/priority/tick | 8192 B / 1 / 100 ms | PROVISIONAL — runtime high-water và starvation chưa đo | Prompt 05; network không chạy trong control loop |
| P-025 | `PENDING_SCAN_INTERVAL_MS`, `NETWORK_HANDOFF_QUEUE_SIZE`, số Pending mỗi lượt replay | 5000 ms / 1 / 1 | PROVISIONAL — giới hạn tải phát triển, chưa đo latency/heap/SD scan trên board | Prompt 07; ưu tiên event mới, không giữ nhiều JPEG; cần đo hiệu năng |
| P-026 | Replay JPEG chỉ cấp phát đúng kích thước trên PSRAM; local `.ack`/`.blocked` là sidecar không xóa dữ liệu | tối đa P-019 (512 KiB) / `SYNCED1F|S`, `BLOCK1` | PROVISIONAL — chính sách phục hồi/cleanup và khả năng PSRAM chưa được nhóm duyệt | Prompt 07; tránh JPEG thứ hai trong DRAM, cần thử mất điện/SD thật |
| P-027 | Queue control request/result, remote capture; giới hạn lệnh mỗi poll và JSON lệnh | 2 / 2 / 1; 4; 512 B | PROVISIONAL — kích thước và latency chưa đo trên board | Prompt 08; zero-wait trong control loop, network không chờ capture đồng bộ |
| P-028 | TEST_BUZZER chỉ khi ARMED, buzzer_enabled và GPIO12 đã xác minh; thời lượng test hữu hạn | 1 giây (BUZZER_MIN_DURATION_SEC) | PROVISIONAL — chính sách test khi DISARMED còn OPEN, GPIO12 vẫn khóa | Prompt 08; không tạo cảnh báo cửa |
| P-029 | Ledger lệnh NVS, không tự evict ID hoặc chạy lại IN_PROGRESS | 16 slot, ghi/đọc lại trước side effect | PROVISIONAL — giới hạn dung lượng, flash wear và cleanup chưa được duyệt | Prompt 08; đầy thì block lệnh mới, cần đo reboot/power loss thật |
| P-030 | Số slot quarantine marker ACK hỏng trên microSD | 16 slot `.bad0`…`.bad15` cho mỗi marker; hết slot fail-closed, không tự xóa | PROVISIONAL — chỉ là giới hạn an toàn phát triển, cần nhóm chốt retention/cleanup và thử SD thật | Prompt 11, P09-DEF-01; giữ `.ready`/JPEG/JSON và marker hỏng để chẩn đoán |
| P-031 | Đường thử SD riêng của `esp32cam_hw_test` | Chỉ lệnh Serial rõ ràng mới tạo `/snapdoor_test/probe.bin` hoặc `/snapdoor_test/capture.jpg`; không ghi vào `/pending`, không overwrite file có sẵn | PROVISIONAL — kiểm chứng trên thẻ thật bởi nhóm phần cứng, không dùng ở production | Prompt 13; profile độc lập Cloud, ảnh thật chỉ khi người vận hành cho phép |

## 4. Vấn đề chưa quyết (OPEN)

| ID | Vấn đề | Trạng thái | Ghi chú |
|---|---|---|---|
| O-001 | BOOT_OPEN: có tạo sự kiện riêng không; có còi/chụp/push không | OPEN | Mặc định hiện tại: chỉ đọc & báo trạng thái ban đầu, **không** giả lập CLOSED→OPEN, không tạo DOOR_OPEN (`BOOT_OPEN_* = false`) |
| O-002 | Các giới hạn còn lại chưa có giá trị: dung sai còi (D21), số Pending tối đa/lượt đồng bộ, giới hạn log trên SD, kích thước ảnh tối đa gửi Cloud | OPEN | Chọn ở mốc liên quan, ghi PROVISIONAL tại đây trước khi dùng |
| O-003 | Durable Outbox (ghi SD trước upload) | OPEN — mặc định TẮT | docx 11.4; SOURCE_CONFLICTS D19; giao diện lưu trữ sẽ chừa chỗ nâng cấp |
| O-005 | Phạm vi pptx chưa có trong FR01–FR15 | OPEN | `docs/requirements/SCOPE_PENDING_APPROVAL.md` |
| O-006 | Hợp nhất lịch sử khi cùng `event_id` có ở cả Firebase và Supabase (mất ACK) | OPEN | Đề xuất: App hợp nhất theo `event_id`, ưu tiên bản Firebase; job đối soát định kỳ phía backend. Không cam kết exactly-once |
| O-007 | TEST_BUZZER/TEST_CAPTURE khi DISARMED và chính sách quyền thực thi chi tiết | OPEN | Firmware tạm block cả hai khi DISARMED; không tự chốt P-004 hoặc quyền App/backend |

## 5. Ghi chú Prompt 11 (05/12/2026)

Sửa P09-DEF-01/P09-DEF-02 trong phạm vi người dùng cho phép không biến D-018/D-019/P-030/O-007 thành APPROVED. Cơ chế marker quarantine không xóa Pending; thời hạn command được kiểm trước điểm bắt đầu còi/camera bằng UTC tin cậy và monotonic. Chính sách kết quả khi camera đã vào driver, retention/quarantine cleanup, ledger 16 slot và API error_code cần nhóm HW/Cloud/App xác nhận. Bằng chứng P11 ở `docs/reports/PROMPT11_BUG_FIX_REPORT.md`.

## 6. Prompt 15.1 — đề xuất Live Camera V1.1, chưa triển khai (05/12/2026)

Các dòng dưới đây chỉ đăng ký tham số/vấn đề theo D-011. **Không dòng nào được APPROVED**, chưa đặt hằng Live vào firmware; thiết kế chi tiết và người chịu trách nhiệm ở `docs/live_camera/LIVE_CAMERA_REQUIREMENTS.md` và báo cáo `docs/reports/PROMPT15_1_LIVE_CAMERA_DESIGN.md`.

| ID | Giá trị/vấn đề đề xuất | Trạng thái | Điều kiện chốt |
|---|---|---|---|
| L-01 | Một client/một phiên Live | PROVISIONAL | Cloud/App xác nhận use case và board đo tài nguyên |
| L-02 | MJPEG HTTPS tối đa VGA/JPEG hiện tại; nhịp thử 1 frame/giây | PROVISIONAL | Proof HTTPS và đo FPS/CPU/latency trên board |
| L-03 | Một slot copy JPEG PSRAM, tối đa 512 KiB như giới hạn event hiện tại | PROVISIONAL | Đo PSRAM/internal heap/fragmentation với camera, TLS, SD, Cloud đồng thời |
| L-04 | Session thử tối đa 60 giây, proof quyền phải mới hơn expiry | PROVISIONAL | Product/Cloud/Security chốt TTL/revocation freshness |
| L-05 | Tổng send deadline, frame acquisition budget và min heap/stack | OPEN | Đo pinned toolchain trên board; không tự đặt số |
| L-06 | Ledger JTI 16 slot/boot, đầy thì từ chối Start mới | PROVISIONAL | Cloud/App/Security chốt retention và sức chứa; chỉ dùng trong pure logic, production Live DISABLED |
| L-07 | Giới hạn transport thử: capability 1024 B, body 256 B, PEM cert/key mỗi loại 4096 B, HTTPS control 443/stream 8443 và ctrl 32768/32769, 2 sockets/listener, 8 KiB stack/task, send/recv 1 s, 2 KiB/chunk, 3 s/frame, mutex 10 ms; test-only retry 1 s/task 4 KiB | PROVISIONAL — chỉ để build/test transport bị khóa; L-05 vẫn OPEN | HW/Security/Cloud/App đo và duyệt trước khi bật production; không coi timeout per-call là tổng deadline |
| LIVE-O01 | Quyền xem khi DISARMED | OPEN | Product/Privacy; mặc định từ chối/Stop; không tự chốt P-004/O-007 |
| LIVE-O02 | Backend authority, capability/claim, device identity và Cloud mapping | OPEN | Cloud/App/Security duyệt hợp đồng DRAFT |
| LIVE-O03 | Cấp/lưu/xoay cert/private key HTTPS thiết bị và App cert pin | BLOCKED | Quy trình provisioning và kiểm chứng HW/App; không lưu key trong source/release |
| LIVE-O04 | Revocation freshness và chính sách khi mất Cloud nhưng LAN còn | OPEN | Cloud/Product/Security; stale proof thì đóng phiên |
| LIVE-O05 | Giới hạn event latency khi driver/handoff đang chặn | OPEN | Đo trên board và duyệt ngân sách latency; Live không được giành camera |
| LIVE-O06 | Live status trong heartbeat/schema và privacy log retention | OPEN | Cloud/App/Product; không sửa 6 endpoint V1.0 trước duyệt |

Prompt 15.2 đặt L-01–L-04 và L-06 trong `include/config.h` cho code thử nghiệm, nhưng `LIVE_CAMERA_ENABLED=false` và chưa có caller production cho HTTPS/phiên. Chuỗi canonical capability, `aud=snapdoor-live`, `scope=live:view` vẫn là hợp đồng **DRAFT** thuộc LIVE-O02; bộ kiểm chữ ký dùng được ở mức Native/compile, chưa có backend/provisioning. Không chuyển các dòng trên thành APPROVED.

## Prompt 15.2B — quyết định tích hợp chưa duyệt (05/12/2026)

| ID | Nội dung | Trạng thái | Điều kiện chốt |
|---|---|---|---|
| I-01 | GC2145 fallback RGB565→`frame2jpg`, quality 80, một buffer JPEG malloc; OV2640 giữ JPEG driver | PROVISIONAL | HW đo sensor PID, heap/PSRAM/CPU/latency, quyền sở hữu buffer và lỗi init |
| I-02 | MH-FMD Active-LOW/High-Z off; `BUZZER_LEVEL_VERIFIED=false` cho đến khi đo GPIO12/boot/5V/driver | PROVISIONAL | HW ký xác nhận điện áp/boot và mạch driver; không đổi pin |
| I-03 | Cloud `https://host[/base_path]` chỉ port 443, identity macro phải khớp ConfigManager, cả hai ingress hợp lệ mới configure; `CLOUD_INTEGRATION_ENABLED=false` | PROVISIONAL | Cloud/App xác nhận URL/CA/token/device ID, primary/secondary và schema ACK, staging test trước khi bật |
| I-04 | Thêm hai NTP server dự phòng, giữ trusted-time gate; không tăng handshake/header/stack theo C | PROVISIONAL | HW đo NTP/TLS timeout và resource trên board |
| I-05 | Supabase Edge ghi riêng rồi forward Firebase bằng `waitUntil`; HTTP 200 chỉ là Supabase ACK | OPEN — DRAFT kiến trúc | Cloud/App/Product chốt primary/secondary, Firebase ACK, replay/dedup/schema migration |
| I-06 | DoorGuard raw `stream_url` fail closed, chờ capability/Auth/App pin Live V1.1 | BLOCKED | Cloud/App/Security duyệt LIVE-O02/O03/O04 và tích hợp 5 API qua HTTPS |
