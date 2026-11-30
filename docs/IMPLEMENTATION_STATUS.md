# IMPLEMENTATION STATUS — SnapDoor IoT

Cập nhật: 2026-12-01 | Mốc hiện tại: **PRE-00 (chuẩn bị môi trường) — dừng chờ người dùng kiểm tra trước Master Prompt 00.**

Nhãn: READY / BUILD_VERIFIED / MOCK/NATIVE PASS / HW/SERVICE PASS / FAIL / BLOCKED / NOT CHECKED / NOT RUN / NOT STARTED.

## 1. Mốc

| Mốc | Nội dung | Trạng thái | Bằng chứng |
|---|---|---|---|
| PRE-00 | Môi trường, workspace, tài liệu, khung dự án, build tối thiểu | Hoàn tất phần không cần thiết bị; nạp board BLOCKED (chưa có COM) | `docs/reports/PREPARATION_REPORT.md` |
| 00 | Master prompt — audit, kế hoạch | NOT STARTED | — |
| 01 | Khởi tạo project, đặc tả triển khai | NOT STARTED (một phần khung đã có từ PRE-00) | — |
| 02 | MC-38, FSM, Buzzer, ConfigManager | NOT STARTED | — |
| 03 | Camera, microSD | NOT STARTED | — |
| 04 | EventManager, đa nhiệm | NOT STARTED | — |
| 05 | Wi-Fi, NTP, HTTPS | NOT STARTED | — |
| 06 | Firebase/Supabase adapter, API | NOT STARTED | — |
| 07 | Failover, Pending, phục hồi | NOT STARTED | — |
| 08 | Arm/Disarm, lệnh test, heartbeat | NOT STARTED | — |
| 09 | Kiểm thử toàn hệ thống | NOT STARTED | — |
| 10 | Audit độc lập, bàn giao | NOT STARTED | — |

## 2. Module

| Module | Trạng thái |
|---|---|
| main.cpp | Chương trình tối thiểu kiểm tra build (không phải firmware nghiệp vụ) — BUILD_VERIFIED |
| config.h / models.h / secrets.example.h | Khung; chưa module nào dùng; compile qua probe — BUILD_VERIFIED (chỉ biên dịch) |
| DoorSensor, Camera, Buzzer, WiFiManager, FirebaseService, SupabaseService, SDStorage, EventManager, SyncManager, ConfigManager | NOT STARTED |

## 3. Build

| Lần | Lệnh | Kết quả | Log |
|---|---|---|---|
| 1 | `pio run -e esp32cam` (chưa cố định version) | SUCCESS, exit 0; RAM 6.6% (21536 B), Flash 8.9% (279133 B) | `artifacts/build_logs/build_01_unpinned.log` |
| 2 | `pio run -e esp32cam` (đã cố định version) | SUCCESS, exit 0; số liệu như lần 1 | `artifacts/build_logs/build_02_pinned.log` |
| probe | `pio run -d scripts/compat_probe` — biên dịch + link thư viện (không phải firmware) | SUCCESS, exit 0; Flash 23.3% | `artifacts/build_logs/compat_probe.log` |
| 3 | `pio run -e esp32cam` (hồi quy sau khi thêm `[env:native]`) | SUCCESS, exit 0; Flash 8.9% | `artifacts/build_logs/build_03_with_native_env.log` |
| test | `pio test -e native` (sanity toolchain host, không phải TC nghiệp vụ) | 2/2 PASSED, exit 0 | `artifacts/test_logs/native_sanity.log` |
| 4 | `pio run -e esp32cam` (sau khi thêm `test_ignore`) | SUCCESS, exit 0; Flash 8.9% | `artifacts/build_logs/build_04_test_ignore.log` |

`firmware.bin` (bản tối thiểu): `.pio/build/esp32cam/firmware.bin`, 279504 B, SHA256 `32D87EBD…B519D`. **Chưa nạp lên board.**

## 4. Test case
49/49 = NOT RUN (chưa có module nghiệp vụ, chưa có board/Cloud). Xem `docs/REQUIREMENTS_TRACEABILITY.md`.

## 5. Blocker
- Không phát hiện cổng COM / board ESP32-CAM → không thể nạp, chạy Serial (TC_ENV_001 phần nạp = BLOCKED).
- Chưa có endpoint, token, Root CA của Cloud → test Cloud thật BLOCKED.
- Thiếu ảnh phân công nhiệm vụ nhóm (tài liệu đầu vào #8).
