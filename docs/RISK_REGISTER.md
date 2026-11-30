# RISK REGISTER — SnapDoor IoT

Mức: H (cao), M (trung bình), L (thấp). Trạng thái ban đầu: OPEN. Không tự sửa sơ đồ đấu nối; các mục "Cần xác nhận" thuộc nhóm phần cứng hoặc nhóm Cloud & App.

## 1. Phần cứng

| ID | Rủi ro | Mức | Nguồn | Cần xác nhận / hành động | Chủ | TC liên quan |
|---|---|---|---|---|---|---|
| R-01 | GPIO12 là chân strapping (MTDI, chọn điện áp flash). Nếu I/O module còi kéo GPIO12 lên HIGH lúc reset, board có thể không khởi động hoặc boot-loop | H | docx 3.3; datasheet ESP32 | Đo mức GPIO12 khi reset với module còi đã nối; xác nhận điện trở kéo trên module. Phương án eFuse cố định điện áp flash là **không đảo ngược** — chỉ nhóm phần cứng quyết định, firmware không tự làm | HW | TC_ALM_006, TC_ENV_001 |
| R-02 | Còi có thể hú khi boot nếu active level của module ngược với mức floating/pull của GPIO12 trước khi firmware cấu hình chân | H | docx 7.2 | Xác nhận active level (HIGH/LOW) của module 3 chân; firmware chỉ điều khiển được sau khi chạy | HW | TC_ALM_006 |
| R-03 | GPIO13 nối vật lý tới SD D3 trên board. Cửa đóng kéo GPIO13 xuống GND. Thẻ SD có thể vào chế độ SPI nếu D3 ở mức LOW khi nhận lệnh khởi tạo → SD_MMC 1-bit init thất bại hoặc chập chờn theo trạng thái cửa | H | docx 3.3; hành vi chuẩn thẻ SD (DAT3/CS) | Thử SD init cả khi cửa đóng và mở; thử camera + SD + MC-38 + còi cùng lúc | HW + SW | TC_SD_001, TC_SEN_001 |
| R-04 | GPIO12/13 xung đột SD_MMC 4-bit — bắt buộc 1-bit | M | docx 3.2–3.3 | Firmware dùng `SD_MMC.begin("/sdcard", true)`; không dùng 4-bit | SW | TC_SD_001 |
| R-05 | Buzzer 5V: tín hiệu điều khiển 3,3V có thể không đủ kích; không được cấp 5V vào GPIO hay cấp nguồn còi từ GPIO | H | docx 3.2–3.3, VAI TRÒ 7 | Xác nhận module có transistor/driver, ngưỡng I/O tương thích 3,3V | HW | TC_ALM_001 |
| R-06 | Đưa 5V trực tiếp vào GPIO hoặc chân 3.3V làm hỏng ESP32 | H | docx 3.2; Pics/3.jpg | Kiểm tra dây trước khi cấp nguồn | HW | — |
| R-07 | Nguồn không ổn định → Brownout reset (dòng đỉnh >300 mA khi Wi-Fi phát) | H | slide 8; docx 3.3 | Adapter ≥2A, dây ngắn, tụ lọc theo nhóm HW; **không** tắt brownout detector | HW | TC_ENV_001, TC_PWR_001 |
| R-08 | Camera + Wi-Fi cùng lúc làm tăng dòng tiêu thụ, sụt áp khi chụp/upload | M | VAI TRÒ 7 | Đo dòng/áp khi chụp + upload | HW | TC_CAM_003, TC_PERF_001 |
| R-09 | Thiếu/lỗi PSRAM → không cấp được frame buffer JPEG kích thước lớn | M | docx 8.1 | Kiểm tra `psramFound()` trên board; fallback độ phân giải/1 buffer | SW | TC_CAM_001, TC_CAM_003 |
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
| R-20 | Event đang ở RAM bị mất nếu reset giữa chừng khi chưa lưu bền (cloud-first, chưa bật durable outbox) | M | Ghi rõ giới hạn; O-003 chờ duyệt | TC_SYNC_004 |
| R-21 | Mất ACK sau khi Cloud đã lưu → retry/fallback có thể lưu ở cả hai Cloud | M | Cùng `event_id`, upsert; App hợp nhất theo ID | TC_SYNC_002, TC_CLOUD_003 |
| R-22 | Chưa có endpoint/token/CA thật → không thể test Cloud thật | H | Kiểm thử bằng mock riêng; Cloud thật = BLOCKED | TC_CLOUD_*, TC_APP_* |
| R-23 | TLS cần đồng hồ hợp lệ; NTP chưa đồng bộ có thể làm xác minh chứng chỉ thất bại | M | Giữ event, lưu SD, thử lại; không bỏ TLS | TC_CLOUD_006, TC_EVT_003 |
| R-24 | Debounce 50 ms bỏ qua sự kiện mở ngắn hơn ngưỡng | L | Ghi giới hạn; đo thực tế | TC_SEN_004, TC_SEN_005 |
| R-25 | Chi phí/hạn mức Firebase Storage chưa kiểm tra | M | Nhóm Cloud kiểm tra gói dịch vụ | TC_CLOUD_001 |
| R-26 | FCM phụ thuộc Firebase; khi Firebase gián đoạn có thể không có push | M | Ghi giới hạn; không cam kết tốc độ thông báo | TC_APP_002 |
| R-27 | Chế độ chụp khi Disarmed liên quan quyền riêng tư; chưa chốt | M | P-004 chờ nhóm chốt | TC_ALM_002 |
