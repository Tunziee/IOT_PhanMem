# Giới hạn và quyết định chưa chốt khi bàn giao

Các dòng dưới đây là **giới hạn/rủi ro hoặc blocker**, không tự coi là product defect. Trạng thái chuẩn: PROVISIONAL, OPEN, BLOCKED; hai P09 defect vẫn RESOLVED ở mức BUILD/NATIVE/MOCK. Tham số tại `include/config.h` và ledger [DECISIONS.md](../01_Source_Code/docs/DECISIONS.md) là nguồn hiện hành; [RISK_REGISTER.md](../01_Source_Code/docs/RISK_REGISTER.md) chứa phân tích chi tiết.

| Nội dung / liên quan | Ảnh hưởng | Trạng thái | Phối hợp | Điều kiện xác minh | Hướng xử lý đề xuất |
|---|---|---|---|---|---|
| Ledger command 16 slot (P-029/R-48) | Đầy thì từ chối ID mới; flash wear | PROVISIONAL | SW, Cloud/App | NVS board, reboot/power loss, policy retention | Chốt TTL/cleanup an toàn, giữ chống replay. |
| Quarantine `.bad0`…`.bad15` (P-030/R-44) | Hết slot thì ACK local fail closed | PROVISIONAL | SW, HW | Cắt nguồn và FAT rename trên thẻ thật | Chốt retention/cleanup, không xóa marker khi chưa có ACK mới. |
| Pending retention và `.tmp` (D-018/R-33) | Thẻ có thể đầy; dữ liệu điều tra còn lại | PROVISIONAL | SW, HW, Cloud | SD đầy/recovery theo TC_SD_003/004 | Quy trình sao lưu, đối soát rồi mới dọn có duyệt. |
| Marker `.blocked` corruption (R-44) | Replay có thể kẹt hoặc cần xử lý tay | OPEN | SW, HW | Fault injection + SD thật | Thiết kế recovery không phá hủy sau khi chốt chính sách. |
| Cloud-first power-loss window (R-20/O-003) | Event/ảnh trong RAM có thể mất trước ACK/`.ready` | OPEN, Durable Outbox tắt | SW, HW | Đo t0–t3 và cắt nguồn có kiểm soát | Chốt có bật outbox hay chấp nhận rủi ro; chưa tự bật. |
| Cross-cloud duplicate (O-006/R-46) | Firebase và Supabase có thể cùng lưu một ID sau mất ACK | OPEN | Cloud/App, SW | Test mất ACK trên hai ingress thật | Upsert + hợp nhất App/backend theo `event_id`, dedup FCM. |
| DNS/TLS blocking (R-38/R-42) | Network worker/handoff chậm, queue dồn | OPEN | SW, HW, Cloud | Board với DNS/TLS stall, đo thời gian/heap/stack | Chốt timeout/hủy an toàn theo số đo; TLS vẫn xác thực CA. |
| Queue overflow (P-008/P-027/R-49) | Có thể bỏ event/completion; local alarm vẫn ưu tiên | PROVISIONAL | SW, HW | Tải board, queue HWM/counters và TC_PERF_002 | Điều chỉnh kích thước/ưu tiên sau profiling. |
| Heartbeat starvation và SD scan (R-49/R-50) | App thấy offline giả; `pending_count=null` | OPEN | SW, Cloud/App | Board + staging, đo chu kỳ/last_seen | Chốt schema null và ngưỡng offline, giảm tải scan nếu cần. |
| `CloudEndpoint` giữ `const char*` (QC/R-47) | Caller tương lai có thể tạo dangling pointer | BLOCKED trước provisioning | SW, Cloud/App | Review lifetime và test caller với dữ liệu sống đủ lâu | Dùng storage sở hữu/ổn định trước `configureCloud()`; chưa có caller production. |
| GPIO12 buzzer level/strap/driver (P-016) | Phát còi sai, boot lỗi | BLOCKED, `BUZZER_LEVEL_VERIFIED=false` | HW | Đo 5V/GND, logic 3,3V, active level, reset boot | Chỉ HW xác nhận rồi mới cập nhật config và thử còi. |
| GPIO13 MC-38 với SD 1-bit (B-05/P-016) | Nhiễu hoặc xung đột cảm biến/thẻ | BLOCKED | HW | Test đồng thời `DIAG SD` + cửa trên board | Giữ pinout, đo mức và timing; không tự đổi chân. |
| Cloud identity/provisioning (D-016/R-43/R-47) | Consumer fail closed; config/command có thể sai ID | BLOCKED | Cloud/App, SW | 28 mục staging, ID/CA/token/schema được duyệt | Chốt migration local MAC ID→Cloud ID và caller có điều kiện. |
| Chụp ảnh DISARMED (P-004/R-32) và BOOT_OPEN (O-001) | Quyền riêng tư và hành vi cảnh báo | OPEN | Product, HW, Cloud/App | Nhóm duyệt policy + TC_ALM_002/SEN_001 | Giữ không nối camera thật cho hai chính sách này. |
| Remote Capture in-flight (O-007/R-52) | Camera đã vào driver có thể hoàn tất sau Disarm/deadline | OPEN | Product, SW, Cloud/App | Chốt outcome và thử race trên board | Giữ guard trước side effect, không hứa hủy driver giữa chừng. |
| API/FCM/quyền ảnh (D-017/D-019/R-41/R-51) | Mock không đại diện backend/App thật | DRAFT/PROVISIONAL | Cloud/App | Contract staging, ACL, FCM và 49 TC E2E | Duyệt schema, backend bền vững, thử với token quyền tối thiểu. |
| RAM/PSRAM/stack/NVS/UPS thực (R-37/R-45) | Build không chứng minh vận hành liên tục | BLOCKED | HW, SW | Đo board/UPS, stress và reboot | Ghi số đo thật rồi điều chỉnh P-021…P-027. |
| D-008 thứ tự nguồn, P-001…P-031 và phạm vi mở | Có thể đổi khi nhóm chốt yêu cầu | PROVISIONAL/OPEN | Chủ nhiệm dự án | Biên bản duyệt và cập nhật DECISIONS | Không chuyển trạng thái thành APPROVED từ kết quả build. |

**QC-DOC-01:** `docs/DECISIONS.md` đã đánh dấu D-001 lịch sử bị D-015 thay thế; `AGENTS.md` có workspace C: hiện tại. `CLAUDE.md` còn chỉ dẫn D: và phải giữ nguyên theo AGENTS, nên defect tài liệu **OPEN một phần**. Trên máy người nhận, mở thư mục chứa `platformio.ini`; không dùng đường dẫn tuyệt đối cũ.
