# Prompt 13 — Software Handover Preparation

Ngày 05/12/2026 (Asia/Saigon). Workspace hiện tại `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`. **Gate Prompt 13:** bộ chuẩn bị bàn giao phần mềm hoàn tất ở mức máy tính/tài liệu; production release **NOT READY**, chưa sang Prompt 14.

## 1. Phạm vi thực hiện

Rà soát source, config PlatformIO, đặc tả/QC; bổ sung Hardware Test Profile độc lập Cloud, script và chín hướng dẫn cho nhóm SW/HW/Cloud & App. Không upload board, không chụp/phát còi thật, không dùng Cloud thật, không phát triển backend/App, không commit/push, không sửa Word/PPTX/Excel gốc hoặc `CLAUDE.md`.

## 2. Phiên bản mã nguồn

Git HEAD khi bắt đầu: `c2e9b35300b376ad5626a937629b3b3bab9bc353` cộng working tree đã có nhiều thay đổi chưa commit từ các mốc trước. Không reset/clean. `artifacts/handover/prompt13/before.csv` chụp SHA-256 của 90 file gồm source/test/config, `CLAUDE.md` và Excel gốc trước sửa; `after.csv` có 108 file, `change_manifest.csv` có 25 file mới/khác trong phạm vi snapshot (7 source/config thực sự đổi). `git diff --check` exit 0. Đường D: trong hồ sơ cũ là lịch sử, D-015 xác nhận workspace C: hiện tại; người nhận mở thư mục chứa `platformio.ini`.

## 3. Danh sách file thay đổi

Source/profile: `include/config.h`, `platformio.ini`, `src/main.cpp`, `src/services/EventRuntime.{h,cpp}`, `src/storage/SDStorage.{h,cpp}`. Script mới: `scripts/handover/run_checks.ps1`, `verify_profile_isolation.py`, `make_manifest.py`. Tài liệu mới: chín file `docs/handover/` và báo cáo này. Tài liệu cập nhật trong Prompt 13: `README.md`, `docs/DECISIONS.md`, `docs/IMPLEMENTATION_STATUS.md`, `docs/HARDWARE_VERIFICATION_CHECKLIST.md`, `docs/testing/qc/QC_DEFECT_LIST.md`. `docs/REQUIREMENTS_TRACEABILITY.md` được generator chạy lại; đối chiếu hash trong manifest. Không chỉnh Developer Test hay old QC verifier.

## 4. Khả năng build trên máy khác

`platformio.ini` khai báo board `esp32cam`, Arduino/espressif32 7.1.3, ArduinoJson 7.4.3, native 1.2.1; profile `esp32cam_hw_test` kế thừa board. Không có `include/secrets.h`; file mẫu tồn tại và Git ignore đúng. Script tự tìm `pio` trên PATH hoặc `%USERPROFILE%\.platformio\penv\Scripts\pio.exe`, dùng GCC PATH hoặc `SNAPDOOR_WINLIBS_BIN`. Không có đường dẫn `C:\Users\tayb1` hardcode trong source/script build. Hướng dẫn cài VS Code/PlatformIO/Python/WinLibs và lệnh ở `docs/handover/BUILD_AND_TEST_GUIDE.md`. **Chưa chạy trên máy Windows thứ hai**, nên khả năng portable mới được rà soát đường dẫn và chạy tại máy hiện tại; máy mới phải tải toolchain/dependency.

## 5. Hardware Test Profile

Trước Prompt 13, profile chỉ có đếm ngắt và JSON config test; chưa tự kiểm camera/SD. Nay Serial `DIAG HELP`, `STATUS`, `SD`, `CAMERA`, `CAM_SD`, `BUZZER_TIMER`, `BUZZER`. `DIAG STATUS` đọc reset reason, GPIO13/FSM/ISR, free heap/PSRAM/stack/queue, Wi-Fi IP/NTP và các khóa. SD probe và camera+JPEG test chỉ trong capture worker, vùng `/snapdoor_test`, không ghi `/pending` và không overwrite file cũ. Không chụp tự động khi boot. Profile chỉ build khi chọn env riêng. Binary production không chứa marker DIAG (kiểm tra `profile_isolation.log`).

## 6. Các chức năng kiểm tra độc lập

Boot/reset; MC-38 raw/debounce; BuzzerTimer không chạm GPIO12; camera begin/capture/end; PSRAM/heap/stack; SD_MMC 1-bit ghi/đọc so byte; camera+SD; Wi-Fi/IP/reconnect; NTP; UPS do nhóm HW thao tác có giám sát. `DIAG BUZZER` hiện trả `allowed=0` vì verified=false. Các lệnh và mã lỗi trong `docs/handover/HARDWARE_TEST_GUIDE.md`; build chỉ xác nhận mã được biên dịch, **chưa có kết quả linh kiện thật**.

## 7. Hướng dẫn nạp firmware

`docs/handover/HARDWARE_FLASHING_GUIDE.md`: VS Code/PlatformIO, nguồn/UART 3,3V, COM, GPIO0/boot theo đế, `pio run -e esp32cam_hw_test -t upload`, Serial 115200 và xử lý lỗi. Chỉ hướng dẫn; Prompt 13 không upload.

## 8. Hướng dẫn kiểm thử phần cứng

`docs/handover/HARDWARE_TEST_GUIDE.md` có 10 bài, mỗi bài đủ mục tiêu, điều kiện, thao tác/lệnh, log dự kiến từ source, đánh giá, lỗi, minh chứng, TC liên quan. Bảng HW-13 trong `docs/HARDWARE_VERIFICATION_CHECKLIST.md` đã đồng bộ boot log thực sự của source thay chuỗi PRE-00 cũ. Toàn bộ HW TC vẫn NOT RUN.

## 9. Hướng dẫn Wi-Fi

`docs/handover/WIFI_CONFIGURATION_GUIDE.md`: sao chép mẫu thành `include/secrets.h` cục bộ, nhập AP 2,4 GHz, build lại, xem pha Wi-Fi/IP/NTP, thử reconnect; không in/commit credentials. Không có secret thật tại workspace lúc rà soát.

## 10. Khả năng cấu hình Cloud

`CloudEndpoint`, Firebase/Supabase adapters, SyncManager và RemoteControlClient đã có mã với API DRAFT. Cần hai ingress HTTPS độc lập, CA PEM, token ít quyền, device ID/schema và identity migration. `secrets.example.h` có placeholder nhưng điền macro Cloud **không** tự provision. Local ID từ MAC chỉ cho NVS/event ID tạm, chưa được Cloud duyệt. Thiếu bất kỳ điều kiện nào thì giữ fail closed, không gọi Cloud/không tạo fake ACK.

## 11. Trạng thái `configureCloud()`

`NetworkRuntime::configureCloud()` có sẵn, **không có caller production**. `CloudEndpoint` giữ `const char*`, nên caller tương lai phải sở hữu host/token/CA/device ID đủ vòng đời và chốt cách khớp `ConfigManager`/event prefix trước khi bật. Chưa viết caller vì contract và Cloud ID chưa được duyệt; không tuyên bố đã tích hợp Cloud.

## 12. Tài liệu dành cho Cloud & App

`docs/handover/CLOUD_APP_INTEGRATION_GUIDE.md` nêu luồng Firebase→Supabase→SD, sáu endpoint DRAFT, image/metadata ACK, partial commit, idempotency/cross-cloud dedup, desired/applied config, TEST_BUZZER/TEST_CAPTURE/deadline/ACK, heartbeat/Online, FCM và private image access. Dẫn đủ 28 mục chờ trả lời trong `docs/CLOUD_INTEGRATION_REQUEST.md`.

## 13. Trạng thái QC-DOC-01

**OPEN một phần.** Đã retest tài liệu: D-001 ở `docs/DECISIONS.md` nay là đường D: lịch sử, bị D-015 thay thế; `AGENTS.md` xác nhận C:. `CLAUDE.md:10` còn D: và được giữ nguyên theo AGENTS. Không sửa báo cáo PRE có đường D: đúng thời điểm. QC cần retest khi người có quyền cập nhật `CLAUDE.md`.

## 14. Trạng thái Bug Report Excel

`Bug_Report(5).xlsx` vẫn **TEMPLATE MISSING**, không tạo workbook tự chế. Hồ sơ Markdown Prompt 12.1 tại `docs/testing/qc/final/` và `docs/reports/PROMPT12_1_BUG_REPORT.md` giữ nguyên. P09-DEF-01/P09-DEF-02 vẫn RESOLVED mức BUILD/NATIVE/MOCK, chưa tự CLOSED.

## 15. Kết quả Build

| Env | Exit | RAM tĩnh | Flash | firmware.bin | Bằng chứng |
|---|---:|---:|---:|---:|---|
| `esp32cam` | 0 | 54.888 B | 1.133.577 B | 1.140.160 B | `artifacts/handover/prompt13/build_esp32cam.log` |
| `esp32cam_hw_test` | 0 | 55.168 B | 1.137.293 B | 1.143.872 B | `artifacts/handover/prompt13/build_hw_test.log` |

Build không upload, không đo heap/PSRAM/stack runtime.

## 16. Native Test

`pio test -e native`: **122/122**, exit 0; `artifacts/handover/prompt13/native_all.log`. Đây là logic host, không kiểm driver Arduino của DIAG mới. Kiểm tra binary profile riêng: `python -I scripts/handover/verify_profile_isolation.py` PASS, log `profile_isolation.log`.

## 17. Mock Integration

Mock Server 27/27; Cloud Adapter 10/10; SyncManager 8/8; Remote Control 9/9, tất cả exit 0. Log tương ứng `mock_server.log`, `cloud_adapter.log`, `sync_integration.log`, `remote_integration.log`. Tổng Native + Mock/Integration = 176/176, chỉ localhost/mock.

## 18. QC Regression

QC harness độc lập compile exit 0, chạy **19/19** exit 0; `qc_compile.log` và `qc_faults.log`. Tổng các bộ = **195/195** ở phạm vi host. `gen_traceability.py` exit 0. Verifier cũ Prompt 12.1 **exit 1** tại assertion hash 7 file P13: `include/config.h`, `platformio.ini`, `src/main.cpp`, `EventRuntime.{h,cpp}`, `SDStorage.{h,cpp}`. Giữ nguyên verifier/assertion; log `handover_verify_old_snapshot.log`, manifest mới ghi hash trước/sau. FAIL snapshot lịch sử không phải 195 test product thất bại. Thay đổi DIAG mới chưa được QC độc lập trên board.

## 19. Thay đổi tài nguyên firmware

Production không đổi baseline P12: RAM 54.888, Flash 1.133.577, bin 1.140.160 B. HW profile so với P12 (55.152 RAM / 1.133.997 Flash / 1.140.576 bin) tăng **16 B RAM, 3.296 B Flash, 3.296 B bin**. Số liệu là kết quả linker/build, chưa phản ánh tài nguyên lúc chụp/SD/Wi-Fi.

## 20. Rủi ro và giới hạn

Xem `docs/handover/KNOWN_LIMITATIONS_AND_DECISIONS.md`: ledger/quarantine 16 slot, Pending retention/`.blocked`, cloud-first mất điện, duplicate hai Cloud, DNS/TLS blocking, queue/heartbeat, raw pointer, GPIO12/13/SD/camera/PSRAM/UPS, Cloud identity, DISARMED capture và Remote Capture in-flight. Không gán defect mới khi chưa có bằng chứng. `BUZZER_LEVEL_VERIFIED=false`, không `setInsecure()`, Durable Outbox tắt.

## 21. Danh sách tài liệu bàn giao

`docs/handover/`: `SOFTWARE_HANDOVER_README.md`, `BUILD_AND_TEST_GUIDE.md`, `HARDWARE_FLASHING_GUIDE.md`, `HARDWARE_TEST_GUIDE.md`, `WIFI_CONFIGURATION_GUIDE.md`, `CLOUD_APP_INTEGRATION_GUIDE.md`, `KNOWN_LIMITATIONS_AND_DECISIONS.md`, `HANDOVER_CHECKLIST.md`, `RELEASE_MANIFEST.md`. Manifest liệt kê file dự kiến cho Prompt 14; chưa tạo gói release.

## 22. Trạng thái 49 Test Case

Excel gốc giữ nguyên SHA-256 `8C41E154B902788993CE3ADA8045F5BA2B8DCCCDF310E0A682C99691EEF21B96`, **49/49 NOT RUN**. Native/Mock/QC harness là bằng chứng thành phần mức BUILD/NATIVE/MOCK, không chuyển trạng thái TC HW/CLOUD/APP. `CLAUDE.md` giữ SHA-256 `5F3C47D84D8ACE210D72E993EA150BDCC155B948158E2D2B8BA64BF68B184D64`.

## 23. Điều kiện chuyển sang Prompt 14

Người dùng xem gate Prompt 13; nhóm HW chạy và ghi minh chứng board/nguồn/GPIO/camera/SD/UPS/Wi-Fi/NTP; nhóm Cloud/App trả lời 28 mục, chốt identity/contract/ACK/ACL/FCM; QC xử lý QC-DOC-01 và mẫu Excel khi có; SW tích hợp caller production và hồi quy khi đã được duyệt. Chưa tự chuyển mốc, chưa đóng gói hay phát hành firmware production.
