# Prompt 12.1 — Rủi ro và giới hạn còn lại

Các mục dưới đây **không** được ghi thành defect mới vì chưa có Expected/Actual vi phạm được xác nhận ở môi trường yêu cầu.

| Mục | Phân loại | Bằng chứng hiện tại | Điều kiện xác minh / quyết định |
|---|---|---|---|
| Ledger NVS 16 slot, R-48/P-029 | Giới hạn thiết kế | Native từ chối ID thứ 17 có kiểm soát; chưa đo NVS wear | Chốt TTL/eviction/retention, thử reboot và NVS thật. |
| Quarantine ACK 16 slot, R-44/P-030 | Giới hạn thiết kế/rủi ro dữ liệu | QC fake FS hết slot trả `NoSpace`, giữ payload | D-018/P-030 retention, SD/FAT full và power loss thật. |
| Marker `.blocked` hỏng | Rủi ro recovery | Source fail closed; chưa có kịch bản repair production | Fault injection và chính sách xử lý marker hỏng. |
| Cloud-first power-loss, R-20/O-003 | Rủi ro mất event chưa bền | Không bật Durable Outbox; Cloud ACK hoặc Pending mới là trạng thái bền | Thử mất nguồn; nhóm quyết định có đổi chính sách hay không. |
| Cross-cloud duplicate, O-006 | Rủi ro tích hợp | Mock dùng cùng `event_id`; không có backend/App thật | Upsert/FCM dedup/hợp nhất lịch sử trên hai Cloud. |
| `CloudEndpoint` raw pointer | Rủi ro lifetime tương lai | Không có caller `configureCloud()` production | Khi provisioning, bảo đảm ownership của host/token/CA và kiểm lifetime. |
| DNS/TLS blocking, `portMAX_DELAY` | Rủi ro runtime | Source có chờ network/capture; build không đo scheduler | Board FreeRTOS stress, timeout thực, watchdog, high-water. |
| Event/remote completion queue overflow | Rủi ro tải | Queue hữu hạn và log/counter; chưa stress thiết bị | Burst event, command + upload + pending replay trên board. |
| Heartbeat starvation | Rủi ro lịch trình | Control tick ưu tiên command/config; chưa đo chu kỳ thực | Slow Cloud và nhiều event; đo heartbeat/command latency. |
| Camera đang chạy khi Disarmed/deadline qua, R-52/O-007 | Rủi ro quyền và outcome | Guard trước driver; không hủy tức thời driver đã vào | Nhóm chốt O-007, thử FreeRTOS/camera thật và chính sách ảnh. |

Nguồn: `docs/RISK_REGISTER.md`, `docs/DECISIONS.md`, `docs/testing/qc/QC_DEFECT_LIST.md`, source và log Prompt 12. Không tự phê duyệt tham số PROVISIONAL/OPEN.
