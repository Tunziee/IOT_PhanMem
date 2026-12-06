# RISK REGISTER — SnapDoor IoT

Mức: H (cao), M (trung bình), L (thấp). Mọi rủi ro đều OPEN — **là rủi ro, không phải lỗi đã xác nhận** (PRE-01 mục 3). Kiểm chứng phần cứng: `docs/HARDWARE_VERIFICATION_CHECKLIST.md`. Không tự sửa sơ đồ đấu nối; các mục "Cần xác nhận" thuộc nhóm phần cứng hoặc nhóm Cloud & App.

## 1. Phần cứng

| ID | Rủi ro | Mức | Nguồn | Cần xác nhận / hành động | Chủ | TC liên quan |
|---|---|---|---|---|---|---|
| R-01 | GPIO12 là chân strapping (MTDI, chọn điện áp flash). Nếu I/O module còi kéo GPIO12 lên HIGH lúc reset, board có thể không khởi động hoặc boot-loop | H | docx 3.3; datasheet ESP32 | Đo mức GPIO12 khi reset với module còi đã nối; xác nhận điện trở kéo trên module. Phương án eFuse cố định điện áp flash là **không đảo ngược** — chỉ nhóm phần cứng quyết định, firmware không tự làm | HW | TC_ALM_006, TC_ENV_001 |
| R-02 | Còi có thể hú khi boot nếu active level của module ngược với mức floating/pull của GPIO12 trước khi firmware cấu hình chân | H | docx 7.2 | Xác nhận active level (HIGH/LOW) của module 3 chân; firmware chỉ điều khiển được sau khi chạy | HW | TC_ALM_006 |
| R-03 | GPIO13 nối vật lý tới SD D3 trên board (theo sơ đồ chuẩn AI-Thinker — **chưa xác minh board thật**, HW-05/HW-06). Cửa đóng kéo GPIO13 xuống GND. Thẻ SD có thể vào chế độ SPI nếu D3 ở mức LOW khi nhận lệnh khởi tạo → SD_MMC 1-bit init thất bại hoặc chập chờn theo trạng thái cửa | H | docx 3.3; hành vi chuẩn thẻ SD (DAT3/CS) | Thử SD init cả khi cửa đóng và mở; thử camera + SD + MC-38 + còi cùng lúc | HW + SW | TC_SD_001, TC_SEN_001 |
| R-04 | GPIO12/13 xung đột SD_MMC 4-bit — bắt buộc 1-bit | M | docx 3.2–3.3 | Module dùng `SD_MMC.begin("/sdcard", true, false)` (1-bit, không auto format); chưa gọi trên board | SW | TC_SD_001 |
| R-05 | Buzzer 5V: tín hiệu điều khiển 3,3V có thể không đủ kích; không được cấp 5V vào GPIO hay cấp nguồn còi từ GPIO | H | docx 3.2–3.3, VAI TRÒ 7 | Xác nhận module có transistor/driver, ngưỡng I/O tương thích 3,3V | HW | TC_ALM_001 |
| R-06 | Đưa 5V trực tiếp vào GPIO hoặc chân 3.3V làm hỏng ESP32 | H | docx 3.2; Pics/3.jpg | Kiểm tra dây trước khi cấp nguồn | HW | — |
| R-07 | Nguồn không ổn định → Brownout reset (dòng đỉnh >300 mA khi Wi-Fi phát) | H | slide 8; docx 3.3 | Adapter ≥2A, dây ngắn, tụ lọc theo nhóm HW; **không** tắt brownout detector | HW | TC_ENV_001, TC_PWR_001 |
| R-08 | Camera + Wi-Fi cùng lúc làm tăng dòng tiêu thụ, sụt áp khi chụp/upload | M | VAI TRÒ 7 | Đo dòng/áp khi chụp + upload | HW | TC_CAM_003, TC_PERF_001 |
| R-09 | Thiếu/lỗi PSRAM → không cấp được frame buffer JPEG kích thước lớn | M | docx 8.1 | Module kiểm tra `psramFound()` và dung lượng, fallback QVGA/DRAM/1 buffer (P-019); vẫn phải thử trên board | SW | TC_CAM_001, TC_CAM_003 |
| R-10 | Thẻ nhớ không tương thích, sai định dạng (cần FAT32), hỏng hoặc đầy | M | docx 11.2 | Dùng thẻ 8–16 GB FAT32; firmware không tự format | HW + SW | TC_SD_002, TC_SD_003 |
| R-11 | Lỗi COM / driver USB-UART / cáp không truyền dữ liệu / BOOT-RESET sai trên đế ESP32-CAM-MB. Hiện tại **không phát hiện cổng COM nào** trên máy | M | docx 4.3; env_check.log | Cắm board, kiểm tra Device Manager, cài driver CH340 nếu cần (cần quyền Admin) | Người dùng | TC_ENV_001 |
| R-12 | GPIO0/GPIO2 strapping: camera XCLK (0) và SD D0 (2) ảnh hưởng chế độ nạp | M | Pinout AI-Thinker | Nạp qua đế MB; tháo thẻ SD nếu nạp lỗi | HW | TC_ENV_001 |
| R-13 | Mất điện lưới làm router mất điện cùng lúc → ESP32 còn chạy bằng UPS nhưng mất mạng | M | slide 22; docx 3.3 | Lưu SD Pending; không cam kết gửi cảnh báo mất điện | SW | TC_PWR_001, TC_NET_003 |
| R-14 | Không xác định được trạng thái nguồn UPS (adapter/pin) nếu module UPS không có chân báo | M | docx 3.3 | Nhóm HW cho biết UPS có tín hiệu báo nguồn không; nếu không, firmware không tuyên bố phát hiện mất điện | HW | TC_PWR_001 |
| R-15 | Thời lượng pin 4–7 giờ chỉ là ước tính (slide 22), chưa đo | L | slide 22 | Đo thực tế khi UPS an toàn; không tự điền số | HW | TC_PWR_001 |
| R-16 | Nguồn còi: Pics/3.jpg và 2.jpg ghi 5V lấy trực tiếp từ UPS (đường riêng); Pics/1.jpg vẽ dây 5V còi gần chân ESP32-CAM | L | Pics/1–3 | Xác nhận đi dây thực tế | HW | TC_ALM_001 |

## 2. Phần mềm / tích hợp

| ID | Rủi ro | Mức | Hành động | TC |
|---|---|---|---|---|
| R-20 | **Cửa sổ mất dữ liệu (cloud-first, Durable Outbox TẮT):** từ lúc chụp ảnh tới khi (a) Cloud ACK đủ ảnh+metadata hoặc (b) Pending ghi xong `.ready`, ảnh chỉ nằm trong RAM. Mất điện/reset/watchdog trong cửa sổ này → mất ảnh và event. Độ dài cửa sổ ≈ thời gian chụp + thời gian thử Firebase (tối đa HTTP_CONNECT 5 s + RESPONSE 10 s cho mỗi request) + thử Supabase (tương tự) + ghi SD; trường hợp xấu có thể > 30 s. UPS giảm nhưng không loại bỏ rủi ro (brownout, crash). | M | Đo cửa sổ thực tế (TC_PERF_001 t0–t3); giao diện lưu trữ chừa chỗ Durable Outbox (O-003); quyết định bật/tắt sau khi nhóm duyệt | TC_SYNC_004, TC_PERF_001 |
| R-21 | Mất ACK sau khi Cloud đã lưu → retry/fallback có thể lưu ở cả hai Cloud | M | Cùng `event_id`, upsert; App hợp nhất theo ID | TC_SYNC_002, TC_CLOUD_003 |
| R-22 | Chưa có endpoint/token/CA thật → không thể test Cloud thật | H | Kiểm thử bằng mock riêng; Cloud thật = BLOCKED | TC_CLOUD_*, TC_APP_* |
| R-23 | TLS cần đồng hồ hợp lệ; NTP chưa đồng bộ có thể làm xác minh chứng chỉ thất bại | M | Giữ event, lưu SD, thử lại; không bỏ TLS | TC_CLOUD_006, TC_EVT_003 |
| R-24 | Debounce 50 ms bỏ qua sự kiện mở ngắn hơn ngưỡng | L | Ghi giới hạn; đo thực tế | TC_SEN_004, TC_SEN_005 |
| R-25 | Chi phí/hạn mức Firebase Storage chưa kiểm tra | M | Nhóm Cloud kiểm tra gói dịch vụ | TC_CLOUD_001 |
| R-26 | FCM phụ thuộc Firebase; khi Firebase gián đoạn có thể không có push | M | Ghi giới hạn; không cam kết tốc độ thông báo | TC_APP_002 |
| R-27 | Chế độ chụp khi Disarmed liên quan quyền riêng tư; chưa chốt | M | P-004 chờ nhóm chốt | TC_ALM_002 |
| R-28 | Cùng `event_id` có thể tồn tại ở **cả Firebase và Supabase** (mất ACK Firebase rồi fallback). Không thể đảm bảo exactly-once giữa hai hệ thống độc lập | M | Giữ cùng `event_id`; App hợp nhất theo ID; backend đối soát (O-006); không tuyên bố exactly-once | TC_SYNC_002, TC_CLOUD_003 |
| R-29 | Kết quả trên Mock Cloud bị hiểu nhầm là đã tích hợp Cloud thật | M | Mock gắn nhãn MOCK ONLY; D-009 (mức bằng chứng MOCK ≠ PASS); README mock nêu giới hạn | TC_CLOUD_*, TC_SYNC_*, TC_APP_* |
| R-30 | Chế độ mock (không TLS/token giả) lọt vào firmware production | H | `#error` trong `config.h` nếu `SNAPDOOR_ALLOW_INSECURE_MOCK` không kèm `SNAPDOOR_TEST_PROFILE` (D-014); token mock tiền tố `MOCK-ONLY-` | TC_SEC_001, TC_CLOUD_006 |
| R-31 | Poll config 5 s / command 3 s (P-011) tăng lưu lượng, pin UPS và chi phí Cloud | M | Nhóm Cloud đánh giá; có thể giãn chu kỳ | TC_APP_001, TC_CMD_001 |
| R-32 | `DISARMED_CAPTURE_ENABLED = true` (P-004) chưa được chấp thuận — chụp ảnh khi Disarmed liên quan quyền riêng tư | M | Chưa nối camera thật; chỉ bật sau khi nhóm chấp thuận; đổi được bằng cấu hình (AlarmPolicy) | TC_ALM_002 |
| R-33 | File `.tmp` hoặc cặp JPEG/JSON chưa đủ sau mất điện vẫn chiếm chỗ; nếu xóa tự động có thể làm mất chứng cứ/Pending | M | `SDStorage::recover()` chỉ phân loại, không xóa/ghi đè; cần quy trình xử lý và test mất điện thật trước khi chốt cleanup | TC_SD_003, TC_SD_004 |
| R-34 | Số RAM/Flash build mốc 03 chưa đại diện cho pipeline Camera/SD tích hợp vì linker có thể loại bỏ hàm chưa được `main.cpp` gọi | L | Đã đo lại build Prompt 04: 27.844 B RAM / 469.213 B Flash; runtime vẫn chưa đo trên board | TC_CAM_003, TC_PERF_002 |
| R-35 | Prompt 07 có consumer nhưng chưa có provisioning Cloud nên `readyFor()` từ chối capture; event trong queue vẫn có thể bị từ chối/mất. Ngay cả sau provisioning, queue đầy hoặc mất điện trước Cloud ACK/SD `.ready` vẫn làm mất dữ liệu (O-003). | H | Ghi `NoConsumer`, queue/rejected counters; giữ còi tại chỗ; cấp provisioning tin cậy và đo cửa sổ mất dữ liệu; không tự bật Durable Outbox | TC_SEN_007, TC_PERF_002, TC_EVT_002 |
| R-36 | Event ID phụ thuộc epoch NVS được commit lúc boot. Xóa/hỏng NVS, restore flash cũ hoặc clone device ID có thể trùng ID; NVS unavailable từ chối event. | M | Không tạo ID khi advance lỗi; kiểm thử reset/power loss, phân quyền provisioning và chống clone trên board/backend | TC_EVT_001 |
| R-37 | FreeRTOS queue/task và camera/SD worker mới có bằng chứng build/native; stack high-water, heap/PSRAM, GPIO đồng thời và scheduling chưa được đo trên board. | H | Test board với tải, slow consumer, reset, thẻ lỗi; theo dõi high-water/heap; P-021 vẫn PROVISIONAL | TC_PERF_002, TC_CAM_003, TC_SD_001 |
| R-38 | DNS, TCP, TLS handshake và socket write có thể chặn lâu hơn tổng budget 20 s do giới hạn Arduino WiFiClientSecure; Prompt 06 đã giữ đường `HttpsTransport::request` trong firmware nhưng chưa chạy TLS trên ESP32. | H | Chỉ gọi từ network worker; timeout connect/handshake/socket/read và tổng budget ở lớp parser; đo thực trên board với DNS/TLS stall | TC_NET_002, TC_CLOUD_006, TC_PERF_002 |
| R-39 | Thiếu credentials/endpoint/token/CA chính thức; hostname mismatch và chuỗi chứng chỉ có thể cùng được thư viện báo `InvalidCertificate`; không chứng minh phân loại chi tiết trên board. | M | Không có secrets.h thì Wi-Fi unconfigured; từ chối HTTPS nếu CA/time chưa hợp lệ; không redirect; cần CA/host từ nhóm Cloud & App, kiểm thử chứng chỉ thật | TC_CLOUD_006, TC_SEC_001 |
| R-40 | NTP và RTC hệ thống có thể nhảy giờ; holdover/độ lệch 120 s là P-023 chưa đo. Sự kiện trước NTP không được gán giờ upload. | M | Anchor uptime + UTC sau sync, phát hiện rollback/drift, giữ event cũ; đo mất mạng/đồng bộ lại trên board | TC_EVT_003 |
| R-41 | Schema/ACK/đường dẫn object/metadata-only hiện chỉ là API draft và Mock Cloud; backend thật có thể khác, hoặc ACK 2xx không chứng minh lưu bền. | H | Nhóm Cloud/App xác nhận contract, token/CA, mẫu request/response và ràng buộc upsert; test Cloud thật có quyền trước nghiệm thu | TC_CLOUD_001–006 |
| R-42 | Handoff đồng bộ/lease đã có trong firmware nhưng chưa chạy board. Capture Worker có thể chờ network task khi DNS/TLS/socket bị chặn lâu; queue 8 có thể đầy dù sensor/alarm vẫn chạy. Không có caller timeout hủy request an toàn. | H | Đo thời gian chờ, queue high-water, stack/heap và watchdog trên board; cấu hình timeout thực tế/chiến lược hủy chỉ sau khi xác minh thư viện | TC_EVT_002, TC_SYNC_004, TC_PERF_002 |
| R-43 | `event_id` hiện dùng ID cục bộ MAC-derived, không phải `device_id` Cloud đã provision. Adapter từ chối ID không khớp tiền tố; nếu tự ghép ID mới có thể phá idempotency. | H | Nhóm Cloud/App cấp định danh/provisioning và xác nhận cách ánh xạ ID trước khi bật consumer; không tự lấy MAC làm ID chính thức | TC_EVT_001, TC_CLOUD_001 |
| R-44 | Marker `.ack` có đường phục hồi không phá hủy ở mức Native P11 sau ACK Cloud mới, nhưng FAT rename/power-loss/SD thật, giới hạn 16 slot quarantine và cleanup chưa xác minh. Marker `.blocked` vẫn có thể hỏng và cần xử lý thủ công. | M | Kiểm thử cắt nguồn và SD thật, chốt D-018/P-030/retention; không tự công nhận marker hỏng là ACK | TC_SYNC_002, TC_SD_004 |
| R-45 | Replay nạp JPEG đúng kích thước vào PSRAM; nếu PSRAM thiếu/hỏng, Pending vẫn còn nhưng chưa replay được. Một lượt scan thư mục trên SD lớn có thể chiếm thời gian network task. | H | Đo PSRAM/heap, latency scan, stack high-water trên board; điều chỉnh P-025/P-026 sau profiling | TC_SYNC_001, TC_CAM_003, TC_PERF_002 |
| R-46 | Cloud có thể commit Firebase nhưng mất ACK rồi Supabase cũng commit cùng `event_id`; Mock chứng minh hai bản ghi độc lập. App/backend chưa xác nhận dedup/đối soát, không thể tuyên bố exactly-once. | M | Giữ cùng ID; nhóm Cloud/App chốt upsert, unique constraint và App merge theo O-006; test Cloud thật khi được cấp quyền | TC_SYNC_002, TC_CLOUD_003 |
| R-47 | Chưa có provisioning Cloud chính thức; ConfigManager/event ID hiện gắn MAC-derived local ID nên desired config/TEST_CAPTURE có Cloud device_id khác sẽ bị từ chối. | H | Giữ fail-closed; nhóm Cloud/App cấp định danh, CA, token và ánh xạ ID được duyệt trước khi bật production | TC_CFG_001, TC_CMD_001, TC_EVT_001 |
| R-48 | Ledger lệnh NVS chỉ 16 slot, không evict để tránh replay; đầy sẽ block lệnh mới. Ghi nhiều lần có flash wear, reset giữa side effect và ghi kết quả chỉ biết UNVERIFIED. | H | Đo NVS/power loss thật; nhóm duyệt retention/cleanup và giới hạn tần suất; không tuyên bố exactly-once | TC_CMD_001, TC_CMD_002 |
| R-49 | Queue kết quả control/capture và network task chưa được đo trên FreeRTOS; DNS/TLS/SD scan có thể trì hoãn ACK/heartbeat hoặc làm mất completion nếu queue đầy. | H | Đo queue/stack/heap/latency trên board, fault injection; không chạy HTTP trong control loop và không chờ capture đồng bộ ở network | TC_CMD_001, TC_PERF_002, TC_APP_001 |
| R-50 | Heartbeat hiện dùng scan SD mỗi chu kỳ để đếm Pending; nếu scan không hoàn tất gửi pending_count=null, App/backend có thể không chấp nhận theo schema draft. Camera health để null vì chưa xác minh. | M | Nhóm Cloud xác nhận schema unknown/null; đo thời gian SD scan và giới hạn tải; kiểm chứng App offline 90 s | TC_APP_001, TC_SYNC_001 |
| R-51 | API control plane/ACK và quyền TEST_BUZZER/TEST_CAPTURE chỉ kiểm thử Mock; chính sách DISARMED còn OPEN. Cấu hình Mock không chứng minh quyền Cloud production. | H | Nhóm Cloud/App xác nhận schema, auth, permission, ACK, desired/applied và P-004/O-007; test Cloud/App thật trước nghiệm thu | TC_CFG_001, TC_CMD_001, TC_APP_002 |
| R-52 | DISARMED được áp dụng khi một lần capture đã vào driver camera có thể không hủy được ảnh đang chụp; cờ atomic ngăn request còn chờ nhưng không là ranh giới quyền riêng tư tuyệt đối cho thao tác đã bắt đầu. | H | Giữ production capture fail-closed khi chưa provisioning/P-004; nhóm chốt chính sách hủy/hoàn tất, kiểm thử race trên board trước khi bật Remote Capture | TC_CMD_002, TC_ALM_002 |

## 3. Bằng chứng Prompt 09 và defect liên quan

- R-44 đã được tái hiện bằng fake SD: `.ack` ghi dở dẫn đến `LocalAckFailed/WriteFailed`, thử lại cùng ID dẫn đến `LocalAckFailed/Corrupt`; Pending được giữ nhưng không tự hoàn tất. Xem P09-DEF-01 và `native_sync_fault_prompt09.log`. Chưa có bằng chứng SD vật lý.
- P09-DEF-02: deadline lệnh chỉ được kiểm tại `CommandManager::accept`, không tại side effect sau queue. Đây là đường lỗi mã xác nhận; độ trễ/khả năng xuất hiện trên board chưa đo. Thuộc rủi ro scheduling R-49 và quyết định O-007.
- R-37/R-38/R-42/R-45/R-49/R-52 vẫn OPEN vì Native/Mock không đo heap, PSRAM, FreeRTOS, GPIO, TLS socket thực hoặc race camera driver.

## 4. Đối chiếu Prompt 10 — Final Audit (04/12/2026)

- P09-DEF-01 vẫn OPEN (M/P2): `pio test -e native -f test_native_sync` 18/18, trong đó fault injection xác nhận `.ack` ghi dở làm retry kẹt `LocalAckFailed/Corrupt` dù `.ready` và payload vẫn còn trong fake FS. Liên quan R-44 và D-018; độ bền byte trên SD vật lý chưa kiểm chứng. Cần chính sách phục hồi marker trước khi sửa ở Prompt 11.
- P09-DEF-02 vẫn OPEN (M/P2): `CommandManager::accept` kiểm expiry lúc nhận nhưng `ControlRequest` không mang deadline và `main.cpp` không kiểm lại trước TEST_BUZZER/TEST_CAPTURE. Native remote 13/13 chỉ kiểm nhận lệnh; chưa có fake-clock/board chứng minh race khi chờ queue. Liên quan R-49, R-52, O-007/D-019; cần chốt semantics deadline và hành vi capture đã vào driver.
- R-47/R-22/R-51 vẫn OPEN: không có caller production cho `configureCloud()`, thiếu endpoint/CA/token/Cloud device ID; local `SD-<MAC>` có thể khác ID backend. Không xác nhận auth, TLS, quyền Cloud/App từ Mock localhost.
- R-48 vẫn OPEN: ledger 16 slot không evict; full chặn command mới. Cần chốt retention, replay horizon, ID reuse và reset/power loss trước khi thay đổi chính sách.
- R-20/R-37/R-38/R-42/R-45/R-49/R-52 vẫn OPEN: cloud-first còn cửa sổ dữ liệu chỉ trong RAM; chưa đo heap/PSRAM/stack/queue/latency và camera/SD/GPIO trên board. Build/native/mock không đóng các rủi ro này.
- `CloudEndpoint` giữ con trỏ chuỗi `const char*` khi copy cấu hình; hiện chưa có caller production nên chưa có bằng chứng dangling pointer runtime. Khi bổ sung provisioning, phải bảo đảm vòng đời dữ liệu hoặc sở hữu bản sao. Theo dõi như rủi ro tích hợp, chưa phân loại là defect mới.
- Các tài liệu README, kiến trúc và API contract còn mô tả cũ/mâu thuẫn NTP; cần cập nhật có kiểm soát trong backlog tài liệu. Không coi các điểm này là bằng chứng lỗi firmware mới.

## 5. Đối chiếu Prompt 11 — Bug Fixing (05/12/2026)

- P09-DEF-01 RESOLVED **chỉ ở mức BUILD/NATIVE/MOCK**: `.ack.tmp` được readback trước/sau rename; marker hỏng/stale temp được giữ `.badN` sau Cloud ACK mới. R-44 vẫn OPEN vì chưa thử SD/FAT, reset/mất nguồn thật; giới hạn quarantine P-030 và retention/cleanup D-018 chưa được duyệt. Marker `.blocked` chưa có cùng cơ chế recovery.
- P09-DEF-02 RESOLVED **chỉ ở mức BUILD/NATIVE/MOCK**: deadline UTC và monotonic đi qua queue, guard tại ranh giới side effect, expired/clock invalid/policy block không gọi còi/camera trong Native fixture. R-49/R-52/O-007 vẫn OPEN vì chưa đo scheduling/driver thật và chính sách thao tác đã bắt đầu chưa chốt.
- R-20, R-37/R-38/R-42/R-45, R-47/R-48/R-51 vẫn OPEN. Cloud-first power-loss window, heap/PSRAM/stack/queue, provisioning, ledger 16 slot, auth/quyền Cloud/App cần bằng chứng thật. Không dùng Build/Mock để đóng các rủi ro này.

## Prompt 15.2B — rủi ro tích hợp (05/12/2026)

- **R-INT-01 OPEN:** GC2145 RGB565→JPEG software có thể tăng CPU/heap/PSRAM và event latency; build không đo được. HW phải kiểm cả OV2640/GC2145 và quyền sở hữu buffer với Door/Remote/Live cùng tải.
- **R-INT-02 OPEN:** MH-FMD Active-LOW trên GPIO12 là strapping pin; chưa có điện áp/boot/mạch driver được ký duyệt. `BUZZER_LEVEL_VERIFIED=false`, không dùng thao tác rút/cắm dây làm giải pháp.
- **R-INT-03 OPEN:** Supabase gateway C trả ACK trước Firebase background forward, schema boot_id/timestamp và bảng khác root backend. Không coi Supabase 200 là Firebase commit; cần contract và reconciliation.
- **R-INT-04 OPEN:** Cloud endpoint dùng pointer đến CA/token/host/base path; `main.cpp` dùng static host/path và macro local có lifetime tĩnh nhưng identity có thể không khớp ConfigManager nên fail closed. Cần provisioning/rotation đã duyệt.
- **R-INT-05 OPEN:** DoorGuard chưa có capability/Auth/App pin/5 API; raw stream_url đã fail closed, Live App E2E NOT RUN. LIVE-O01–O06 giữ nguyên.

## Prompt 15.2C — rủi ro còn mở (06/12/2026)

- **R-INT-06 OPEN:** `backend/` có local store và auth staging; 7/7 test chỉ localhost, chưa chứng minh Firebase/Supabase durable ACK, quyền sở hữu device hoặc FCM delivery. Credential mặc định/log đã loại bỏ, production auth vẫn cần Cloud/Security phê duyệt.
- **R-INT-07 OPEN:** Firebase ingress source sạch chưa có; thư mục tham chiếu chỉ có credential local, không đưa vào canonical source. Supabase Edge copy nguyên văn là DRAFT và chưa cùng bảng/schema với Backend.
- **R-INT-08 OPEN:** App host analyze/test PASS nhưng APK debug bị disk full; không có APK/thiết bị/App E2E. Live capability/pin/revoke vẫn BLOCKED, 81 TC nghiệm thu NOT RUN.

## Prompt 15.4A — cập nhật rủi ro (06/12/2026)

- **R-INT-06 OPEN, phạm vi thu hẹp:** Backend device token đã ràng principal, strict timestamp và wire schema heartbeat/config/command; 23 QC độc lập và 20 Backend test PASS localhost. Token rotation/revocation, Cloud DB ownership, Firebase/Supabase ACK bền và FCM vẫn chưa kiểm thật.
- **R-INT-08 OPEN, tình trạng build thay đổi:** debug APK nay build SUCCESS với hash trong báo cáo 15.4A; signed release, phone E2E, capability/pin/revoke và 81 TC vẫn chưa có bằng chứng. Không dùng debug APK để đóng rủi ro tích hợp.

## Prompt 15.5 — giới hạn bàn giao IC1 (06/12/2026)

- **R-REL-01 OPEN:** `npm ci --offline` trên staging Backend không hoàn tất vì npm cache của host thiếu `yallist-4.0.0.tgz`. Source/lockfile trong IC1 khớp và 20/20 test localhost chạy với dependency workspace đã cài, nhưng chưa chứng minh cài sạch ở máy thứ hai. Nhóm Cloud/QC chạy `npm ci` trong môi trường có registry/cache đầy đủ trước tiếp nhận triển khai; giữ log FAIL trong gói.
- **R-INT-07/R-INT-08 vẫn OPEN:** IC1 đã có ZIP/manifest/Word và debug APK kiểm hash, nhưng Firebase ingress sạch, Cloud/Live contract, phone/board E2E và 81 nghiệm thu còn thiếu. Packaging PASS không làm thay đổi trạng thái tích hợp/production.
