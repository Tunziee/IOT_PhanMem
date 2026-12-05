# HARDWARE VERIFICATION CHECKLIST — SnapDoor IoT

Trạng thái: **chưa thực hiện mục nào** (chưa có board, chưa có cổng COM). Checklist do nhóm phần cứng thực hiện, nhóm phần mềm hỗ trợ đọc log. Mỗi mục ghi kết quả + bằng chứng (ảnh đồng hồ đo, log Serial, ảnh mạch) vào `docs/testing/TEST_RESULTS_<ngày>.md`.

## Quy tắc an toàn (bắt buộc)
- **Không** thay đổi GPIO hay sơ đồ đấu nối; nếu thấy cần đổi → báo nhóm, ghi `docs/RISK_REGISTER.md`.
- **Không** ghi eFuse (kể cả eFuse cố định điện áp flash cho GPIO12 — thao tác **không đảo ngược**).
- **Không** vô hiệu hóa Brownout Detector hay Watchdog.
- **Không** đưa 5V vào bất kỳ GPIO nào hoặc vào chân 3.3V; đo điện áp chân I/O của module còi trước khi nối GPIO12.
- Không thay đổi mạch nguồn/UPS. Tháo/lắp thẻ SD, camera chỉ khi **tắt nguồn**.
- Dừng ngay nếu linh kiện nóng bất thường, có mùi khét hoặc sụt áp.
- Không giả lập tín hiệu mất điện nếu phần cứng không cung cấp; không công bố thời lượng pin khi chưa đo.

## Thứ tự đề xuất
HW-13 → HW-10 → HW-04 → HW-03 → HW-01/HW-02 → HW-05/HW-06 → HW-07 → HW-14 → HW-09 → HW-08 → HW-11 → HW-12

| ID | Hạng mục | Cách kiểm tra | Tiêu chí ghi nhận | Rủi ro | TC liên quan | Trạng thái |
|---|---|---|---|---|---|---|
| HW-13 | Nạp firmware, COM, driver | Cắm đế ESP32-CAM-MB; `pio device list`; sau khi được phép, nạp `esp32cam_hw_test` theo `docs/handover/HARDWARE_FLASHING_GUIDE.md`; mở Serial 115200 | Thấy COM; upload OK; log `SnapDoor P02: ...` và `DIAG_PROFILE_READY`; không reset liên tục. Đây là chuỗi dự kiến theo source, chưa có log board thật. | R-11, R-12 | TC_ENV_001 | NOT RUN |
| HW-10 | PSRAM | Firmware test in `psramFound()`, `ESP.getPsramSize()`, heap | Có PSRAM và dung lượng ghi lại | R-09 | TC_CAM_001/003 | NOT RUN |
| HW-04 | Mức logic MC-38 (GPIO13, INPUT_PULLUP) | Chương trình docx mục 7.1; đo GPIO13 bằng đồng hồ ở cửa đóng/mở | Ghi mức thực tế (giả định: đóng LOW, mở HIGH); cập nhật `DOOR_LEVEL_VERIFIED` sau khi đo | — | TC_SEN_001 | NOT RUN |
| HW-03 | Driver còi tương thích 3,3V | Đọc datasheet/module; đo chân I/O module khi **chưa nối** GPIO; xác nhận có transistor/driver | I/O không đưa điện áp > 3,3V vào GPIO; còi kêu khi kích 3,3V | R-05, R-06 | TC_ALM_001 | NOT RUN |
| HW-01 | **GPIO12 khi khởi động** | Nối module còi; đo mức GPIO12 ngay lúc reset (trước khi firmware chạy); khởi động 10 lần | Board khởi động 10/10; mức GPIO12 lúc reset = LOW hoặc floating-low. Nếu HIGH → **dừng**, báo nhóm (không ghi eFuse) | R-01 | TC_ALM_006, TC_ENV_001 | NOT RUN |
| HW-02 | Còi hú khi boot / active level | Quan sát 5 lần khởi động; xác định còi kêu ở mức HIGH hay LOW | Không hú lúc boot; ghi active level; cập nhật `BUZZER_LEVEL_VERIFIED` | R-02 | TC_ALM_006 | NOT RUN |
| HW-05 | **SD 1-bit khi cửa ĐÓNG** (GPIO13 bị kéo xuống GND) | Theo sơ đồ chuẩn AI-Thinker, GPIO13 nối khe SD (DAT3) — **xác minh trên board thật** (đo thông mạch GPIO13 ↔ chân DAT3/CD của khe). Cửa đóng → khởi động → `SD_MMC.begin("/sdcard", true)` × 10 | Ghi số lần mount OK/10; đọc/ghi file thử | R-03 | TC_SD_001, TC_SEN_001 | NOT RUN |
| HW-06 | **SD 1-bit khi cửa MỞ** | Như HW-05 nhưng cửa mở; thêm: mở/đóng cửa trong lúc ghi file | Ghi số lần OK/10; không lỗi ghi khi đổi trạng thái cửa | R-03 | TC_SD_001 | NOT RUN |
| HW-07 | Camera + SD + MC-38 + còi đồng thời | Chụp JPEG, lưu SD, đọc cửa, bật còi ngắn (khi HW-01/02/03 đạt) | Không xung đột GPIO; ảnh mở được; còi điều khiển đúng | R-03, R-04 | TC_SD_001, TC_CAM_001 | NOT RUN |
| HW-14 | Thẻ microSD | Thẻ 8–16 GB, FAT32; thử thẻ đầy/không có thẻ (tắt nguồn khi tháo) | Ghi loại thẻ, định dạng, kết quả mount | R-10 | TC_SD_002/003 | NOT RUN |
| HW-09 | Nguồn / brownout | Đo 5V tại chân ESP32 khi Wi-Fi phát + chụp; quan sát log reset reason | Không brownout reset; ghi điện áp thấp nhất | R-07, R-08 | TC_PWR_001, TC_PERF_001 | NOT RUN |
| HW-08 | Đi dây nguồn còi | Đối chiếu Pics/3.jpg (5V từ UPS) với Pics/1.jpg | Ghi đi dây thực tế; GND chung | R-16 | TC_ALM_001 | NOT RUN |
| HW-11 | UPS: tín hiệu báo nguồn; ngắt adapter | Kiểm tra module UPS có chân báo nguồn không. Ngắt adapter **chỉ khi** nhóm HW xác nhận an toàn | Có/không có tín hiệu (không giả lập). Thiết bị tiếp tục chạy hay reset; thời gian duy trì đo thật | R-14, R-15 | TC_PWR_001 | NOT RUN |
| HW-12 | Router mất điện cùng thiết bị | Tắt router trong khi thiết bị chạy UPS | Thiết bị chuyển offline, lưu SD (khi firmware có chức năng) | R-13 | TC_NET_003, TC_PWR_001 | NOT RUN |

## Thông tin cần nhóm phần cứng trả lời
1. Model chính xác module còi 3 chân; active level; có transistor/driver không.
2. Module UPS có chân báo trạng thái nguồn không (model).
3. Board ESP32-CAM có PSRAM không (ghi trên chip/nhãn).
4. Kết quả HW-01, HW-05, HW-06 trước khi nhóm phần mềm hoàn thiện module Buzzer và SDStorage.
