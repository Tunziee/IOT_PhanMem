# SnapDoor IoT — Firmware ESP32-CAM

Hệ thống tự động chụp ảnh giám sát cửa và cảnh báo an ninh: cảm biến từ MC-38 → ESP32-CAM (OV2640) chụp ảnh, điều khiển còi → lưu Firebase (chính) → Supabase (dự phòng) → microSD (ngoại tuyến).

> **Trạng thái: PRE-00 (chuẩn bị môi trường).** Chỉ có chương trình tối thiểu kiểm tra build. Chưa có module nghiệp vụ, chưa nạp board, chưa kết nối Cloud. Xem `docs/IMPLEMENTATION_STATUS.md` và `docs/reports/PREPARATION_REPORT.md`.

## Công nghệ
| Mục | Giá trị |
|---|---|
| IDE / Build | Visual Studio Code + PlatformIO |
| Board | AI Thinker ESP32-CAM (`esp32cam`), 4 MB flash, PSRAM |
| Framework | Arduino (Arduino-ESP32 2.0.17, platform `espressif32 @ 7.1.3`) |
| Thư viện | ArduinoJson 7.4.3; esp_camera, SD_MMC, WiFiClientSecure, HTTPClient, Preferences, FreeRTOS (có sẵn trong framework) |
| Giao tiếp | HTTPS REST, Wi-Fi 2.4 GHz, NTP |

## Cấu trúc
```
include/   config.h (tham số PROVISIONAL), models.h (khung kiểu), secrets.example.h
src/       main.cpp + hardware/ network/ cloud/ storage/ services/ (chưa triển khai)
test/      kiểm thử (chưa có)
scripts/   extract_reference.py — trích tài liệu gốc → text + TEST_CASES.md
docs/      reference/ (bản sao tài liệu gốc), requirements/, testing/, reports/, các file đặc tả
artifacts/ firmware/, build_logs/, test_logs/
```

## Build và test
`pio` đã nằm trong PATH user (mở terminal mới sau khi cài). Kiểm thử native cần GCC host (WinLibs GCC 16.2.0, đã cài).
```powershell
pio run -e esp32cam
```
```powershell
pio test -e native
```
Hoặc nút Build (✓) trên thanh PlatformIO trong VS Code. Nếu `pio` chưa nhận: dùng `& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"`.

## Secrets
```powershell
Copy-Item include\secrets.example.h include\secrets.h
```
Điền giá trị thật vào `include/secrets.h` (đã nằm trong `.gitignore`). Không commit, không in ra Serial. Không bao giờ đặt service account / service_role / FCM admin key vào firmware.

## Nạp và Serial Monitor (chưa thực hiện ở PRE-00)
Chỉ nạp khi đã xác nhận cổng COM, board và đấu nối an toàn (GPIO12 strapping — xem `docs/RISK_REGISTER.md`).
```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" device list
```
```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e esp32cam -t upload
```
```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" device monitor -b 115200
```
Không thấy COM: kiểm tra driver USB-UART (CH340/CP210x), cáp Micro-USB có truyền dữ liệu, đế ESP32-CAM-MB. Upload lỗi: đóng Serial Monitor, kiểm tra GPIO0/BOOT và reset theo đế nạp.

## Tài liệu
- Yêu cầu: `docs/requirements/REQUIREMENTS.md`, mâu thuẫn nguồn: `docs/requirements/SOURCE_CONFLICTS.md`
- Test case: `docs/testing/TEST_CASES.md`; truy xuất: `docs/REQUIREMENTS_TRACEABILITY.md`
- `docs/PINOUT.md`, `docs/API_CONTRACT.md`, `docs/DECISIONS.md`, `docs/RISK_REGISTER.md`, `docs/IMPLEMENTATION_STATUS.md`
