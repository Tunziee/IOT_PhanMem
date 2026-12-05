# SnapDoor IoT — Firmware ESP32-CAM

Hệ thống tự động chụp ảnh giám sát cửa và cảnh báo an ninh: cảm biến từ MC-38 → ESP32-CAM (OV2640) chụp ảnh, điều khiển còi → lưu Firebase (chính) → Supabase (dự phòng) → microSD (ngoại tuyến).

> **Trạng thái Prompt 13:** source và tài liệu bàn giao tại [`docs/handover/SOFTWARE_HANDOVER_README.md`](docs/handover/SOFTWARE_HANDOVER_README.md). Hai defect P09 đã RESOLVED ở mức BUILD/NATIVE/MOCK; QC-DOC-01 còn OPEN một phần. Build/Native/Mock không chứng minh board, Cloud hoặc App thật. GPIO12 vẫn khóa; chưa có Cloud provisioning production; 49 TC nghiệm thu NOT RUN. Xem `docs/IMPLEMENTATION_STATUS.md` và báo cáo Prompt 13.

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
include/   config.h (tham số PROVISIONAL), models.h, secrets.example.h
src/       main.cpp + hardware/ network/ cloud/ storage/ services/ (đã triển khai mã)
test/      test_native_*/ — kiểm thử logic thuần trên máy tính
scripts/   extract_reference.py, gen_traceability.py, gen_prompt09_evidence.py, compat_probe/
tools/     mock_cloud/ và *_integration/ — Mock localhost, không phải Cloud thật
docs/      reference/ (bản sao tài liệu gốc), requirements/, testing/, reports/, các file đặc tả
artifacts/ firmware/, build_logs/, test_logs/
```

## Build và test
`pio` có thể nằm trong PATH user; nếu terminal cũ chưa nhận, dùng `& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"`. Kiểm thử native cần WinLibs POSIX UCRT GCC 16.2.0 và thư mục `mingw64\bin` của đúng bộ đó trong PATH **chỉ cho phiên Terminal** (D-010); không chép DLL vào dự án.
```powershell
pio run -e esp32cam
pio run -e esp32cam_hw_test
```
```powershell
pio test -e native
pio test -e native -f test_native_sync
pio test -e native -f test_native_remote_control
```
```powershell
python -I -m unittest discover -s tools/mock_cloud/tests -v
python -I tools/cloud_adapter_integration/test_adapter_mock.py
python -I tools/sync_integration/test_sync_mock.py
python -I tools/remote_control_integration/test_remote_mock.py
python -I scripts/gen_traceability.py
python -I scripts/gen_prompt09_evidence.py
```
Hoặc nút Build (✓) trên thanh PlatformIO trong VS Code. Nếu `pio` chưa nhận: dùng `& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"`.

## Secrets
```powershell
Copy-Item include\secrets.example.h include\secrets.h
```
File được `.gitignore` chặn. Firmware hiện chỉ đọc `SECRET_WIFI_SSID` và `SECRET_WIFI_PASSWORD`; các macro Cloud trong mẫu **chưa nối vào production**. `configureCloud()` chưa có caller vì thiếu host/CA/token/Cloud device ID và API đã duyệt. Không coi việc điền file mẫu là provisioning Cloud. Không commit, không in secret ra Serial, không đặt service account / service_role / FCM admin key vào firmware.

## Điều kiện nạp và Serial Monitor (chưa thực hiện)
Chỉ nạp khi nhóm phần cứng đã xác nhận cổng COM, nguồn, camera/PSRAM/SD, GPIO12 strapping/active level và GPIO13 với SD D3 (xem `docs/PINOUT.md`, `docs/HARDWARE_VERIFICATION_CHECKLIST.md`). Build profile chẩn đoán không tự nạp board; GPIO12 vẫn khóa khi `BUZZER_LEVEL_VERIFIED=false`.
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

Cloud-first còn cửa sổ mất dữ liệu trước Cloud ACK hoặc `.ready` trên SD; ACK marker chỉ được kiểm thử với fake filesystem. Ledger command 16 slot không tự evict. O-007/D-018/D-019 và quyền Cloud/App vẫn cần nhóm chốt; không kết luận firmware production ready từ build/Native/Mock.

## Tài liệu
- Yêu cầu: `docs/requirements/REQUIREMENTS.md`, mâu thuẫn nguồn: `docs/requirements/SOURCE_CONFLICTS.md`
- Test case: `docs/testing/TEST_CASES.md`; truy xuất: `docs/REQUIREMENTS_TRACEABILITY.md`
- `docs/PINOUT.md`, `docs/API_CONTRACT.md`, `docs/DECISIONS.md`, `docs/RISK_REGISTER.md`, `docs/IMPLEMENTATION_STATUS.md`
- `docs/HARDWARE_VERIFICATION_CHECKLIST.md`, `docs/CLOUD_INTEGRATION_REQUEST.md`, `docs/requirements/SCOPE_PENDING_APPROVAL.md`
- `docs/architecture/ARCHITECTURE.md`, `docs/testing/TRACEABILITY_APPENDICES.md`, `docs/testing/PROMPT09_49_TC_EVIDENCE.md`, `docs/testing/PROMPT09_HW_E2E_CHECKLIST.md`, `docs/reports/PROMPT11_BUG_FIX_REPORT.md`
