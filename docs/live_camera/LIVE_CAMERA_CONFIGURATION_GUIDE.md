# Cấu hình transport Live Camera — Prompt 15.2A

**Trạng thái:** giao diện provisioning đã có; chưa có nguồn certificate, private key, public key issuer hay cache revocation được nhóm Cloud/Security duyệt. `cfg::LIVE_CAMERA_ENABLED=false`; production không gọi `CameraStreamingService`. Profile `esp32cam_live_test` chỉ compile/link cùng source, gọi `begin()` khi chưa provision và phải trả `false`; không mở listener.

## Đầu vào bắt buộc

Caller tin cậy phải tạo `LiveProvisioning` trước `begin()` với:

1. Certificate HTTPS PEM và private key PEM của thiết bị, cùng cặp được mbedTLS parse/kiểm tra. Device private key không được lưu trong source, tài liệu, ZIP hoặc log; không dùng service account/FCM admin key/Supabase service role. App phải có pin/cert identity được xác minh qua kênh pairing đã duyệt.
2. Public key issuer dạng điểm P-256 uncompressed 65 byte, `issuer`, `device_id`, `boot_id`. `device_id`/`boot_id` phải khớp identity tin cậy mà service nhận trong constructor. Test public key ở Native không phải key production. Rotation/thu hồi key cần hợp đồng Cloud/App/Security.
3. `ILiveRevocationCache` do bên tích hợp cung cấp. `readCached(jti, nowUtc, fresh, revoked)` phải đọc **proof Backend đã xác thực**, chỉ từ cache, không gọi mạng/đợi vô hạn; trả freshness và trạng thái theo đúng JTI. Khi thiếu/stale proof, transport từ chối hoặc dừng phiên. `readCached("")` dùng kiểm tra khả năng cache toàn cục khi bắt đầu listener. Chưa có implementation production.
4. `TimeService` đã có UTC tin cậy, Wi-Fi kết nối, PSRAM đủ tối thiểu 512 KiB. `armed` được cập nhật từ Applied Config qua `poll()`; khi Disarm, phiên bị đóng. Policy DISARMED vẫn LIVE-O01 OPEN.

`configure()` sao chép PEM vào buffer sở hữu riêng, kiểm cặp cert/key, kiểm public key trên curve P-256, kiểm identity và port trùng; failure trả `false` và xóa bản sao key tạm. `begin()` chỉ được phép sau configure và đủ gate. Port mặc định: control HTTPS 443, MJPEG HTTPS 8443, hai HTTPD control ports 32768/32769; override chỉ qua provisioning tin cậy. Giới hạn ở `include/config.h` L-07 PROVISIONAL: 2 sockets/listener, 8 KiB stack/task, 1 s send/recv call, 3 s/frame, 2048 B/chunk, một viewer, body 256 B, token 1024 B. Không coi các số này đã được duyệt hoặc đo trên board.

Capability wire DRAFT: `base64url(JSON claims).base64url(raw ECDSA P-256 R||S)`. JSON có đúng `iss,aud,device_id,boot_id,scope,session_id,jti,nbf,exp,camera_view`; chữ ký trên canonical text `SNAPDOOR-LIVE-V1` của `StreamAuth`, không ký nguyên JSON. Cloud/App phải xác nhận chính xác schema, canonical bytes, issuer, audience, scope, key rotation và TTL trước khi production gọi configure. Không đưa token vào query string; mọi local request dùng `Authorization: Bearer` qua HTTPS với App pin.

## Kiểm thử tích hợp sau khi được duyệt

1. Trên staging/board có quyền, provision certificate/key/pin và cache proof xác thực; ghi fingerprint/identity ngoài log firmware chứa secret. Xác nhận `begin()` mở hai listener và App pin TLS thành công.
2. Gọi `GET /v1/live/capabilities`, `POST /v1/live/sessions`, `GET /v1/live/sessions/{id}`, `GET /v1/live/sessions/{id}/mjpeg`, `DELETE /v1/live/sessions/{id}` bằng token đã ký. Kiểm 401/403/409/410/503 và chỉ một viewer, Start trùng không gia hạn.
3. Khi MJPEG mở, phát Door Event và Remote Capture theo checklist HW; đo event latency, frame pause/resume, Pending/event metadata, còi và Cloud ACK. Kiểm Stop/Status đồng thời, client chậm/ngắt, Wi-Fi mất, Disarm, hết hạn, revoke, reboot và ledger JTI đầy.
4. Ghi free heap/PSRAM, TLS handshake memory, stack high-water, FPS, frame/Stop/event latency, nguồn/nhiệt và long-run. Chỉ mở production sau khi LIVE-O01–O06, L-05/L-07 và kết quả HW/Cloud/App được duyệt.

Không upload board, không dùng Cloud thật, không bật GPIO12 hoặc `LIVE_CAMERA_ENABLED` chỉ để hoàn thành Prompt 15.2A.

## Cập nhật Prompt 15.3 — điểm nối kiểm thử có điều kiện

`esp32cam_live_test` có hook yếu `snapdoor_live_test_provision(deviceId, bootId, LiveProvisioning*)` khai báo ở `src/network/LiveTestProvisioning.h`. Không có implementation trong repo; mặc định `provisioned=0, listening=0`. Sau khi HW/Security/Cloud duyệt hợp đồng, nhóm tích hợp có thể cung cấp **implementation riêng không commit** trong `src/local/` (đã gitignore), build chỉ với `SNAPDOOR_LIVE_TEST_PROFILE`. Provider phải lấy certificate/key staging từ nguồn tin cậy ngoài repo, điền toàn bộ `LiveProvisioning`, giữ `ILiveRevocationCache` và dữ liệu proof sống suốt vòng đời service; không trả `true` nếu thiếu bất kỳ đầu vào nào. `configure()` sẽ sao chép PEM/public key và kiểm tra cặp cert/key/identity; source provider không được chứa credential hardcode. File `LIVE_CAMERA_TEST_PROVISIONING.example.json` chỉ liệt kê trường cần cấp, `enabled=false`, không được nạp trực tiếp vào firmware.

Khi provider trả true và `configure()` thành công, một task riêng trong Live test profile chờ Wi-Fi, UTC tin cậy, revocation proof fresh và PSRAM rồi mới gọi `begin()`; control loop không làm thao tác khởi động HTTPS blocking. Listener mở nhưng **không tự tạo session/chụp ảnh**. Không có provider, hoặc thiếu một gate, không có listener. Hook này không xuất hiện trong production/HW test profile. Nhóm HW vẫn cần cung cấp source provider bảo vệ key, staging cert/issuer key, revocation cache đã xác thực, Wi-Fi/NTP và Applied Config ARMED; Cloud/App phải duyệt LIVE-O01–O04 trước test trên board. Đo task/HTTPS heap và Stop latency; không coi build là bằng chứng runtime.
