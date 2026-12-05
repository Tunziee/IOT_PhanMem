# Prompt 15.2A — Live Camera streaming transport

05/12/2026, workspace `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`. **Gate: SOFTWARE TRANSPORT IMPLEMENTED ở mức source, compile/link và Native. Live production DISABLED; HTTPS/MJPEG trên board, Cloud và App NOT RUN.** Chưa chuyển Prompt 15.3 hoặc đóng gói V1.1.

## 1. Baseline và bảo toàn

Prompt 15.2: V1 host 195/195 (Native 122, Mock/Integration 54, QC 19), Live Native 13/13, tổng 208/208; 49 TC V1 và 32 TC Live nghiệm thu NOT RUN. Trước sửa lưu `artifacts/live_camera/prompt15_2a/prechange/workspace_snapshot.zip`, `hashes.csv`, `git_status.txt`, `tracked_diff.patch` và hash ZIP. Không reset/clean/commit/push. ZIP V1.0 `release/SnapDoor_IoT_Firmware_Handover.zip` vẫn SHA-256 `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`; verifier riêng PASS manifest 576, source 372, workbook 195/49, secret/profile/evidence và CRC 578 thành viên (`artifacts/live_camera/prompt15_2a/v1_release_integrity.log`). Không sửa ZIP, snapshot source, workbook hoặc log lịch sử.

## 2. Source/config thay đổi

Thêm `src/network/CameraStreamingService.{h,cpp}`, `src/services/StreamCapabilityCodec.{h,cpp}`, `LiveTransportCore.{h,cpp}`, `LiveSendPolicy.h`, `test/test_native_live_transport/test_main.cpp`. Sửa `src/services/EventRuntime.{h,cpp}`, `StreamSessionManager.h`, `src/network/TimeService.{h,cpp}`, `src/main.cpp`, `include/config.h`, `platformio.ini`. L-07 PROVISIONAL ghi trong `docs/DECISIONS.md`; tài liệu Live/Implementation Status cập nhật. Không thay pinout, camera driver, SD/Cloud provider, event metadata hoặc V1 failover Firebase → Supabase → microSD.

## 3. CameraStreamingService

Service là adapter HTTPD của logic sản phẩm: sở hữu hai listener, PEM/key được copy, mutex, `LiveTransportCore`, PSRAM allocator và `ILiveFrameSink`. Callback capture worker chỉ copy JPEG vào slot và trả driver framebuffer; request handler không gọi camera driver, Cloud hay SD. `poll()` nhận Armed từ Applied Config, kiểm Wi-Fi/UTC/revoke, ngắt/cấp Live credit và ưu tiên Door/Remote. Không có caller provisioning production.

## 4. Hai HTTPS listener

`esp_https_server` pinned Arduino-ESP32 2.0.17: control 443 và stream 8443, HTTPD control ports 32768/32769, handler task/socket riêng, 2 sockets/listener, 8 KiB stack/task, send/recv timeout 1 s/call. Header SDK không hỗ trợ async request API nên cách tách listener được compile/link trong `esp32cam_live_test`. Chưa xác minh handshake, hai task phục vụ đồng thời hoặc socket cleanup trên board; không dùng HTTP plaintext/`setInsecure()`.

## 5. MJPEG

`GET .../mjpeg` yêu cầu auth, một viewer và session generation đúng; response `multipart/x-mixed-replace; boundary=frame`, từng part có `Content-Type: image/jpeg`, `Content-Length` và sequence. JPEG từ PSRAM slot, không từ framebuffer driver. `LiveSendPolicy` gửi theo chunk 2048 B và deadline 3000 ms/frame bằng hiệu `millis()` unsigned. L-07 chỉ là giới hạn thử, L-05 còn OPEN. Client chậm/lỗi/cancel kết thúc handler và dọn slot sau khi sender trả view.

## 6. API local

Handler đã có: `GET /v1/live/capabilities`, `POST /v1/live/sessions`, `GET/DELETE /v1/live/sessions/{id}` trên control listener, `GET /v1/live/sessions/{id}/mjpeg` trên stream listener. Token chỉ nhận trong `Authorization: Bearer`, không query/URL. Body Start tối đa 256 B, schema chính xác `session_id` + `profile`; JSON response có `Cache-Control: no-store`. Status code/path/schema vẫn DRAFT cho Cloud/App duyệt, chi tiết ở `docs/live_camera/LIVE_CAMERA_API_DRAFT.md`. Chưa gửi request mạng tới board.

## 7. Authentication

`StreamCapabilityCodec` giải `base64url(JSON).base64url(raw R||S)` tối đa 1024 B, giới hạn claim/kiểu/độ dài JSON và chữ ký 64 B. `StreamAuth` xác minh ECDSA P-256 thật (CNG Native, mbedTLS ESP), canonical `SNAPDOOR-LIVE-V1`, issuer/audience/device/boot/scope, permission, NBF/EXP, UTC tin cậy, JTI và revocation. Mỗi request kiểm lại. Cache revoke được tra theo JTI của request; session đang mở được tick bằng JTI của chính nó. Không có public signing key/private key production hoặc implementation cache revoke; thiếu/stale proof fail closed. Contract wire vẫn LIVE-O02 DRAFT.

## 8. Session lifecycle

`LiveTransportCore` phối `StreamSessionManager`, auth và slot: một phiên/viewer, duplicate Start không gia hạn, Stop idempotent, JTI ledger 16 slot/boot không evict, UTC và monotonic deadline, rollback/Disarm/Wi-Fi loss/revoke/camera failure/Stop gây cancellation. Generation chặn credit cũ; status snapshot và reason không chứa token/ảnh. JTI ledger policy PROVISIONAL, reboot không duy trì JTI nhưng boot ID đổi và token cũ bị từ chối.

## 9. Socket timeout và cleanup

Mỗi `httpd_resp_send_chunk` có SDK socket timeout 1 s; tổng thời gian frame kiểm trước/sau mỗi chunk, timeout hoặc write error dừng phiên. `stopServer()` không gọi blocking HTTPD stop khi còn request/sender; sender phải rời handler rồi mới release slot. Đường mất lock đánh dấu `sender_exited_` cho `poll()` cleanup. Chưa có HW evidence về bound thực tế của SDK/TLS close hay Stop latency.

## 10. Frame ownership

`CameraFrame` được reset đúng một lần sau khi `LiveFrameSlot.publish` copy ảnh và trước khi sender lấy view. Slot PSRAM tối đa 512 KiB, không fallback DRAM; chỉ một frame pending. `cancel()` không free vùng đang SENDING; `releaseFrame()` rồi `closeViewer()` kết thúc dọn. Native test kiểm stop trong khi view còn dùng và đúng một free; PSRAM thật chưa đo.

## 11. Camera arbitration

`EventRuntime` là owner camera; thứ tự Door Event → Remote Capture → một Live credit. Khi Door/Remote đang xử lý hoặc xếp hàng, Live tạm dừng; worker kiểm queue/permission trước và sau driver capture. Live không tạo event, Pending, FCM hoặc Cloud upload. Synchronous handoff V1 có thể chặn worker; độ trễ event dưới tải cần đo theo LIVE-O05/L-05.

## 12. Cơ chế cấu hình

`LiveProvisioning` nhận device HTTPS cert/private key PEM, issuer P-256 public key, identity, boot ID, `ILiveRevocationCache` đã xác thực và port override. `configure()` kiểm cặp cert/key, public key trên curve, identity và giới hạn kích thước; xóa key copy khi lỗi/destructor. `begin()` kiểm feature/test profile, provisioning, Wi-Fi, UTC, revocation freshness và PSRAM. `esp32cam_live_test` gọi `begin()` **không có provisioning** để compile/link nhưng trả false; không mở listener hay stream. Production không tạo service, `LIVE_CAMERA_ENABLED=false`; HW profile không thay đổi. Xem `docs/live_camera/LIVE_CAMERA_CONFIGURATION_GUIDE.md`.

## 13. Build

Lệnh: `& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e esp32cam_live_test`; `powershell -NoProfile -ExecutionPolicy Bypass -File scripts/handover/run_checks.ps1 -LogDir artifacts/live_camera/prompt15_2a/final_checks`. Cả ba profile **SUCCESS**, không upload. Partition app 3.145.728 B (`huge_app.csv`).

| Profile | RAM tĩnh B | Flash B | Bin B | Baseline 15.2 RAM / Flash / Bin B |
|---|---:|---:|---:|---|
| Production | 54.896 | 1.137.069 | 1.143.648 | 54.896 / 1.134.617 / 1.141.200 |
| HW test | 55.176 | 1.140.837 | 1.147.408 | 55.176 / 1.138.345 / 1.144.928 |
| Live test | 56.420 | 1.189.677 | 1.196.256 | profile mới |

So với Prompt 14, production +8 RAM/+3.492 Flash/+3.488 bin; HW +8 RAM/+3.544 Flash/+3.536 bin. Số cuối từ `build_prod_stack_final.log`, `build_hw_stack_final.log`, `build_live_stack_final.log` và binary trong `.pio/build/`. Production/HW còn không wiring Live nên linker có thể bỏ code. Chỉ Live test profile chứng minh toàn transport được link. Các số là static build, không suy free heap/TLS RAM/FPS.

## 14. Native Test

`final_checks/native_all.log`: **145/145 PASS, 0 FAIL** = 122 V1 cũ + 13 Live Prompt 15.2 + 10 transport mới. 10 bài mới test decoder/chữ ký thật, Start trùng/Stop/Status/replay, thiếu/sai/token quá giới hạn, permission/revoke/stale/expiry/Wi-Fi/Disarm, priority, JPEG/slot/generation/alloc fail, deadline/socket failure/cancel. Body bound 256 B được kiểm theo mã handler và compile, chưa có Native HTTP parser test. Hai bài socket dùng clock và writer giả lập **gọi đúng `LiveSendPolicy` sản phẩm**, không kiểm HTTPD/TLS.

## 15. Mock Test

`final_checks/mock_server.log` 27/27, `cloud_adapter.log` 10/10, `sync_integration.log` 8/8, `remote_integration.log` 9/9, tổng Mock/Integration V1 54/54. Live socket/clock Mock **2/2** chạy trong Native, gọi trực tiếp `LiveSendPolicy` sản phẩm (đã tính trong 10 bài Native mới, không cộng hai lần). Live HTTP Mock end-to-end 0 bài do ESP HTTPD adapter không chạy Native; đánh **NOT RUN**, không ghi HTTPS PASS.

## 16. QC regression và traceability

`final_checks/qc_faults.log` **19/19 PASS**, compile QC exit 0; profile isolation PASS (diagnostics không vào production, GPIO12 locked); traceability exit 0, 49 TC/15 FR. Tổng host **218/218 PASS** = 195 V1 + 13 Live cũ + 10 Live mới. 49 TC nghiệm thu V1 và 32 TC Live đều **NOT RUN**, không chuyển PASS từ test thành phần.

## 17. Lỗi phát hiện và còn tồn tại

- Đã sửa lỗi xác minh revoke: request token mới phải tra proof theo JTI của nó, không dùng JTI của session trước; session tick dùng JTI phiên hiện hành. Test Native riêng PASS.
- Đã thêm kiểm `snprintf` response Start để không gửi JSON bị cắt; thêm bounded send policy và giữ buffer đến khi sender trả.
- Historical verifier Prompt 12.1 **exit 1** ở `qc/prompt12_1/verify_handover.py:43`: assertion `assert not (final / "SnapDoor_IoT_Bug_Report.xlsx").exists()` trái với workbook đã thêm hợp lệ ở P13/P14. Log `final_checks/handover_verify_old_snapshot.log` xác nhận AssertionError. Không sửa assertion/hash lịch sử. Verifier ZIP V1 riêng PASS.
- Không phát hiện hồi quy V1 qua host checks. Runtime HTTPS/TLS concurrency/cleanup, TLS heap/stack và event latency chưa được xác minh; đây là **rủi ro/điều kiện**, chưa gán defect đã xác nhận.

## 18. Tài nguyên

Bảng số liệu RAM/Flash/bin ở mục 13 là static build. Runtime free heap/PSRAM, TLS handshake memory, hai HTTPD stack high-water, FPS, frame/event/Stop latency, Wi-Fi throughput, nguồn/nhiệt và long-run đều NOT RUN; nhóm HW đo theo mục 20.

## 19. LIVE-O01–O06 và quyết định

| ID | Trạng thái giữ nguyên | Cần nhận lại |
|---|---|---|
| LIVE-O01 | OPEN | Product/Privacy duyệt xem khi DISARMED; code mặc định từ chối/Stop |
| LIVE-O02 | OPEN | Cloud/App duyệt identity, capability wire/canonical, API/JTI/key rotation |
| LIVE-O03 | BLOCKED | Provision cert/private key thiết bị và App pin/rotation |
| LIVE-O04 | OPEN | Authenticated revoke proof, freshness/offline policy |
| LIVE-O05 | OPEN | Event/remote/heartbeat latency ngân sách và đo board |
| LIVE-O06 | OPEN | Status/heartbeat schema, log retention/privacy |

L-07 PROVISIONAL cho thông số transport test; L-05 vẫn OPEN. Không tự duyệt P-004/O-007 hoặc mở GPIO12.

## 20. Bàn giao HW

Theo `LIVE_CAMERA_HARDWARE_TEST_GUIDE.md`: sau khi có staging/approval, đo free internal heap/PSRAM, TLS handshake memory, stack high-water, FPS, frame/event/Stop latency, Wi-Fi throughput, nguồn/điện áp/nhiệt và long-run; kiểm hai listener Stop/Status khi MJPEG mở, socket chậm/ngắt, Wi-Fi/Disarm/revoke, Door/Remote/SD/Cloud đồng thời. Ghi raw log/reset reason, board/firmware hash và điều kiện; không bật GPIO12 khi chưa verified.

## 21. Bàn giao Cloud & App

Cloud cung cấp identity mapping, signed capability theo canonical DRAFT, issuer public key/rotation, authenticated JTI revoke cache proof và freshness, certificate/key provisioning/pairing với App pin. DoorGuard gọi năm local API qua HTTPS LAN với Authorization header và pin, parse multipart, đóng stream/Stop/revoke khi rời màn hình. Backend ba endpoint DRAFT và contract status cần duyệt; không dùng token URL hoặc service key trong firmware. Xem `LIVE_CAMERA_CLOUD_APP_HANDOVER.md` và `LIVE_CAMERA_CONFIGURATION_GUIDE.md`.

## 22. Chưa hoàn thành

Chưa có caller provisioning production, cache revocation production, Cloud/App contract duyệt, thử trên board/staging, 81 TC nghiệm thu, đo ngưỡng L-05/L-07; Live vẫn disabled.

## 23. Điều kiện chuyển Prompt 15.3

Người dùng đánh giá gate 15.2A trước Prompt 15.3. Để bật production sau này: LIVE-O01–O06 và security contract/provisioning được duyệt, hai listener/TLS/PSRAM/Stop và priority/latency được chứng minh trên board, Cloud/App E2E và TC liên quan có bằng chứng. Nếu dual listener không đạt, trình phương án HTTPS JPEG snapshot polling để duyệt riêng, không tự chuyển giao thức.
