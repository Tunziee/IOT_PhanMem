# Prompt 15.3 — Live Camera Developer Testing & Regression

Ngày 05/12/2026 · Workspace `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT` · Kết luận: **DEVELOPER TESTING COMPLETE trong phạm vi host BUILD/NATIVE/MOCK/QC; chờ đánh giá trước Independent QC 15.4.** Live Camera chưa operational/production ready.

## 1. Phạm vi kiểm thử

Rà source Live V1.1 sau 15.2A, kiểm auth/session/API parser/send/ownership/priority/concurrency, fault injection Native, regression V1, provisioning test profile và bảo toàn V1.0. Không nạp board, không Cloud/App thật; HTTPD/TLS trên ESP chưa chạy.

## 2. Source snapshot

Trước sửa, giữ `artifacts/live_camera/prompt15_3/prechange/workspace_snapshot.zip`, `git_status.txt`, `tracked_diff.patch`, `v1_zip_sha256.txt`. Workspace đã có nhiều thay đổi chưa commit từ các mốc trước; không reset/clean/commit/push. `git diff --check` exit 0, có warning CRLF từ file lịch sử. ZIP V1.0 SHA-256 vẫn `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`; verifier riêng PASS 576 source manifest data, 195 software tests, 49 acceptance NOT RUN, CRC 578 entries (`artifacts/live_camera/prompt15_3/v1_release_integrity.log`).

## 3. Các module đã rà soát

`StreamSessionManager`, `StreamAuth`, `StreamCapabilityCodec`, `LiveTransportCore`, `LiveSendPolicy`, `LiveCaptureCredit`, `CapturePriority`, `LiveFrameSlot`, `PsramLiveBufferAllocator`, `CameraStreamingService`, `EventRuntime`, `TimeService`, `main.cpp`, `config.h`, `platformio.ini`. Ma trận interface/input/error/boundary/ownership/thread/test gap ở `docs/live_camera/LIVE_CAMERA_TEST_COVERAGE.md`. Không đo code coverage phần trăm.

## 4. Test cũ và test mới

Baseline 15.2A **218** = V1 195 (Native122, Mock/Integration54, QC19) + Live23 (Native13+Transport10). Thêm **7** Native Transport tại `test/test_native_live_transport/test_main.cpp`: duplicate/escaped/unknown claim, malformed base64/type, Start 255/256/257 B và duplicate, bad path/body, Bearer, deadline trước/tại/sau và rollover. Không cộng hai bài socket/clock lần nữa. Lượt cuối **225/225 host PASS**.

## 5. Authentication Test

Native gọi logic sản phẩm và Windows CNG để xác minh chữ ký ECDSA P-256 thật; kiểm sai signature/public key/length, claim scope/permission/device/boot, thời gian và revoke input. Decoder mới quét JSON phẳng trước ArduinoJson, từ chối claim trùng, escaped duplicate và claim ngoài schema. Auth token URL không được chấp nhận theo path parser. Production binary scan không thấy marker `snapdoor_live_test_provision`, `SNAPDOOR_LIVE_TEST_PROFILE`, `test-issuer`; chuỗi `BEGIN PRIVATE KEY` trong binary là marker parser TLS nên không được coi là bằng chứng credential nhúng. Verifier release riêng secret scan PASS. Cloud canonical contract LIVE-O02 và mbedTLS runtime chưa kiểm.

## 6. Session Test

Native kiểm Start hợp lệ/trùng/busy, Stop idempotent, expiry, UTC rollback, millis rollover, reboot, Wi-Fi/Disarm/revoke/disconnect/camera fail, generation/second viewer, JTI ledger 16 slot fail closed và replay. Đường Start trùng không gia hạn. Board FreeRTOS interleave chưa đo; retention ledger L-06 PROVISIONAL.

## 7. API Test

Năm route local đã compile trong `CameraStreamingService`: GET capabilities, POST sessions, GET/DELETE sessions/{id}, GET sessions/{id}/mjpeg. `LiveRequestCodec` được HTTPD handler gọi trực tiếp và Native test với body rỗng/sai, 255/256/257 B, khóa trùng/ngoài schema, path/query sai, Bearer thiếu/sai/quá dài. Source review kiểm `snprintf` Start chống truncation, JSON error và `Cache-Control: no-store`. Chỉ **request parsing logic** có Native PASS; ESP HTTPD receive/response/status/method/TLS end-to-end NOT RUN.

## 8. MJPEG Test

Source ghi `multipart/x-mixed-replace; boundary=frame`, per-frame Content-Type/Length/sequence và CRLF; `LiveSendPolicy` Native dùng fake clock/writer trên code sản phẩm cho chunk, writer fail, cancel, deadline trước/tại/sau 3000 ms và rollover. JPEG thật qua HTTPS, partial write/SDK timeout và bound tổng thời gian trên board NOT RUN. Per-call timeout không chứng minh tổng send deadline tuyệt đối.

## 9. Frame Ownership Test

Native slot/fault injection kiểm empty/ready/sending, invalid/oversize JPEG, 512 KiB cap, alloc fail, busy/stale generation, cancel/release lặp và framebuffer driver trả trước sender. `CameraStreamingService` không giữ core mutex khi gọi socket. PSRAM thật, callback đến muộn và double free dưới FreeRTOS race chưa chạy. Host WinLibs GCC không có `libasan.a`/`libubsan.a`; không tuyên bố sanitizer PASS.

## 10. Camera Arbitration Test

Native `CapturePriority` và credit kiểm Door Event → Remote Capture → Live, credit tối đa một và không tích lũy. Source review: Live chỉ lấy copy JPEG từ worker; không tạo Event ID/Pending/Cloud upload/FCM và không thay đổi Firebase → Supabase → microSD. Queue đầy, driver đang capture, remote deadline dưới tải, event latency/heartbeat gap cần HW/Cloud staging.

## 11. Concurrency Review

Rà control loop, capture worker, network task, hai HTTPS listener, `poll()`, callback và sender cleanup. `LIVE-DEF-002`: destructor cũ có thể giải phóng member khi handler còn giữ `req->user_ctx`; `sender_exited_` phụ thuộc `poll()`. Sửa bằng draining state, active callback counter, destructor đợi stop và `stopServer()` xử lý sender đã thoát ngay cả khi control loop ngừng. ESP build PASS; destroy/Stop đồng thời, wait time và socket shutdown thật **NOT RUN**. Service trong `main.cpp` có static lifetime.

## 12. Provisioning Readiness

`src/network/LiveTestProvisioning.h` cung cấp weak hook `snapdoor_live_test_provision` chỉ trong profile test. `main.cpp` gọi `configure()` có điều kiện và task riêng retry `begin()` sau Wi-Fi, trusted UTC, fresh authenticated revocation cache, PSRAM. Không có provider trong repo; `src/local/` gitignored; `LIVE_CAMERA_TEST_PROVISIONING.example.json` chứa UNSET placeholder, không credential. Nhóm HW/Security/Cloud cần implementation staging riêng cung cấp cert/key/pin, issuer key, identity, cache proof và Applied Config; provider phải giữ object sống. Không có dữ liệu đó thì listener đóng, không tự chụp ảnh. Contract LIVE-O02/O03/O04 vẫn là blocker, xem configuration guide.

## 13. Profile Isolation

`esp32cam`: `LIVE_CAMERA_ENABLED=false`, test hook không link, không tự mở Live. `esp32cam_hw_test`: DIAG và GPIO12 lock giữ; không tự bật Live. `esp32cam_live_test`: compile/link full transport nhưng không provider nên không mở listener. `post_shutdown_checks/profile_isolation.log` PASS; scan production binary marker ở `production_binary_scan.log`. Kích thước binary chỉ là bằng chứng phụ, chưa chứng minh runtime isolation.

## 14. Build

Sau sửa cuối, `post_shutdown_checks/build_esp32cam.log` và `build_hw_test.log` SUCCESS, `post_shutdown_live_build.log` SUCCESS. Lệnh thực tế:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/handover/run_checks.ps1 -LogDir artifacts/live_camera/prompt15_3/post_shutdown_checks
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e esp32cam_live_test
```

PlatformIO pin espressif32 7.1.3, Arduino 2.0.17 và board AI-Thinker ESP32-CAM như baseline. Không upload firmware.

## 15. Native Test

`post_shutdown_checks/native_all.log`: **152 succeeded / 0 failed** qua 14 suite =122 V1 +13 Live 15.2 +17 Live Transport. `duplicate_claim_before.log` lưu test đỏ trước sửa; `duplicate_claim_after_01.log` 17/17 sau sửa. Native không đại diện HTTPS trên board.

## 16. Mock Test

Localhost Mock Cloud **27/27**, Cloud Adapter **10/10**, SyncManager **8/8**, Remote Control **9/9**, tổng **54/54 PASS** theo bốn log trong `post_shutdown_checks/`. Không gọi Cloud thật và không có Live HTTPD Mock E2E; hai fake socket/clock đã nằm trong Native Transport.

## 17. QC Regression

QC V1 harness `post_shutdown_checks/qc_compile.log` compile exit 0, `qc_faults.log` **19/19 PASS**. Profile isolation và traceability exit 0. Historical `qc/prompt12_1/verify_handover.py` exit 1 tại dòng 43 vì giả định cũ không có Bug Report đã bị mốc P13/P14 thay đổi; script `run_checks.ps1` ghi warning, giữ nguyên bằng chứng và không đổi hash/assertion cũ. ZIP V1 verifier hiện hành PASS.

## 18. Defect phát hiện

`LIVE-DEF-001` Medium/P1: JSON duplicate capability claim được ArduinoJson gộp, test Native đỏ trước sửa. `LIVE-DEF-002` High/P1: đường destructor/HTTPD handler có UAF tiềm tàng theo source review; không có incident board. Cả hai được ghi chi tiết trước sửa trong `docs/live_camera/LIVE_CAMERA_DEFECT_LIST.md`; không bịa runtime defect. Hai product defect V1 giữ RESOLVED theo bằng chứng cũ, không CLOSED.

## 19. Bug Fix và Retest

`StrictFlatJson` + `LiveRequestCodec` sửa parser, 17/17 targeted PASS và 152/152 Native full PASS. Draining callback/cleanup sửa lifecycle, ba ESP build và host regression PASS; HW concurrent shutdown NOT RUN. Trạng thái cả hai **RESOLVED trong mức đã nêu, chưa CLOSED**. Log before/after và rủi ro tại `docs/live_camera/LIVE_CAMERA_RETEST_REPORT.md`.

## 20. Tài nguyên firmware

| Profile | RAM tĩnh B | Flash B | Bin B | Δ RAM / Flash / Bin so 15.2A B |
|---|---:|---:|---:|---:|
| Production | 54.896 | 1.137.457 | 1.144.032 | 0 / +388 / +384 |
| HW test | 55.176 | 1.141.221 | 1.147.792 | 0 / +384 / +384 |
| Live test | 56.420 | 1.194.821 | 1.201.392 | 0 / +5.144 / +5.136 |

RAM/Flash từ linker log sau sửa cuối; bin prod/HW từ `final_bin_sizes.json` trước sửa shutdown (code Live không link vào hai profile), live bin đo sau sửa cuối. Không suy FPS, nhiệt, free heap, TLS memory, stack high-water hoặc pin từ số tĩnh.

## 21. Excel kết quả kiểm thử

`docs/live_camera/testing/SnapDoor_IoT_V1.1_Software_Test_Results.xlsx`: 14 sheet theo yêu cầu; mỗi test một dòng, 7 cột, source/log và Actual. Summary dùng COUNTA/COUNTIF/SUM, sau lưu đọc lại **225 PASS, 0 FAIL** host và **81 NOT RUN** nghiệm thu. QA `workbook_style_check_04.log` PASS, `workbook_formulas_04.log` PASS, preview 14 sheet ở `artifacts/live_camera/prompt15_3/workbook_previews/`. Workbook 195 V1 và Excel 49 gốc không sửa.

## 22. Trạng thái 81 Test Case nghiệm thu

49 TC V1 +32 TC Live đều **NOT RUN**, Actual trống; không chuyển PASS từ Native/Mock. Cần tiền điều kiện và bằng chứng HW/CLOUD/APP theo từng Expected Result. `docs/live_camera/LIVE_CAMERA_REQUIREMENT_TRACEABILITY.md` và sheet Traceability chỉ rõ mức thành phần và gate còn thiếu.

## 23. LIVE-O01–O06

| ID | Trạng thái | Đầu vào cần duyệt/đo |
|---|---|---|
| LIVE-O01 | OPEN | Product/Privacy quyền xem DISARMED; mặc định từ chối |
| LIVE-O02 | OPEN | Cloud/App authority, wire/canonical, identity, JTI/key rotation |
| LIVE-O03 | BLOCKED | Device cert/private key provisioning, App pin/rotation |
| LIVE-O04 | OPEN | Authenticated revoke proof/freshness và offline policy |
| LIVE-O05 | OPEN | Board event/remote/heartbeat latency budget và đo |
| LIVE-O06 | OPEN | Status/heartbeat schema và log/privacy retention |

L-05 OPEN, L-07 PROVISIONAL. Không tự phê duyệt hay bật Live production.

## 24. Giới hạn và blocker

ESP HTTPS/TLS handshake, 2 listener Stop/Status với MJPEG, partial socket/close thực, FreeRTOS mutex contention/destruction, PSRAM/heap/stack, event latency, Cloud staging revocation, App pin và 81 TC nghiệm thu NOT RUN. Không có provider staging trong repo. Host ASan/UBSan không có. Gói V1 bảo toàn; GPIO12 khóa, không eFuse/Brownout/Watchdog bypass, không secret hay HTTP plaintext production.

## 25. Điều kiện chuyển Prompt 15.4

Gate **DEVELOPER TESTING COMPLETE ở phạm vi phần mềm host** đạt: rà logic quan trọng, 218 baseline +7 mới đều PASS, defect host đã sửa/retest, 3 profile build, workbook/traceability và hướng dẫn provisioning/HW có. Người dùng đánh giá kết quả này trước khi giao Independent QC 15.4. QC cần kiểm độc lập parser, lifecycle dưới tải và các rủi ro OPEN; Live operational/production release chỉ sau contract/provisioning được duyệt và HW/Cloud/App có bằng chứng riêng.
