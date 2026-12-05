# Giao diện tiếp nhận cho nhóm Cloud & App

**Trạng thái: DRAFT/PROVISIONAL, chưa tích hợp Cloud thật.** Nguồn chi tiết là [API_CONTRACT.md](../01_Source_Code/docs/API_CONTRACT.md) và [CLOUD_INTEGRATION_REQUEST.md](../01_Source_Code/docs/CLOUD_INTEGRATION_REQUEST.md). Các URL dưới đây là đường dẫn **đề xuất** trên ingress HTTPS do nhóm Cloud xây; chúng không phải API Firebase/Supabase có sẵn. Không đưa service account, FCM admin key hoặc Supabase `service_role` vào firmware.

## Luồng dữ liệu và trách nhiệm

1. Sự kiện hợp lệ đi **Firebase ingress → Supabase ingress → microSD Pending**. Dừng ở lớp đầu có ACK đúng `event_id` và lưu bền ảnh (nếu có) cùng metadata. Mất Wi-Fi bỏ qua Cloud; thiếu provisioning không tạo sự kiện Cloud giả để ép SD. Replay Pending giữ nguyên event ID và thời gian sự kiện.
2. **Nhóm Firebase:** ingress ảnh/metadata, desired config, commands, heartbeat, ACK lệnh; Storage/Realtime DB và backend tin cậy phát FCM. Config authority đề xuất là Firebase; khi không lấy được thì firmware giữ last-known-good, báo stale.
3. **Nhóm Supabase:** ingress độc lập với Firebase để nhận ảnh/metadata dự phòng và replay; Storage/PostgreSQL bền vững, trả ACK cùng contract đã chốt. Không ghi đè desired config.
4. **Nhóm App:** DoorGuard đọc lịch sử hai Cloud, hợp nhất theo `event_id`, lấy ảnh từ bucket riêng tư qua quyền người dùng/URL ký có hạn; hiển thị desired và applied config, Online/Offline dựa `last_seen`; tạo lệnh với ID/deadline và hiển thị ACK.

## Sáu API firmware hiện dùng

| Method / path DRAFT | Request firmware | ACK/response cần chốt |
|---|---|---|
| `GET /api/devices/{id}/config` | Bearer token thiết bị | JSON `device_id`, `armed`, `buzzer_enabled`, `buzzer_duration`, `notification_enabled`, `config_version`; version tăng đơn điệu. |
| `POST /api/devices/{id}/heartbeat` | `door_status`, `armed_applied`, `pending_count`, `health`, `config_version_applied`, `config_stale`, `boot_id`, `uptime_ms`, `time_valid`, `timestamp` | HTTP 200 + `received_at` UTC hợp lệ. Backend cập nhật `last_seen`; ngưỡng App 90 s chỉ là đề xuất. |
| `PUT /api/events/{event_id}/image` | `Content-Type: image/jpeg`, cùng ID ở path | `event_id`, `object_path=events/<event_id>.jpg`, `committed=true`, `provider` đúng. |
| `PUT /api/events/{event_id}` | JSON metadata từ `docs/API_CONTRACT.md` mục 7 | `event_id`, `committed=true`, `image_committed=true` khi có ảnh, `provider` đúng. Metadata-only yêu cầu `image_committed=false` theo mock. |
| `GET /api/devices/{id}/commands` | Bearer token; poll Firebase | `commands[]` gồm `command_id`, `device_id`, `type`, `issued_at`, `expires_at`, `payload` rỗng và `server_time` UTC hợp lệ. `server_time` không thay trusted NTP. |
| `POST /api/commands/{id}/ack` | `status=EXECUTED|FAILED|REJECTED`, `error_code` khi có | HTTP 200, body khớp `command_id` và `status`; lặp cùng kết quả phải idempotent. |

Ảnh đi trước metadata. Một ACK ảnh nhưng metadata chưa được xác minh là **partial commit**: retry cùng ID, giữ Pending và không phát FCM trùng. HTTP 2xx chung, 204 không body, hoặc `duplicate` đơn lẻ không đủ để đánh dấu SYNCED. Cùng ID và cùng nội dung phải upsert idempotent; cùng ID khác ảnh đề xuất 409. Khi failover Firebase → Supabase, App/backend cần dedup giữa hai nguồn theo `event_id`; thông báo FCM cũng dedup theo ID. `image_status=ERROR` cho metadata-only cần chốt với backend. Chi tiết field metadata/response và lỗi 401/403/408/429/5xx nằm trong API Contract.

## Config, command, heartbeat và quyền

- Desired config lấy từ Firebase; `ConfigManager` kiểm ID, kiểu, version/range và lưu NVS rồi mới công bố applied version. App phải hiển thị **applied** tách desired; khi lỗi poll, config_stale báo tình trạng.
- `TEST_BUZZER` và `TEST_CAPTURE` chỉ là lệnh thử, cần `command_id` duy nhất, `expires_at` UTC còn hiệu lực (tối đa 60 s trong draft) và trusted NTP. Firmware kiểm trước khi xếp queue, khi lấy queue và ngay trước side effect. Deadline khi camera đã bắt đầu là **O-007 OPEN**; cần chốt outcome với nhóm Cloud/App. Ledger 16 slot không tự evict; reboot ở trạng thái IN_PROGRESS trả FAILED/UNVERIFIED_REBOOT, không chạy lại side effect.
- `TEST_BUZZER` chỉ khi Armed, `buzzer_enabled`, GPIO12 được xác minh. Bản bàn giao giữ `BUZZER_LEVEL_VERIFIED=false`. `TEST_CAPTURE` chỉ khi Armed và identity Cloud khớp; không tạo intrusion/FCM.
- Heartbeat 30 s và offline 90 s là đề xuất; đo tải/rate limit trước khi duyệt. `pending_count=null` hoặc health.sd=false khi SD chưa quét xong; camera health null khi chưa kiểm chứng.
- FCM chạy ở backend sau event commit, theo snapshot `armed`/`notification_enabled`; bucket ảnh riêng tư, cấp quyền App ở backend. Quyền lệnh/chụp khi Disarmed (P-004/O-007) chưa duyệt.

## Patch point firmware sau khi có hợp đồng đã duyệt

`NetworkRuntime::configureCloud()` nhận `CloudEndpoint` cho Firebase/Supabase. Hiện **không có caller production**; `NetworkRuntime::ready()` false nên consumer fail closed. Nhóm Cloud & App cần cung cấp staging host/đường dẫn, CA PEM từng ingress, token thiết bị, Cloud `device_id` và chính sách ánh xạ với ID cục bộ MAC-derived `SD-...`. `EventIdGenerator` và `ConfigManager` đang dùng local ID; **không** chỉ điền `SECRET_DEVICE_ID` rồi gọi configureCloud, vì có thể làm lệch prefix event và identity config. Chốt migration/ID trước, bảo đảm storage lifetime của host/token/CA/ID vượt mọi request, rồi viết caller có điều kiện và regression mới. Không hardcode ID hoặc đổi event ID cũ. TLS phải xác thực CA; không `setInsecure()`.

Nếu endpoint/CA/token/ID thiếu, sai hoặc không khớp, giữ `ready=false`, không phát request Cloud; báo trạng thái cấu hình qua log an toàn, không in token. Mọi schema khác bản nháp cần cập nhật API Contract và adapter, Mock, test trước khi nạp board. Nhóm phần mềm chỉ hỗ trợ patch sau khi các quyết định đã được chốt; Prompt 13 chưa kết nối Cloud thật.

## 28 mục cần Cloud & App bàn giao

Theo [phiếu yêu cầu](../01_Source_Code/docs/CLOUD_INTEGRATION_REQUEST.md), hiện chưa nhận/duyệt: (1) Firebase staging ingress; (2) Supabase staging ingress độc lập; (3) tách staging/production; (4) CA PEM từng ingress; (5) xác thực; (6) Cloud device ID; (7) token riêng thiết bị; (8) mã lỗi token; (9) sáu endpoint/method; (10) JSON schema; (11) response schema; (12) event ID/upsert; (13) thứ tự ảnh/metadata; (14) kích thước/rate limit; (15) config version; (16) config authority; (17) command ID/type; (18) command expiry; (19) command ACK/error code; (20) heartbeat; (21) ngưỡng offline; (22) poll interval; (23) FCM; (24) chống push trùng; (25) hợp nhất lịch sử hai Cloud; (26) quyền ảnh; (27) storage quota; (28) chi phí dịch vụ. Đánh dấu từng mục trong phiếu trước khi triển khai production caller.
