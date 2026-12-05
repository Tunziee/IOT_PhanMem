# State machine Live Camera V1.1 (DRAFT)

> **Cập nhật trạng thái 15.2:** Prompt 15.2: `StreamSessionManager` pure logic đã có các trạng thái dưới đây, UTC rollback/expiry, JTI ledger 16 slot; chưa được nối vào HTTP/Wi-Fi/Cloud nên không phải state runtime trên board.

Một `StreamSessionManager` điều khiển tối đa một phiên đang hoạt động. State và reason là dữ liệu trạng thái, **không** là bằng chứng camera đang chạy trên board. ID phiên chỉ là định danh; capability ở HTTP Authorization header, không nằm trong URL/log.

```mermaid
stateDiagram-v2
  [*] --> DISABLED: boot / chưa provision quyền, TLS, time, PSRAM
  DISABLED --> IDLE: mọi gate được xác minh
  IDLE --> AUTHENTICATING: POST Start có capability
  AUTHENTICATING --> IDLE: 401/403/expired/replay
  AUTHENTICATING --> STARTING: token + policy hợp lệ
  STARTING --> STREAMING: TLS client và buffer sẵn sàng
  STARTING --> ERROR: init/resource failure
  STREAMING --> PAUSED_FOR_EVENT: event/remote priority
  PAUSED_FOR_EVENT --> STREAMING: queue ưu tiên đã xử lý, phiên còn hạn
  STREAMING --> STOPPING: Stop/expiry/revoke/disconnect/Wi-Fi loss/Disarm
  PAUSED_FOR_EVENT --> STOPPING: Stop/expiry/revoke/disconnect/Wi-Fi loss/Disarm
  STARTING --> STOPPING: Stop/expiry/Wi-Fi loss
  ERROR --> STOPPING: thu hồi tài nguyên
  STOPPING --> IDLE: socket + slot đã giải phóng, gate còn đủ
  STOPPING --> DISABLED: gate mất
  IDLE --> DISABLED: gate mất
  DISABLED --> [*]: reboot
```

## Quy tắc chuyển trạng thái

| Trigger | Quyết định/response | An toàn tài nguyên |
|---|---|---|
| Start hợp lệ từ IDLE | AUTHENTICATING → STARTING → STREAMING; trả `session_id`, expiry, giới hạn đã chấp nhận | Preallocate slot copy, đăng ký một client; chưa lấy camera frame trước authorization |
| Start trùng cùng token/session khi đang STARTING/STREAMING | Trả trạng thái hiện tại, không tạo session/frame thứ hai | Idempotent; không kéo dài expiry |
| Start từ client khác | `409 CAMERA_BUSY` hoặc `429 VIEWER_LIMIT` | Không thay thế session đang chạy |
| Stop được ủy quyền | STOPPING, không nhận frame mới; trả 202/204 tùy đã đóng | Đóng socket/đợi send hữu hạn, giải phóng bản sao sau khi send kết thúc; không cưỡng chế free frame driver |
| Session hết hạn | STOPPING trước frame kế; stream hiện tại bị đóng | Kiểm cả trusted UTC và `millis()` unsigned elapsed; rollback/time invalid không gia hạn |
| Client disconnect/slow send | STOPPING với `CLIENT_DISCONNECTED`/`SEND_TIMEOUT` | Server giải phóng slot; worker không chờ socket |
| Wi-Fi mất/reconnect | STOPPING → DISABLED; reconnect chỉ về IDLE sau gate/auth mới | Không tự nối lại phiên, token cũ không được nối tiếp |
| Camera init/capture failure | ERROR; đóng phiên hoặc trở về IDLE sau cleanup theo loại lỗi | Không gửi JPEG giả, không giữ frame; đếm lỗi không chứa ảnh |
| Thiếu PSRAM/buffer/heap | DISABLED hoặc STARTING → ERROR, trả 503 | Event/còi/door vẫn hoạt động; không cấp phát Live bằng cách chiếm RAM an ninh |
| Event mở cửa | STREAMING → PAUSED_FOR_EVENT ngay khi event được enqueue/attempted; stop cấp credit Live | Frame driver đã vào capture hoàn tất rồi reset; worker xử lý event trước Live kế tiếp. Không tuyên bố preempt bên trong driver hoặc handoff V1 |
| Remote Capture hợp lệ | PAUSED_FOR_EVENT sau event queue; remote deadline V1 được kiểm lại | Event > remote > live; không thay đổi O-007 hay quyền TEST_CAPTURE hiện có |
| Disarm | Mặc định STOPPING/DISABLED cho Live; mã 403 cho Start mới | LIVE-O01 còn OPEN; không kết luận P-004 hoặc cấp quyền Disarmed |
| Reboot | RAM session mất, DISABLED tại boot | Không tự bật camera/stream; token phải ràng buộc `boot_id`, không replay phiên cũ |
| Backend revoke hoặc proof quá cũ | STOPPING → DISABLED/IDLE theo gate | Tối đa delay bằng freshness policy PROVISIONAL; nếu không có kênh revoke đáng tin cậy thì không bật production |

## Bất biến cần test ở Prompt 15.2

1. `active_client_count ∈ {0,1}`; một phiên có một `session_id`/`jti`, không gia hạn khi Start trùng.
2. `STREAMING` chỉ khi authorization, trusted time, Wi-Fi LAN, TLS cert, PSRAM và policy cùng hợp lệ. Mất một gate → không cấp frame mới.
3. Event queue có quyền ưu tiên ở ranh giới frame. Live không làm thay đổi `EventRecord`, Firebase → Supabase → microSD hay Remote Capture deadline.
4. Chỉ capture worker sở hữu `CameraFrame`; frame được reset đúng một lần trước khi HTTPS task thấy bản sao. Không dùng pointer driver sau reset.
5. Chỉ HTTPS task sở hữu socket và slot lúc SENDING; Stop/revoke chỉ đánh dấu rồi đóng có trật tự, không free memory đang được task khác đọc.
6. Lỗi sau khi đã gửi header multipart không thể đổi thành JSON error cùng response; đóng stream và phản ánh reason tại status endpoint/log tối giản.
