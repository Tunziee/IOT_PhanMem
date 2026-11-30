# PINOUT — SnapDoor IoT (AI-Thinker ESP32-CAM)

Trạng thái: **CHƯA XÁC MINH TRÊN BOARD THẬT.** Tổng hợp từ tài liệu. Không tự sửa sơ đồ đấu nối; mọi thay đổi do nhóm phần cứng quyết định.

Nguồn: docx mục 3.2–3.3 và 8.2; `docs/reference/Pics/3.jpg` (bảng đấu nối chân); `Pics/1.jpg` (sơ đồ hệ thống); `Pics/2.jpg` (sơ đồ khối).

## 1. Linh kiện ngoài

| Linh kiện | Chân linh kiện | Nối tới | Chế độ / yêu cầu | Nguồn |
|---|---|---|---|---|
| Adapter 5V-2A + Jack DC | + / − | IN+ / IN− module UPS 5V | Nguồn chính ≥ 2A | 3.jpg |
| Pin 18650 (có bảo vệ) | + / − | B+ / B− module UPS 5V | Tự cấp khi mất điện lưới | 3.jpg |
| ESP32-CAM | 5V | OUT+ (5V) UPS | Cấp vào chân **5V**, không vào 3.3V | 3.jpg, docx 3.2 |
| ESP32-CAM | GND | OUT− UPS | GND chung toàn mạch | 3.jpg |
| MC-38 | Dây 1 | **GPIO 13** | `INPUT_PULLUP` + ngắt `CHANGE`; không phân cực | 3.jpg, docx 3.2 |
| MC-38 | Dây 2 | GND | — | 3.jpg |
| Active Buzzer 5V (module 3 chân) | VCC / GND / I/O | 5V (UPS) / GND / **GPIO 12** | Nguồn 5V lấy trực tiếp từ UPS; I/O phải tương thích 3,3V; không cấp còi từ GPIO | 3.jpg, docx 3.2 |
| microSD 8–16 GB | khe trên board | SD_MMC **1-bit** | CLK 14, CMD 15, D0 2 (cần xác minh board) | docx 3.2, 8.2 |

## 2. Camera OV2640 — pin map AI-Thinker (tham chiếu chuẩn, cần đối chiếu board)

| Tín hiệu | GPIO | Tín hiệu | GPIO |
|---|---|---|---|
| PWDN | 32 | Y9 | 35 |
| RESET | −1 (không dùng) | Y8 | 34 |
| XCLK | 0 | Y7 | 39 |
| SIOD (SDA) | 26 | Y6 | 36 |
| SIOC (SCL) | 27 | Y5 | 21 |
| VSYNC | 25 | Y4 | 19 |
| HREF | 23 | Y3 | 18 |
| PCLK | 22 | Y2 | 5 |

LED flash onboard: GPIO 4 (là SD D1 ở chế độ 4-bit; không dùng cho SD ở 1-bit).

## 3. Mức logic (giả định — phải đo)

| Tín hiệu | Giả định | Xác minh |
|---|---|---|
| MC-38 đóng (nam châm gần) | GPIO13 = LOW | Đo bằng chương trình docx mục 7.1 (TC_SEN_001) |
| MC-38 mở | GPIO13 = HIGH (pull-up) | như trên |
| Còi active level | Chưa biết (module 3 chân có thể active LOW hoặc HIGH) | Nhóm phần cứng xác nhận trước khi nối GPIO12 |

## 4. Chân nhạy cảm và tương tác (chi tiết trong RISK_REGISTER.md)

| GPIO | Vai trò dự án | Chức năng khác trên board | Lưu ý |
|---|---|---|---|
| 0 | Camera XCLK | Strapping (BOOT) | LOW lúc reset = chế độ nạp |
| 2 | SD D0 | Strapping | Phải LOW/floating khi vào chế độ nạp |
| 12 | Còi | **Strapping MTDI** (điện áp flash); SD D2 ở 4-bit | HIGH lúc reset có thể làm board không khởi động (R-01) |
| 13 | MC-38 | SD D3 ở 4-bit (nối vật lý tới khe SD) | Cửa đóng kéo GPIO13 xuống GND; có thể ảnh hưởng init SD 1-bit (R-03) |
| 14 / 15 | SD CLK / CMD | GPIO15 strapping (log boot) | — |
| 4 | — | LED flash, SD D1 ở 4-bit | — |
