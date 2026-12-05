# CLOUD INTEGRATION REQUEST — gửi nhóm Cloud & App

Nhóm phần mềm firmware cần các thông tin dưới đây để tích hợp thiết bị với Firebase (kênh chính) và Supabase (kênh dự phòng). Hiện firmware chỉ được kiểm thử với **Mock Cloud cục bộ** (`tools/mock_cloud/`); hợp đồng đề xuất ở `docs/API_CONTRACT.md` (bản nháp, có thể điều chỉnh theo hệ thống thật).

> **Bảo mật — vui lòng KHÔNG gửi:** Firebase service account, FCM server/admin key, Supabase `service_role` key hay bất kỳ khóa quản trị nào. Không gửi bí mật qua chat nhóm hay commit vào repo. Thiết bị chỉ cần **token riêng theo thiết bị** với quyền tối thiểu; bí mật thiết bị được nạp cục bộ vào `include/secrets.h` (không commit).

## 1. Môi trường và kết nối
| # | Thông tin | Ghi chú | Trạng thái |
|---|---|---|---|
| 1 | Firebase ingress URL (staging) | HTTPS; backend/Cloud Function hoặc adapter | CHƯA CÓ |
| 2 | Supabase ingress URL (staging) | Phải **độc lập** Firebase (sự cố Firebase không chặn Supabase) | CHƯA CÓ |
| 3 | Môi trường staging tách biệt production | Dữ liệu thử không lẫn dữ liệu thật | CHƯA CÓ |
| 4 | Root CA (PEM) cho từng ingress | Firmware xác minh chứng chỉ; không dùng `setInsecure()` | CHƯA CÓ |

## 2. Xác thực thiết bị
| # | Thông tin | Ghi chú | Trạng thái |
|---|---|---|---|
| 5 | Phương thức xác thực | Đề xuất: `Authorization: Bearer <device_token>` | CHƯA CHỐT |
| 6 | Device ID | Đề xuất định dạng `SD001` | CHƯA CHỐT |
| 7 | Device token (staging) | Riêng từng thiết bị, quyền tối thiểu, có thể thu hồi; thời hạn và cách gia hạn | CHƯA CÓ |
| 8 | Mã lỗi khi token hết hạn / sai quyền | Đề xuất 401 `token_expired` / 403 | CHƯA CHỐT |

## 3. Hợp đồng API
| # | Thông tin | Đề xuất hiện tại (API_CONTRACT.md) | Trạng thái |
|---|---|---|---|
| 9 | API Contract (endpoint, method) | 6 endpoint: config, heartbeat, image, event, commands, ack | CHƯA XÁC NHẬN |
| 10 | JSON Schema: config, event, heartbeat, command, ACK | Xem API_CONTRACT mục 4 và `tools/mock_cloud/fixtures/` | CHƯA CÓ |
| 11 | HTTP Response Schema | Ảnh: `{event_id, object_path, committed}`; event: `{event_id, committed, image_committed, created}` | CHƯA XÁC NHẬN |
| 12 | Event ID và quy tắc upsert | `event_id` = `device_id` + UUID; PUT idempotent; cùng ID khác ảnh → 409 | CHƯA XÁC NHẬN |
| 13 | Thứ tự ảnh/metadata | Metadata `image_status=OK` chỉ nhận khi ảnh đã lưu; `ERROR` chỉ metadata | CHƯA XÁC NHẬN |
| 14 | Giới hạn kích thước ảnh, rate limit, `Retry-After` | Mock: 512 KB; 429 có `Retry-After` | CHƯA CÓ |
| 15 | Config Version | Số nguyên tăng đơn điệu; thiết bị từ chối version cũ | CHƯA XÁC NHẬN |
| 16 | Nguồn cấu hình chính (authority) | Đề xuất: **Firebase**; Supabase không ghi đè (DECISIONS P-014) | CHƯA XÁC NHẬN |
| 17 | Command ID, loại lệnh | `TEST_BUZZER`, `TEST_CAPTURE`; `command_id` duy nhất | CHƯA XÁC NHẬN |
| 18 | Command Expiry | Đề xuất tối đa 60 s (`expires_at` UTC); `server_time` không thay trusted NTP thiết bị; xin xác nhận hiệu lực đến lúc bắt đầu side effect hay hoàn tất, và outcome khi camera đã bắt đầu | CHƯA XÁC NHẬN |
| 19 | Command ACK | `EXECUTED` / `FAILED` / `REJECTED` + `error_code`; ACK lặp idempotent; xin xác nhận `EXPIRED`, `CLOCK_INVALID`, `POLICY_BLOCKED`, `WRONG_DEVICE`, `INVALID_COMMAND` | CHƯA XÁC NHẬN |
| 20 | Heartbeat | Chu kỳ đề xuất 30 s; trường `door_status`, `armed_applied`, `config_version_applied`, `pending_count`, `health`; backend ghi `last_seen` | CHƯA XÁC NHẬN |
| 21 | Ngưỡng offline App | Đề xuất 90 s | CHƯA XÁC NHẬN |
| 22 | Tần suất poll config/command | Đề xuất 5 s / 3 s — **xin đánh giá chi phí/hạn mức**; có thể thay bằng cơ chế khác do nhóm Cloud chọn (ngoài MQTT) | CHƯA XÁC NHẬN |

## 4. Thông báo, lịch sử, quyền truy cập
| # | Thông tin | Ghi chú | Trạng thái |
|---|---|---|---|
| 23 | FCM | Backend tin cậy gửi theo `armed` + `notification_enabled` trong snapshot sự kiện; firmware không giữ khóa FCM | CHƯA CÓ |
| 24 | Chống thông báo trùng | Cùng `event_id` không gửi FCM 2 lần (retry/mất ACK); lưu trạng thái thông báo riêng | CHƯA CÓ |
| 25 | Hợp nhất lịch sử hai Cloud | App đọc cả Firebase và Supabase, hợp nhất theo `event_id` (không chỉ fallback khi GET lỗi) | CHƯA CÓ |
| 26 | Quyền truy cập ảnh | Bucket riêng tư; App truy cập qua quyền người dùng/URL ký có hạn | CHƯA CÓ |
| 27 | Storage quota | Dung lượng, số object, chính sách xóa/lưu trữ | CHƯA CÓ |
| 28 | Chi phí dịch vụ | Gói Firebase (Storage/Functions) và Supabase hiện hành; có cần billing không | CHƯA CÓ |

## 5. Phản hồi mong muốn
Vui lòng điền cột "Trạng thái" hoặc gửi tài liệu API thật. Khi khác đề xuất, firmware sẽ viết adapter tương thích và ghi khác biệt vào `docs/API_CONTRACT.md`.
