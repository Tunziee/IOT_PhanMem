# Prompt 15.2 — Live Camera Firmware Implementation

Ngày 05/12/2026, workspace `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`. **Gate Prompt 15.2: PARTIAL / Live production DISABLED.** Pure logic và camera arbitration đã triển khai; HTTPS MJPEG trên thiết bị chưa triển khai, chưa có bằng chứng HW/Cloud/App. Không chuyển Prompt 15.3, không đóng gói V1.1.

## 1. Bảo toàn V1.0 và prechange snapshot

- Trước sửa, lưu `artifacts/live_camera/prompt15_2/prechange/`: Git porcelain/status, tracked binary diff, SHA-256 manifest cho source/test/docs liên quan và hash ZIP. Năm file code/config sắp thay đổi được đối chiếu **MATCH** với bản gốc trong gói V1.0 và sao lưu vào `prechange/originals/`. Working tree chưa commit không reset/clean/commit/push.
- ZIP `release/SnapDoor_IoT_Firmware_Handover.zip` giữ SHA-256 `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06` trước/sau. Verifier V1.0: manifest 576 file, source 372 file, workbook 195 test/49 TC NOT RUN, profile/secret/evidence và ZIP CRC 578 thành viên đều PASS (`artifacts/live_camera/prompt15_2/v1_release_integrity.log`). Không ghi vào ZIP/thư mục bàn giao, workbook hay 49 TC gốc.

## 2. Technical feasibility và phương án streaming

Proof cách ly tại `work/prompt15_2/feasibility/` trên `platformio/espressif32 @ 7.1.3`, framework Arduino-ESP32 2.0.17 (package 4.20017.260907). Lệnh `& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -d work/prompt15_2/feasibility -e esp32cam` **compile/link PASS**; log `artifacts/live_camera/prompt15_2/feasibility_build_final.log`.

Proof gọi API `httpd_ssl_start/stop`, hai HTTPS listener với port và control port khác nhau, handler status/stream tách HTTPD execution context, max socket và send/recv wait timeout, `heap_caps_malloc(MALLOC_CAP_SPIRAM)`, mbedTLS P-256 và chính `StreamAuth` ESP adapter. Header SDK không có async HTTP request API cần thiết; chọn hướng **hai listener** ở mức thiết kế/proof. Không có cert/key thật trong proof; nhánh gọi server không chạy trên máy/board. Compile/link **không chứng minh** TLS handshake, Stop/Status khi MJPEG đang mở, bounded tổng send, socket cleanup hay RAM trên board. Vì LIVE-O02/O03/O04 và L-05 chưa giải quyết, không thêm `CameraStreamingService`, không mở endpoint production và `LIVE_CAMERA_ENABLED=false`. JPEG snapshot polling qua HTTPS chỉ là phương án dự phòng cần duyệt nếu hai listener không đạt board gate; không chuyển sang HTTP plaintext.

## 3. Mã đã triển khai

| Thành phần/file | Thay đổi và giới hạn |
|---|---|
| `src/services/StreamSessionManager.{h,cpp}` | Pure FSM 8 trạng thái; Start trùng/Stop idempotent, UTC+monotonic/rollover/rollback, reason lỗi, gate, 1 phiên; ledger JTI 16 slot/boot fail closed. Chưa có caller HTTP/Wi-Fi production. |
| `src/services/StreamAuth.{h,cpp}` | Canonical capability DRAFT và ECDSA P-256 thực: CNG Native, mbedTLS ESP; kiểm signature, issuer/audience, device/boot/scope, quyền, nbf/exp, trusted UTC, revoke/freshness/replay input. Chưa có decoder/cert/public key provisioned, revocation proof và contract duyệt. |
| `src/services/LiveCaptureCredit.h`, `CapturePriority.h` | Một credit đợi, event > remote > live; không tích lũy JPEG. |
| `src/services/LiveFrameSlot.{h,cpp}`, `src/hardware/PsramLiveBufferAllocator.{h,cpp}` | Slot bounded, JPEG validate/copy, `CameraFrame` reset đúng một lần trước sender view; cancel không free khi đang SENDING; cấp PSRAM không fallback DRAM. Chưa gắn sender/HTTPS. |
| `src/services/EventRuntime.{h,cpp}`, `src/main.cpp` | Camera owner vẫn duy nhất; worker chọn Door Event trước Remote rồi Live credit; kiểm queue/policy/generation trước và sau driver. Control loop enqueue Door Event trước xử lý remote cùng lượt. Live credit bị feature gate khóa. Không đổi event ID/metadata. |
| `include/config.h`, `platformio.ini`, `docs/DECISIONS.md` | L-01–L-04/L-06 tập trung PROVISIONAL; `LIVE_CAMERA_ENABLED=false`; Native thêm nguồn pure và Windows `bcrypt`; board/pin/profile cũ giữ nguyên. |
| `test/test_native_live/test_main.cpp` | 13 test mới với chữ ký test fixture riêng, không sửa 122 assertion Native V1.0. |

`Camera`, `CameraFrame`, `CaptureWorker`, `NetworkRuntime`, `SyncManager`, `SDStorage`, Firebase/Supabase, DoorSensor, BuzzerTimer, ConfigManager và CommandManager không đổi. Failover Firebase → Supabase → microSD vẫn giữ. Live không tạo event/Pending/video/FCM. Không có `CameraStreamingService` thực thi, nên không tuyên bố chức năng xem trực tiếp đã hoạt động.

## 4. Kiểm thử và tài nguyên

Lệnh đầy đủ: `& .\scripts\handover\run_checks.ps1 -LogDir 'artifacts/live_camera/prompt15_2/final_checks'`. `final_checks/results.json`: hai firmware build, profile isolation, Native, Mock Server, ba integration, traceability, QC compile/run đều exit 0. **V1.0 regression 195/195 PASS** = 122 Native cũ + 27 Mock Server + 10 Adapter + 8 Sync + 9 Remote + 19 QC; **Live Native mới 13/13 PASS**, Live Mock API 0 vì endpoint chưa có. `pio test -e native` tổng **135/135**. Historical Prompt 12.1 snapshot verifier exit 1 vì assertion về Bug Report vốn thay đổi ở P13/P14; verifier V1.0 độc lập PASS. Không có defect V1.0 mới xác nhận bởi hồi quy host.

| Profile | RAM tĩnh | Flash | Bin | Δ với Prompt 14 |
|---|---:|---:|---:|---|
| `esp32cam` | 54.896 B | 1.134.617 B | 1.141.200 B | +8 / +1.040 / +1.040 B |
| `esp32cam_hw_test` | 55.176 B | 1.138.345 B | 1.144.928 B | +8 / +1.052 / +1.056 B |

Các module không được wiring có thể bị linker loại; không dùng số trên dự báo tài nguyên HTTPS Live. Chưa đo FPS/frame latency/event latency, free internal heap/PSRAM, TLS heap, stack high-water, Wi-Fi throughput, dòng/áp/nhiệt, watchdog/brownout hay long-run trên board. 49/49 TC gốc và 32/32 TC_LIVE giữ **NOT RUN** (Actual Live trống), không lấy Native/Mock làm PASS nghiệm thu.

## 5. Lỗi, blocker và điều kiện sang mốc sau

- Lỗi build trong quá trình phát triển: `LiveFrameView` aggregate assignment không được compiler Arduino C++11 chấp nhận; đã sửa gán từng trường, sau đó hai profile build PASS. Windows CNG header không có `BCryptHash`; đã dùng `BCryptCreateHash/HashData/FinishHash`, Native P-256 test PASS. Lượt log đầu đã bị ghi đè khi chạy lại cùng tên; bằng chứng cuối ở `final_checks/` xác nhận bản sửa, không coi lỗi tạm là defect còn tồn tại.
- LIVE-O01 **OPEN** (Disarmed quyền xem), LIVE-O02 **OPEN** (identity/capability/API), LIVE-O03 **BLOCKED** (device cert/key + App pin), LIVE-O04 **OPEN** (revocation freshness/offline), LIVE-O05 **OPEN** (event latency khi driver/V1 handoff chặn), LIVE-O06 **OPEN** (status/heartbeat/privacy log). L-01–L-04/L-06 PROVISIONAL, L-05 OPEN. P-004/O-007 và GPIO12 không tự chốt/mở khóa.
- Điều kiện để triển khai HTTPS transport và xem xét Prompt 15.3: Cloud/App/Security duyệt contract/cert/pin/revocation; board đo hai listener/TLS/socket/PSRAM/stack và Stop/Status đồng thời; có bounded send và chính sách lỗi; test event/remote/còi/SD/heartbeat dưới tải; hoàn tất TC_LIVE cần bằng chứng HW/CLOUD/APP và duyệt ngưỡng L-05/LIVE-O05. Nếu hai listener không khả thi, đề xuất snapshot polling HTTPS để người dùng duyệt.

Chi tiết module, test và hướng dẫn gate: `docs/live_camera/LIVE_CAMERA_IMPLEMENTATION_STATUS.md`, `LIVE_CAMERA_DEVELOPER_TEST_REPORT.md`, `LIVE_CAMERA_INTEGRATION_BLOCKERS.md`, `LIVE_CAMERA_HARDWARE_TEST_GUIDE.md`, `LIVE_CAMERA_CHANGELOG.md`.
