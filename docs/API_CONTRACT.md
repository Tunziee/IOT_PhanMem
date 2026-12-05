# API CONTRACT — Thiết bị ↔ Cloud (BẢN NHÁP)

Trạng thái: **DRAFT — chưa thống nhất với nhóm Cloud & App.** Endpoint dưới đây là giao diện tự thiết kế (docx mục 9.2), **không** phải API có sẵn của Firebase/Supabase. Nhóm Cloud & App cung cấp URL, xác thực, schema thật; firmware sẽ viết adapter nếu khác.

## 1. Kênh
| Lớp | Đích | Thành phần | Ghi chú |
|---|---|---|---|
| 1 (chính) | Firebase | Storage (JPEG) + Realtime DB (log, cấu hình); backend gửi FCM | qua ingress đã xác thực |
| 2 (dự phòng) | Supabase | Storage + PostgreSQL | ingress **độc lập** Firebase |
| 3 (ngoại tuyến) | microSD | `/pending/<id>.jpg/.json/.ready` | đồng bộ lại khi có mạng |

Giao thức: HTTPS REST qua Wi-Fi 2.4 GHz. Xác thực TLS bằng trust anchor do nhóm Cloud cung cấp. Token riêng theo thiết bị, quyền tối thiểu.

## 2. Endpoint đề xuất (docx 9.2)
| Method / endpoint | Đầu vào | Kết quả mong đợi |
|---|---|---|
| `GET /api/devices/{id}/config` | Token thiết bị | JSON cấu hình + `config_version` |
| `POST /api/devices/{id}/heartbeat` | `door_status`, `armed_applied`, `pending_count`, `health` | 2xx |
| `PUT /api/events/{event_id}/image` | `Content-Type: image/jpeg` | `object_path` hoặc lỗi |
| `PUT /api/events/{event_id}` | JSON metadata | Upsert theo `event_id`; trả xác nhận |
| `GET /api/devices/{id}/commands` | — | Lệnh chưa thực hiện: `command_id`, `type`, `expires_at` |
| `POST /api/commands/{id}/ack` | `EXECUTED` / `FAILED` / `REJECTED` + mã lỗi | HTTP 200 và body khớp ID/status (draft) |

## 3. Quy ước HTTP (docx 9.3)
| Kết quả | Xử lý |
|---|---|
| 2xx | Thành công **chỉ khi** đúng hợp đồng, xác nhận đúng `event_id` và lưu bền |
| 401/403 | Lỗi xác thực/quyền; không retry vô hạn; báo lỗi, lưu dự phòng |
| 408/429/5xx, timeout | Tạm thời: chuyển dự phòng hoặc backoff |
| 4xx khác | Kiểm tra schema/kích thước/đường dẫn; ghi lỗi, tránh vòng lặp |

## 4. Dữ liệu minh họa (docx 10.1–10.2 — không phải dữ liệu thực nghiệm)
```json
{ "device_id": "SD001", "armed": true, "buzzer_enabled": true,
  "buzzer_duration": 30, "notification_enabled": true, "config_version": 1 }
```
```json
{ "event_id": "SD001-000001", "device_id": "SD001", "event_type": "DOOR_OPEN",
  "door_status": "OPEN", "timestamp": "2026-12-01T00:00:00+07:00", "time_valid": true,
  "armed": true, "buzzer": true, "image_status": "OK", "image_path": "events/SD001-000001.jpg",
  "storage_provider": "firebase", "sync_status": "SYNCED" }
```
- `event_id` thật: `device_id` + UUID ngẫu nhiên hoặc bộ đếm bền vững (chống trùng sau reboot).
- Chưa đồng bộ NTP: `timestamp=null`, `time_valid=false`, kèm `boot_id`, `uptime_ms`. `received_at` của backend là trường riêng.
- Thời gian lưu UTC; App hiển thị theo múi giờ.

## 5. Chi tiết đề xuất bổ sung ở PRE-01 (PROVISIONAL — Mock Cloud đang dùng đúng các quy ước này)

**Xác thực:** `Authorization: Bearer <device_token>`. 401 `missing_token` / `invalid_token` / `token_expired`; 403 khi token thuộc thiết bị khác.

**Phản hồi xác nhận (ACK) — firmware chỉ coi là thành công khi đủ trường và đúng `event_id`:**
```json
// PUT /api/events/{event_id}/image  → 200
{ "event_id": "SD001-<uuid>", "object_path": "events/SD001-<uuid>.jpg", "committed": true, "duplicate": false, "provider": "firebase" }
// PUT /api/events/{event_id}        → 200
{ "event_id": "SD001-<uuid>", "committed": true, "image_committed": true, "created": true, "provider": "firebase" }
```
- `event_id` có tiền tố `<device_id>-`. Upsert idempotent: gửi lại cùng nội dung → 200 (`duplicate`/`created=false`); cùng ID khác ảnh → 409.
- Metadata `image_status=OK` chỉ nhận khi ảnh đã lưu (nếu không → 409 `image_missing`); `image_status=ERROR` chỉ metadata.
- `time_valid=false` ⇒ `timestamp=null`; `time_valid=true` ⇒ `timestamp` UTC.
- 429 kèm `Retry-After` (giây). Kích thước ảnh tối đa: chờ Cloud (mock 512 KB) → 413.

**Heartbeat (POST):** bắt buộc `door_status`, `armed_applied`, `pending_count`; đề xuất thêm `config_version_applied`, `config_stale` (bool), `health` {camera, sd, wifi}, `boot_id`, `uptime_ms`. Phản hồi: `received_at`.

**Commands (GET):** `{"commands": [{command_id, device_id, type, issued_at, expires_at}], "server_time": "..."}`. `server_time` chỉ được kiểm là UTC hợp lệ trong response draft; **không thay thế trusted NTP của thiết bị** khi xác thực hoặc thực thi command. Khi NTP chưa đáng tin cậy, firmware từ chối lệnh và không tạo side effect. Nhóm Cloud/App cần xác nhận trường này, chính sách đồng hồ và mã lỗi.

**ACK lệnh (POST):** `{"status": "EXECUTED"|"FAILED"|"REJECTED", "error_code": "..."}`. ACK lặp cùng trạng thái → 200 `duplicate: true`; khác trạng thái → 409.

**Nguồn cấu hình (P-014):** Firebase là nguồn chính; Supabase không ghi đè. Không truy cập được nguồn chính → dùng cấu hình hợp lệ gần nhất trong NVS, báo `config_stale=true` qua heartbeat; `config_version` tăng đơn điệu, từ chối version cũ.

## 6. Cần nhóm Cloud & App cung cấp / chốt
Danh sách chi tiết: `docs/CLOUD_INTEGRATION_REQUEST.md`.

## 7. Adapter firmware Prompt 06 — quy ước PROVISIONAL

`FirebaseService` và `SupabaseService` gọi ingress REST theo bảng mục 2 qua `HttpsTransport`; không gọi trực tiếp Firebase/Supabase SDK. Cả hai dùng cùng schema nháp nhưng được khởi tạo với host, CA, token và `device_id` riêng từ provisioning tin cậy. Chưa có các giá trị production nên firmware chưa phát request Cloud. `event_id` phải có tiền tố `<device_id>-`; ID cục bộ MAC-derived (D-016) không tự được coi là Cloud ID.

Metadata JSON hiện phát ra các trường: `event_id`, `device_id`, `boot_id`, `event_type`, `door_status`, `time_valid`, `timestamp`, `uptime_ms`, `observed_ms`, `confirmed_ms`, `armed`, `buzzer`, `buzzer_requested`, `capture_requested`, `notify_requested`, `buzzer_enabled`, `buzzer_duration_sec`, `notification_enabled`, `config_version`, `image_status`, `image_path`, `storage_provider`, `sync_status`. `storage_provider` trong request là đích gửi; `sync_status=NEW` không phải ACK. `timestamp=null` khi `time_valid=false`; không thay giờ event bằng giờ upload. Các trường bổ sung ngoài ví dụ mục 4 là **PROVISIONAL**, cần nhóm Cloud/App xác nhận hoặc điều chỉnh.

Với `image_status=OK`, adapter gửi JPEG trước, chỉ gửi metadata sau khi image ACK đúng `event_id`, `provider`, `committed=true`, `object_path=events/<event_id>.jpg`. Metadata ACK phải đúng `event_id`, `provider`, `committed=true`, `image_committed=true`. Với `image_status=ERROR`, gửi metadata-only và yêu cầu `image_committed=false`; đây là quy ước mock, chưa xác nhận backend thật. HTTP 2xx, 204 không body, 409 và `duplicate` đơn lẻ đều không đủ để kết luận đã đồng bộ. Ảnh ACK thành công nhưng metadata không được xác minh là `PartialImage`; retry giữ nguyên `event_id`.

Kiểm thử localhost dùng `tools/cloud_adapter_integration/` với socket plaintext test-only, không nằm trong firmware ESP32. Bằng chứng MOCK không xác nhận TLS hay độ bền lưu trữ Cloud thật.

## 8. SyncManager/Pending Prompt 07 — PROVISIONAL

Sự kiện mới có Cloud provisioning hợp lệ: Firebase trước; chỉ khi chưa có ACK đầy đủ và lỗi không thuộc payload/schema xác định mới thử Supabase cùng `event_id`, JPEG và timestamp. Lớp Cloud commit đầy đủ thì dừng. Mất Wi-Fi hoặc hai Cloud chưa commit → lưu `Pending` bằng `.jpg.tmp/.json.tmp`→final→`.ready`; chỉ báo PENDING sau `.ready` hợp lệ. Cấu hình Cloud thiếu/sai hoặc ID không khớp → suy giảm, không chụp và không tạo lỗi Cloud giả để ép SD. `time_valid=false` không gửi HTTPS; bản Pending giữ timestamp null.

Pending JSON dùng các trường metadata mục 7, nhưng `storage_provider=sdcard`, `sync_status=PENDING`, `image_path=/pending/<event_id>.jpg` khi có ảnh và thêm hai cờ chẩn đoán `prior_cloud_partial`, `prior_cloud_unverified` (PROVISIONAL, **chỉ lưu cục bộ**). Replay parse lại event, không dùng lại JSON local để PUT lên Cloud; Cloud Adapter tạo metadata mới đúng provider. Không tạo event_id/timestamp mới.

Sau Cloud ACK đủ cả ảnh (nếu yêu cầu) và metadata, firmware ghi `/pending/<id>.ack.tmp` chứa `SYNCED1F` hoặc `SYNCED1S`, đọc kiểm tra, rename thành `.ack` và đọc lại. Marker `.ack` hỏng hoặc `.ack.tmp` cũ được giữ dưới `.bad0`…`.bad15` trước khi ghi marker mới **chỉ sau ACK Cloud mới hợp lệ**; hết slot hoặc rename/read/write lỗi thì fail-closed. Marker hợp lệ cho provider khác là xung đột, không bị ghi đè. File `.ready`, JPEG, JSON vẫn được giữ; không xóa/move khi cleanup chưa duyệt. Lỗi schema/payload xác định trên replay ghi `.blocked` với `BLOCK1`, giữ Pending cho điều tra. Không coi marker dở/hỏng là ACK. Cơ chế này mới kiểm bằng fake filesystem; FAT rename và mất điện SD thật chưa được xác minh. Giới hạn 16 slot chẩn đoán và chính sách D-018 vẫn PROVISIONAL. Không bật Durable Outbox.

## 9. Remote Control Prompt 08 — PROVISIONAL

Firmware chỉ lấy desired config và commands từ Firebase ingress theo P-014. GET /api/devices/{id}/config phải trả đúng JSON 6 trường hiện có; network task chuyển body tối đa 255 byte sang control loop. ConfigManager kiểm device_id, kiểu, version, range và ghi NVS trước khi công bố applied version. Khi poll lỗi, giữ last-known-good và heartbeat đặt config_stale=true. Supabase không ghi đè desired config. Chưa có provisioning production nên firmware hiện không phát các request này.

GET /api/devices/{id}/commands phải có commands[] và server_time UTC hợp lệ. Mỗi lệnh chỉ nhận command_id, device_id, type (TEST_BUZZER hoặc TEST_CAPTURE), issued_at, expires_at; payload nếu có phải là object rỗng theo draft. Lệnh phải có NTP thiết bị hợp lệ, ID/thiết bị khớp, chưa hết hạn và thời hạn tối đa 60 giây. `CommandDeadline` đi qua control và remote capture queue; UTC và giới hạn monotonic được kiểm trước enqueue, khi dequeue và ngay trước side effect. UTC invalid/rollback, expiry hoặc policy/identity không còn phù hợp → không bật còi/chụp ảnh; kết quả REJECTED với mã `EXPIRED`, `CLOCK_INVALID`, `WRONG_DEVICE`, `POLICY_BLOCKED` hoặc `INVALID_COMMAND` theo đường lỗi. Các mã mới là **PROVISIONAL** và phải được nhóm Cloud/App xác nhận với API production. Camera đã vào driver trước deadline không bị hủy cưỡng bức; outcome của trường hợp hoàn tất sau deadline/Disarm vẫn O-007 OPEN. Reboot với ledger IN_PROGRESS trả FAILED/UNVERIFIED_REBOOT, không tự chạy lại side effect. Ledger 16 ID không tự evict; đầy thì từ chối lệnh mới.

Khi control loop/capture worker trả kết quả, network task gửi POST /api/commands/{id}/ack với status=EXECUTED|FAILED|REJECTED và error_code nếu có. Chỉ xem ACK thành công khi HTTP 200 và body khớp command_id + status; mất ACK sẽ gửi lại cùng kết quả, không thực thi lần hai. TEST_BUZZER tạm chỉ khi ARMED và GPIO12 đã xác minh, 1 giây. TEST_CAPTURE tạo event TEST_CAPTURE, không tạo intrusion/FCM; chỉ khi ARMED và ID Cloud khớp. Chính sách DISARMED/permission chi tiết là O-007 OPEN.

Heartbeat 30 giây gửi applied snapshot từ control loop: device_id, boot_id, uptime_ms, door_status, armed_applied, config_version_applied, config_stale, pending_count, time_valid, timestamp và health. camera=null nếu chưa xác minh; pending_count=null và health.sd=false nếu scan SD không hoàn tất. Chỉ xem request được backend xác nhận khi HTTP 200 kèm received_at UTC hợp lệ. Điều này không tự chứng minh Mobile App hiển thị Online; ngưỡng 90 giây do backend/App áp dụng. Mock localhost là bằng chứng MOCK, không phải API production đã duyệt.
