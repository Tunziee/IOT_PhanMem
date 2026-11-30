# REQUIREMENTS — SnapDoor IoT

Trích từ tài liệu gốc (`docs/reference/`). Không bổ sung yêu cầu mới; các mục "đề xuất" trong docx là PROVISIONAL, chưa kiểm chứng.

## 1. Yêu cầu chức năng FR01–FR15 (docx 2.1, nguyên văn)

| Mã | Yêu cầu | Tiêu chí nghiệm thu dự kiến |
|---|---|---|
| FR01 | Đọc cảm biến | Nhận đúng OPEN/CLOSED và trạng thái ban đầu. |
| FR02 | Chống nhiễu | Một lần mở hợp lệ tạo đúng một sự kiện; không lặp khi giữ mở. |
| FR03 | Chụp ảnh | Tạo ảnh JPEG hợp lệ hoặc báo lỗi rõ ràng. |
| FR04 | Điều khiển còi | Bật theo Armed và cấu hình; tự tắt theo thời gian. |
| FR05 | Wi-Fi | Kết nối lại tự động, không chặn giám sát cửa. |
| FR06 | Arm/Disarm | Áp dụng lệnh được xác thực; phản hồi trạng thái thực tế. |
| FR07 | Firebase | Lưu ảnh và bản ghi sự kiện vào Cloud chính. |
| FR08 | Supabase | Chuyển sang dự phòng khi lớp chính lỗi. |
| FR09 | microSD | Lưu ảnh, metadata khi Cloud không dùng được. |
| FR10 | Đồng bộ lại | Gửi Pending khi có mạng; không tạo bản ghi trùng. |
| FR11 | Nhật ký | Có event_id, thời gian, trạng thái và lỗi. |
| FR12 | Test từ xa | Nhận lệnh test còi, test ảnh; ACK kết quả. |
| FR13 | Cấu hình | Thời gian hú, bật/tắt còi, thông báo. |
| FR14 | Heartbeat | Báo trạng thái thiết bị và lần liên lạc gần nhất. |
| FR15 | Khôi phục | Giữ cấu hình và hàng đợi SD sau reboot. |

## 2. Yêu cầu phi chức năng (docx 2.2, 9.3, 13.2; slide 4)

| Mã | Yêu cầu | Nguồn |
|---|---|---|
| NFR01 | Phát hiện/phản hồi tại thiết bị trong khoảng 1–2 giây (mục tiêu ≤ 2 s); độ trễ chụp, upload Cloud, FCM đo riêng | docx 2.2, slide 4 |
| NFR02 | Không chặn vòng đọc cảm biến (HTTP, SD, camera ở worker) | docx 2.2, 6.1 |
| NFR03 | Giới hạn tài nguyên: queue hữu hạn, timeout hữu hạn, bộ nhớ không rò rỉ | docx 2.2, 8.3 |
| NFR04 | Chịu lỗi mạng: vẫn cảm biến, chụp, còi, lưu SD khi mất Wi-Fi/Cloud | docx 2.2, 11 |
| NFR05 | Có nhật ký (event_id, trạng thái, lỗi) | docx 2.2 |
| NFR06 | HTTPS xác thực chứng chỉ TLS; token riêng theo thiết bị, quyền tối thiểu; không khóa quản trị trong firmware; bucket riêng tư | docx 9.3 |
| NFR07 | Không cam kết: không mất dữ liệu tuyệt đối, thời lượng pin, tốc độ thông báo khi chưa đo | docx 2.2 |
| NFR08 | Đo lường theo t0–t4: phát hiện = t1−t0, chụp = t2−t1, upload = t3−t2, end-to-end = t4−t0; báo trung vị và lớn nhất | docx 13.2 |
| NFR09 | Không commit/in mật khẩu, token, service account; ảnh riêng tư | docx 4.4, TC_SEC_001 |

## 3. Module phần mềm (docx 5.1–5.2)

| Module | Hàm / trách nhiệm | Thư mục | FR |
|---|---|---|---|
| DoorSensor | begin(), update(), isOpen(), onChange() — xác nhận trạng thái | src/hardware | FR01, FR02 |
| Camera | begin(), capture(), release() — vòng đời buffer JPEG | src/hardware | FR03 |
| Buzzer | begin(), start(ms), stop(), update() — không chặn | src/hardware | FR04 |
| WiFiManager | begin(), update(), isConnected() — tái kết nối có backoff | src/network | FR05 |
| FirebaseService | uploadImage(event,data), saveEvent(event), fetchConfig() — mã lỗi rõ ràng | src/cloud | FR07 |
| SupabaseService | như trên, ingress độc lập | src/cloud | FR08 |
| SDStorage | begin(), savePending(), listPending(), load(), markSynced() | src/storage | FR09, FR15 |
| EventManager | createEvent(), enqueue() — mã sự kiện, metadata | src/services | FR11 |
| SyncManager | processNew(), retryPending() — failover và gửi lại | src/services | FR07–FR10 |
| ConfigManager | load(), apply(), persist() — kiểm tra và lưu NVS | src/services | FR06, FR13, FR15 |
| main / models / config | khởi tạo, điều phối, kiểu và tham số dùng chung | src, include | — |
| (hỗ trợ, nếu cần) TimeService, CommandManager, Logger, ICloudService | NTP; lệnh test + ACK; log; abstraction Cloud | — | FR11, FR12, FR14 |

FreeRTOS task đề xuất (docx 8.3): Sensor (cao), Alarm (cao), Capture (trung bình–cao), Network (trung bình), Sync (thấp).

## 4. Quy tắc bất biến
Tóm tắt (bản đầy đủ nằm trong file quy tắc agent cục bộ). Gồm: event-driven; ISR chỉ báo cờ; không delay dài; failover Firebase → Supabase → microSD, lớp thành công thì dừng; không xóa Pending trước ACK; không bỏ TLS; không tắt brownout/watchdog; không khóa quản trị trong firmware; event_id duy nhất qua reboot, cùng ID khi retry; camera lỗi → `image_status=ERROR`, không ảnh giả; NTP chưa đồng bộ → `timestamp=null`, `time_valid=false`; không đổi pinout; không PASS khi thiếu minh chứng.

## 5. Thông số kỹ thuật

| Thông số | Giá trị | Trạng thái | Nguồn |
|---|---|---|---|
| Board | AI Thinker ESP32-CAM, `esp32cam`, 4 MB flash, PSRAM | Cố định | docx 4.1 |
| Camera | OV2640, PIXFORMAT_JPEG, bắt đầu VGA | VGA = PROVISIONAL | docx 8.1 |
| Cảm biến cửa | MC-38, GPIO13 ↔ GND, INPUT_PULLUP, ngắt CHANGE | Cố định; mức logic chưa đo | docx 3.2 |
| Còi | Active buzzer 5V, GPIO12 | Cố định; active level chưa xác nhận | docx 3.2 |
| microSD | SD_MMC 1-bit (CLK14, CMD15, D0=2), 8–16 GB | Cố định | docx 3.2 |
| Debounce | 50 ms | PROVISIONAL | docx 6.1 |
| Còi | 30 s mặc định, tự tắt | PROVISIONAL | docx 7.2 |
| Retry backoff | 5/10/20/40/60 s (tối đa 60 s), jitter | PROVISIONAL | docx 11.3 |
| Serial | 115200 | Cố định | docx 4.2 |
| Phân vùng | huge_app.csv (app 3 MB, không OTA) | Cố định | docx 4.2 |
| Wi-Fi | 2.4 GHz | Cố định | docx 9.1 |
| Cloud | Firebase (Storage + RTDB + FCM qua backend) → Supabase (Storage + PostgreSQL) → microSD | Cố định | docx 9, 11 |
| Lưu cấu hình | Preferences/NVS | Cố định | docx 10.3 |
| Lưu ngoại tuyến | `/pending/<id>.jpg/.json/.ready`, `/logs/system.log`, `/synced/` | Cố định | docx 11.2 |
| Nguồn | Adapter 5V-2A + UPS 5V + pin 18650 | Phần cứng | slide 6, Pics/3 |

## 6. Phụ thuộc vào nhóm phần cứng
1. Xác nhận mức GPIO12 khi boot với module còi đã nối, điện trở kéo, active level của còi (R-01, R-02).
2. Xác nhận driver còi tương thích tín hiệu 3,3V; còi lấy 5V từ UPS (R-05, R-16).
3. Đo mức logic MC-38 thực tế (CLOSED=LOW?) (PINOUT mục 3).
4. Thử SD 1-bit cùng lúc với camera, MC-38 (cả cửa đóng/mở), còi (R-03).
5. Nguồn: adapter ≥ 2A, chống brownout, đo dòng khi chụp + Wi-Fi (R-07, R-08).
6. UPS có tín hiệu báo nguồn hay không; an toàn khi thử ngắt adapter (R-14, TC_PWR_001).
7. Board thật có PSRAM; thẻ microSD FAT32 8–16 GB.
8. Đế nạp ESP32-CAM-MB, cáp có dữ liệu, driver USB-UART.

## 7. Phụ thuộc vào nhóm Cloud & App
1. URL ingress Firebase và Supabase (staging), độc lập nhau.
2. Cơ chế xác thực token theo thiết bị; Root CA cho TLS.
3. Schema thật của config, event, heartbeat, command, ACK; upsert theo `event_id`.
4. Gửi FCM từ backend tin cậy; chống FCM trùng cho cùng event.
5. App đọc lịch sử cả hai Cloud và hợp nhất theo `event_id`.
6. Authority cấu hình khi có hai Cloud; App phân biệt desired và applied.
7. Ngưỡng offline heartbeat; thời hạn và định dạng lệnh TEST_BUZZER/TEST_CAPTURE.
8. Bucket riêng tư, kiểm tra gói/hạn mức Firebase Storage.

## 8. Vấn đề chưa thống nhất
Xem `docs/requirements/SOURCE_CONFLICTS.md` (mâu thuẫn giữa nguồn) và `docs/DECISIONS.md` mục PROVISIONAL / OPEN. Tóm tắt:
- Có chụp ảnh khi Disarmed không (P-004, quyền riêng tư).
- Chính sách BOOT_OPEN (O-001).
- REST hay MQTT (C-01).
- Lớp 2 chỉ Supabase hay Supabase/ImgBB (C-02).
- Ảnh public URL hay bucket riêng tư (C-03).
- Wi-Fi luôn bật hay chỉ bật khi cửa mở (C-07).
- Giới hạn queue/timeout/heartbeat/command expiry (O-002).
- Durable outbox (O-003), authority cấu hình hai Cloud (O-004).
