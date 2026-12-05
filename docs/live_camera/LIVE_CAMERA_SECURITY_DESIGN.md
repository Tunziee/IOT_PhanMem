# Bảo mật và quyền riêng tư Live Camera (DRAFT)

> **Cập nhật trạng thái 15.2:** Prompt 15.2: `StreamAuth` dùng ECDSA P-256 thật (Native Windows CNG, ESP mbedTLS compile) và claim DRAFT; chưa có wire decoder/public key production, cert/key/pin hoặc revocation proof. Không có endpoint Live mở.

## Mô hình đe dọa và mặc định

Ảnh trực tiếp nhạy cảm hơn metadata. Kẻ tấn công có thể ở cùng Wi-Fi, chiếm token App, replay request, tạo client chậm hoặc truy cập router. Vì vậy LAN chỉ là phạm vi kết nối, **không** là cơ sở xác thực. Live mặc định DISABLED khi thiếu một trong: identity thiết bị được duyệt, quyền Backend, trusted time, chứng chỉ/key server và pin App, PSRAM/tài nguyên, chính sách Arm/Disarm và revocation proof. Không phát frame anonymous, không HTTP plaintext production, không UPnP/port forwarding. Không dùng `setInsecure()` hoặc token quản trị Cloud.

## Luồng tin cậy đề xuất

```mermaid
sequenceDiagram
  participant App as DoorGuard
  participant B as Backend quyền camera
  participant D as ESP32-CAM LAN
  App->>B: HTTPS user auth + quyền camera:view
  B-->>App: capability ký, bind device/boot/scope/jti/exp + device cert pin
  App->>D: HTTPS cert pin + Authorization header
  D->>D: verify chữ ký bằng public key provisioned + trusted UTC + monotonic + replay/policy
  D-->>App: session local + MJPEG qua HTTPS
  B->>D: revocation proof mới qua kênh outbound đã xác thực (DRAFT)
  D->>D: thiếu proof tươi/Disarm/expiry → STOPPING
```

- Chữ ký capability: đề xuất asymmetric public-key verification (ECDSA P-256 nếu pinned toolchain chứng minh hỗ trợ), backend giữ private signing key, device chỉ giữ public verification key. Claim tối thiểu `iss/aud/device_id/boot_id/scope/session_id/jti/nbf/exp`. Không dùng `server_time` trong payload không xác thực để thay đồng hồ thiết bị. Device dùng `TimeService` trusted UTC/holdover hiện có và hạn monotonic từ thời điểm Start; clock rollback/time invalid đóng phiên.
- Replay: `jti` dùng một lần trong boot, duplicate Start cùng session được trả trạng thái chứ không phát stream thứ hai hoặc kéo dài expiry. Token ràng buộc `boot_id` NVS V1.0; reboot phải xin capability mới. Ledger/revocation retention cần nhóm chốt, không giả định RAM ledger tồn tại qua reboot.
- Thu hồi: local Stop đóng ngay tại ranh giới an toàn; Backend revoke cung cấp proof/epoch qua outbound HTTPS có xác thực. Nếu proof không còn mới trong cửa sổ PROVISIONAL, fail closed. Với kiến trúc polling, không thể hứa thu hồi tức thì; độ trễ tối đa phải được đo/chốt. Nếu Backend không cung cấp proof, Live production giữ DISABLED.
- Device HTTPS: cần chứng chỉ identity riêng và private key thiết bị được provision bên ngoài source/release; App xác minh pin/chuỗi tin cậy và host/IP SAN phù hợp. Pinned framework có `esp_https_server`, nhưng TLS server cần thêm RAM và chứng chỉ/key; chưa build/đo trên board. NVS/plain flash key không tự được coi là an toàn trước attacker có quyền vật lý. Quy trình lưu khóa, rotation, mất thiết bị và pairing là blocker LIVE-O03; không ghi eFuse trong mốc này.
- App phải dùng client đặt `Authorization` header trên request stream; không đặt bearer vào URL/query/cookie dễ lộ. `Cache-Control: no-store`; không lưu ảnh/video, screenshot/background và OS logging cần nhóm App đánh giá. Firmware không in token, capability, JPEG hoặc URL chứa credential; log chỉ reason/counter/session ID rút gọn khi cần.
- Network: chỉ listen trên STA LAN đã xác minh, không phát AP công khai, không mở router/firewall/UPnP, không relay ảnh ra Cloud. Không làm yếu TLS outbound Cloud V1.0. Kết nối mất xác minh/ghi nhận auth fail nhiều lần phải rate limit và fail closed, tránh làm nghẽn sensor/heartbeat.

## Quyền theo trạng thái thiết bị

Live `camera:view` là quyền riêng, không suy ra từ `notification_enabled` hay `TEST_CAPTURE`. Mặc định chỉ khi ARMED và Backend đã cấp quyền; DISARMED xem trực tiếp là **LIVE-O01 OPEN**. Khi Disarm, ngừng cấp frame mới và đóng kết nối; bytes đã gửi hoặc đang đi trên TCP không thể thu hồi. Chính sách ảnh sự kiện khi DISARMED P-004 và Remote Capture O-007 vẫn riêng, không bị tài liệu Live tự chốt.

## Gate bảo mật trước bật production

1. Threat model và quyền Backend/App được nhóm Cloud & App duyệt, gồm revocation/offline behavior và identity mapping.
2. Có secure provisioning/cert pin/rotation được kiểm với thiết bị và App; không chứa key thật trong repo/log/gói V1.0.
3. Build pinned toolchain chứng minh HTTPS server, signature verification, two-context control/stream hoặc async an toàn. Board đo internal heap/PSRAM/stack/handshake/throughput khi Cloud/SD/sensor cùng chạy.
4. Test sai cert/host, token hết hạn/khác thiết bị/khác boot/sai scope/replay, lộ URL/log, client chậm và revocation; kết quả test thực trước khi đánh PASS.

Nguồn kỹ thuật: [Espressif HTTPS server v4.4](https://docs.espressif.com/projects/esp-idf/en/v4.4/esp32/api-reference/protocols/esp_https_server.html) mô tả certificate/private key và chi phí socket TLS upstream; [esp32-camera](https://github.com/espressif/esp32-camera/blob/master/README.md) mô tả framebuffer và PSRAM. Chúng là khả năng nền tảng, không phải bằng chứng đã triển khai SnapDoor.
