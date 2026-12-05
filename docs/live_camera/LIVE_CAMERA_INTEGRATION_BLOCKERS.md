# Blocker tích hợp Live Camera sau Prompt 15.2

## Security và hợp đồng

- **LIVE-O01 OPEN:** Product/Privacy xác nhận quyền xem khi DISARMED; mặc định từ chối, Stop khi Disarm.
- **LIVE-O02 OPEN:** Cloud/App xác nhận authority, identity mapping, canonical capability/wire encoding, issuer/audience/scope, JTI retention, public key rotation và API DRAFT. Native test key không được dùng production.
- **LIVE-O03 BLOCKED:** thiếu cấp/lưu/xoay device HTTPS cert/private key và App pin. Không có key thật trong source/ZIP; firmware không khởi động HTTPS Live nếu thiếu provisioning.
- **LIVE-O04 OPEN:** thiếu signed/TLS-protected revocation proof, freshness bound và chính sách Cloud offline. Boolean trong pure logic chỉ là input đã được chứng thực mà transport tương lai phải cung cấp.
- **LIVE-O06 OPEN:** status/heartbeat schema và log retention cần Cloud/App/Product duyệt. Sáu endpoint V1.0 không đổi.

## Firmware và phần cứng

- **LIVE-O05 OPEN:** đo event latency khi camera driver hoặc `CaptureWorker` đang chờ handoff đồng bộ; ưu tiên queue chỉ ở ranh giới an toàn. Cần ngân sách độ trễ được duyệt trước khi bật Live.
- Proof hai HTTPS listener chỉ chứng minh compile/link. Cần chạy trên ESP32-CAM với cert/key staging và App pin: TLS handshake, hai task phục vụ Stop/Status lúc MJPEG mở, bounded send, socket cleanup, heap/PSRAM/stack, sensor/còi/SD/Cloud cùng tải. Header pinned không có async request API; không thay bằng HTTP plaintext.
- **Cập nhật 15.2A:** `CameraStreamingService` và năm local handler đã compile/link trong `esp32cam_live_test`; chưa chạy board, chưa provision cert/key/issuer/revocation production, không có Backend revoke poll. Live production vẫn DISABLED. Nếu hai listener không đáp ứng tài nguyên/đồng thời trên board, trình Product/Cloud/App phương án JPEG snapshot polling **qua HTTPS** để duyệt.
- L-05 send deadline, frame acquisition budget, min heap/stack vẫn OPEN; không chốt số chỉ từ build.

Không nâng 32 TC_LIVE lên PASS. Prompt 15.3 chỉ bắt đầu sau khi gate phần mềm 15.2A được người dùng đánh giá; các bài HW/Cloud/App phải có kế hoạch và bằng chứng riêng trước khi bật Live production.

## Cập nhật Prompt 15.3 — kiểm thử developer

- `LIVE-O01` OPEN, `LIVE-O02` OPEN, `LIVE-O03` BLOCKED, `LIVE-O04` OPEN, `LIVE-O05` OPEN, `LIVE-O06` OPEN; không mục nào được tự phê duyệt. L-05 OPEN, L-07 PROVISIONAL.
- Test profile có hook `snapdoor_live_test_provision` và task retry điều kiện; thiếu implementation ngoài repo, cert/key staging, issuer key, authenticated revocation cache, Wi-Fi/UTC/Applied Config thì listener vẫn đóng. `LIVE_CAMERA_TEST_PROVISIONING.example.json` chỉ là checklist placeholder, không phải credential.
- LIVE-DEF-001 đã RESOLVED ở mức Native/Build; LIVE-DEF-002 đã RESOLVED ở mức source/build. ESP HTTPD callback lifecycle, shutdown latency và 2 listener TLS chưa được test trên board. Nhóm HW cần thử destroy/Stop khi sender và control handler còn active, đồng thời kiểm `sender_exited_` cleanup khi control loop ngừng.
- 49 TC V1 và 32 TC Live vẫn NOT RUN; staging Cloud/App, App pin, revoke proof và đo headroom/latency là điều kiện riêng sau gate phần mềm. Không coi 225 host PASS là Live operational.
