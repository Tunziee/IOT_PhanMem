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
| `POST /api/commands/{id}/ack` | `EXECUTED` / `FAILED` + mã lỗi | 2xx |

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

## 5. Cần nhóm Cloud & App cung cấp / chốt
URL staging/production; cơ chế token thiết bị; Root CA; schema thật; giới hạn kích thước ảnh; authority cấu hình khi có hai Cloud; chống FCM trùng; App đọc hợp nhất hai nguồn theo `event_id`; ngưỡng offline của heartbeat; thời hạn lệnh. Xem `docs/requirements/REQUIREMENTS.md` mục 9.
