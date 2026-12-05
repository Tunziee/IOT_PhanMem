# API Live Camera V1.1 — DRAFT, không phá vỡ V1.0

> **Cập nhật trạng thái 15.2A:** Năm endpoint local đã có handler trong `CameraStreamingService` và compile/link ở `esp32cam_live_test`, nhưng chưa được gọi trên board; profile không có provisioning và không mở listener. Ba endpoint Backend vẫn chưa triển khai bởi nhóm Cloud. Mọi schema/status bên dưới vẫn DRAFT, chờ Cloud/App duyệt.

**Chưa được Cloud & App phê duyệt hoặc chạy trên board.** Sáu endpoint V1.0 tại `docs/API_CONTRACT.md` giữ nguyên method, schema, ACK và failover. Đường `/v1/live/*` là code theo hợp đồng DRAFT. Mọi response JSON dưới đây là hợp đồng dự kiến, không phải kết quả đã chạy trên mạng. `session_id` trong path là định danh không bí mật; capability/token **chỉ trong `Authorization` header**, không ở URL/query/redirect/log. DoorGuard phải xác minh chứng chỉ/pin device identity.

## A. Backend Cloud (không chạy trên ESP32-CAM)

| Method + endpoint DRAFT | Auth/quyền | Request → response | Timeout, lỗi và expiry |
|---|---|---|---|
| `POST /api/devices/{id}/live/authorizations` | User App đã đăng nhập, quyền `camera:view` trên device | `{requested_profile, boot_id}` → capability ký, `jti`, `session_id`, `device_id`, `scope=live:view`, `nbf`, `exp`, `boot_id`, cert/public-key pin hoặc reference. Không trả device private key | Backend quyết định TTL tối đa (đề xuất 60 s PROVISIONAL); 401/403, 404 device, 409 policy, 503 auth service. Không dựa vào `server_time` chưa xác thực để device xác minh |
| `POST /api/devices/{id}/live/authorizations/{jti}/revoke` | Chủ phiên/quản trị có quyền | Revoke `jti`, cập nhật revocation epoch/sequence có xác thực → 202/204 | 401/403, 404, 409 đã revoke. Device cần nhận/kiểm proof theo freshness policy; Cloud không thể tuyên bố đã dừng trên device chỉ vì backend ghi revoke |
| `GET /api/devices/{id}/live/revocations` | Device token quyền tối thiểu; HTTPS và ID đã provision | Signed/TLS-protected revocation epoch/list rút gọn → firmware cập nhật state | Poll/cadence PROVISIONAL; nếu proof quá cũ, firmware đóng phiên. Endpoint mới không thay 6 endpoint cũ |

Backend phải xác nhận quyền theo identity Cloud chính thức, không lấy MAC-derived ID V1 làm quyền tự động. Token ký để thiết bị verify offline bằng public key provisioned; ECDSA P-256 đã qua Native CNG và compile/link mbedTLS ESP, **chưa kiểm trên board hoặc với Cloud thật**. Wire encoding/canonical bytes vẫn là đề xuất cần Cloud/App/Security duyệt. `jti`/boot ID và giới hạn một lần dùng ngăn replay; không dùng service account/FCM admin key/Supabase service_role trên thiết bị.

## B. API nội bộ ESP32-CAM qua HTTPS LAN

Tất cả endpoint yêu cầu `Authorization: Bearer <live_capability>` trên kết nối HTTPS được DoorGuard xác minh certificate/public key pin. Token phải có `aud=snapdoor-live`, `device_id`, `boot_id` hiện tại, `scope=live:view`, `jti`, thời hạn hợp lệ và chưa revoke. Start/Stop/status/stream kiểm quyền tại mỗi request; stream kiểm lại expiry/revocation/Disarm trong lúc đang mở. Header `Cache-Control: no-store`; không redirect ra HTTP. Không expose ra WAN/UPnP/port forwarding.

| Method + endpoint DRAFT | Request / response dự kiến | Timeout / expiry / lỗi |
|---|---|---|
| `GET /v1/live/capabilities` | Auth token có quyền; trả `{supported, enabled, profile_limit, max_viewers:1, reason}`. `supported` từ build; `enabled` chỉ khi gate runtime đủ | Bounded request; 401 invalid token, 403 scope/policy, 503 TLS/time/PSRAM chưa sẵn sàng. Không gửi ảnh |
| `POST /v1/live/sessions` | JSON `{session_id, profile:"vga-jpeg"}` khớp signed claim; trả 201 `{session_id, state, expires_at, remaining_ms, stream_port, stream_path}`. Start cùng session trả 200 trạng thái hiện hữu và **không gia hạn** | Bounded control request; 400 schema, 401/403 auth, 409 CAMERA_BUSY/viewer limit, 410 expired/replay, 503 Wi-Fi/PSRAM/camera. Chỉ request đầu hợp lệ kích camera |
| `GET /v1/live/sessions/{session_id}` | Auth cùng session/quyền; trả `{state, reason, expires_at, frames_sent, frames_dropped}`; counters không chứa ảnh/token | Bounded; 404 unknown/phiên đã dọn, 410 token expired, 401/403. Khi stream đang mở endpoint phải trả lời trên listener control riêng; cần xác minh trên board |
| `DELETE /v1/live/sessions/{session_id}` | Auth cùng session/quyền; 202 khi đang STOPPING, 204 khi đã dừng; idempotent | Bounded control request; không free buffer đang SENDING; 404/401/403. App còn phải đóng socket stream |
| `GET /v1/live/sessions/{session_id}/mjpeg` | Auth header, một client; `Content-Type: multipart/x-mixed-replace; boundary=...`, mỗi part `image/jpeg`, length và sequence. Không ghi video Cloud | 200 khi đã sẵn; 401/403/409/410/503 trước khi gửi header. Sau header: close stream khi timeout/revoke/event policy, reason xem status. Frame send có tổng deadline PROVISIONAL; không giữ driver framebuffer |

`profile_limit` ban đầu tối đa VGA/JPEG hiện có, nhịp đề xuất 1 frame/giây (PROVISIONAL); App không được yêu cầu UXGA/đổi camera mode lúc session đang chạy. Các trường request/response, HTTP status và timeout cần được Cloud/App duyệt; không khẳng định server đã hỗ trợ.

## C. Hạn chế API của framework pinned cần giải quyết trước Prompt 15.2

`esp_https_server.h` và thư viện có trong Arduino-ESP32 2.0.17 cài ở máy phát triển. Header `esp_http_server.h` pinned không có `httpd_req_async_handler_begin/complete`; handler MJPEG đồng bộ dài hạn trên **một** HTTPD task có thể làm `GET status`/`DELETE stop` cùng server không được phục vụ. Prompt 15.2A đã triển khai **hai listener HTTPS riêng** (control mặc định 443, stream 8443; control port HTTPD 32768/32769), mỗi listener có task/socket hữu hạn. Compile/link PASS, nhưng đồng thời thực tế, TLS heap và cleanup vẫn cần đo trên board. Nếu không đạt, đề xuất snapshot polling qua HTTPS để người dùng duyệt. Không dùng HTTP plaintext hoặc bỏ Stop/Status. Không gọi `httpd_req_t*` sau lifetime handler. Nguồn: [ESP-IDF v4.4 HTTP server](https://docs.espressif.com/projects/esp-idf/en/v4.4/esp32/api-reference/protocols/esp_http_server.html), [HTTPS server](https://docs.espressif.com/projects/esp-idf/en/v4.4/esp32/api-reference/protocols/esp_https_server.html).

## D. Trình tự App điển hình (đề xuất)

1. DoorGuard đăng nhập Backend, xác minh quyền và lấy capability ký cùng cert pin/device boot ID qua HTTPS Backend.
2. App trên LAN tìm đúng thiết bị đã pair; xác minh cert pin, gửi capability trong header tới `GET capabilities`, `POST sessions`.
3. App mở `GET .../mjpeg` bằng HTTP client hỗ trợ custom Authorization header và multipart parser. Không dùng trình xem ảnh chỉ nhận URL nếu không đặt/giữ được header hoặc pin.
4. Khi rời màn hình/mất mạng: đóng stream socket và gọi `DELETE` nếu còn kết nối; Backend revoke; UI hiển thị trạng thái thật. Không tự reconnect bằng phiên cũ sau reboot/Wi-Fi loss.

## E. Quy tắc ACK và tách biệt Cloud V1.0

Response Start chỉ xác nhận phiên Live local đã được lập, không phải Cloud event/image ACK. MJPEG bytes không tạo `event_id`, không ghi Pending và không phát FCM. Firebase/Supabase event ACK schema V1.0 vẫn áp dụng nguyên trạng cho chụp sự kiện/Remote Capture. `GET status` không được dùng thay heartbeat V1.0 nếu chưa chốt schema với Cloud.
