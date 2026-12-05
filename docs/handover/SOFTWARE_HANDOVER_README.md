# SnapDoor IoT — bắt đầu bàn giao phần mềm

Mở **thư mục chứa `platformio.ini`** bằng VS Code. Firmware cho AI-Thinker ESP32-CAM, Arduino/PlatformIO; mã tại `src/`, cấu hình phát triển tại `include/config.h`. Đường dẫn trên máy người nhận có thể khác; mọi lệnh dưới đây chạy từ thư mục dự án. `AGENTS.md` ghi workspace hiện tại; đường D: trong báo cáo PRE là lịch sử.

## Ai làm gì

| Nhóm | Việc tiếp nhận |
|---|---|
| Phần mềm | Bàn giao source, build, Native/Mock và hồ sơ defect/giới hạn; hỗ trợ đọc log và sửa lỗi sau khi có bằng chứng. |
| Phần cứng | Xác minh nguồn/GPIO/camera/SD/UPS, nạp profile chẩn đoán, chạy checklist HW; không tự sửa pinout. |
| Cloud & App | Cung cấp hai ingress staging, CA/token/device ID/schema, backend Firebase/Supabase/FCM và App DoorGuard; chốt contract rồi tích hợp. |
| Liên nhóm | Thực hiện 49 TC nghiệm thu trên môi trường phù hợp; ghi kết quả và bằng chứng riêng. |

## Bắt đầu trong 10 phút

1. Đọc [BUILD_AND_TEST_GUIDE.md](BUILD_AND_TEST_GUIDE.md), cài VS Code + PlatformIO + Python; WinLibs cần cho Native.
2. Chạy `pio run -e esp32cam` và `pio run -e esp32cam_hw_test`. Hai lệnh chỉ build, không nạp.
3. Nhóm phần cứng đọc [HARDWARE_FLASHING_GUIDE.md](HARDWARE_FLASHING_GUIDE.md) và [HARDWARE_TEST_GUIDE.md](HARDWARE_TEST_GUIDE.md) trước khi nối/nạp. Profile `esp32cam_hw_test` có lệnh `DIAG` độc lập Cloud; không tự chụp ảnh.
4. Wi-Fi chỉ cấu hình trong `include/secrets.h` cục bộ theo [WIFI_CONFIGURATION_GUIDE.md](WIFI_CONFIGURATION_GUIDE.md). Không gửi/commit secret.
5. Nhóm Cloud & App dùng [CLOUD_APP_INTEGRATION_GUIDE.md](CLOUD_APP_INTEGRATION_GUIDE.md) và `../CLOUD_INTEGRATION_REQUEST.md`; contract hiện **DRAFT**. Điền `secrets.h` chưa tự bật Cloud.
6. Xem [KNOWN_LIMITATIONS_AND_DECISIONS.md](KNOWN_LIMITATIONS_AND_DECISIONS.md), [HANDOVER_CHECKLIST.md](HANDOVER_CHECKLIST.md) và [RELEASE_MANIFEST.md](RELEASE_MANIFEST.md) trước khi đóng gói.

Firmware production hiện fail closed khi chưa Cloud provisioning; GPIO12 vẫn khóa (`BUZZER_LEVEL_VERIFIED=false`). 49 TC gốc còn NOT RUN. Hai product defect P09 RESOLVED ở mức BUILD/NATIVE/MOCK, QC-DOC-01 vẫn OPEN một phần vì `CLAUDE.md` chưa sửa. Mẫu `Bug_Report(5).xlsx` thiếu; hồ sơ Markdown ở `../testing/qc/final/`.
