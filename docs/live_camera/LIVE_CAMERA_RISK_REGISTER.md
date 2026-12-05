# Risk register Live Camera V1.1 — thiết kế, chưa có số đo

> **Cập nhật trạng thái 15.2:** Prompt 15.2: proof build và Native giảm bất định về API/logic nhưng **không đóng** L-R01–L-R16; mọi rủi ro tài nguyên/TLS/latency cần board và tích hợp.

Mức H/M ở đây là **đánh giá ảnh hưởng giả định**, không phải defect đã tái hiện. Rủi ro V1.0 R-42/R-49/R-52 vẫn mở; xem `docs/RISK_REGISTER.md`. Mọi test nêu dưới đây đang NOT RUN.

| ID | Rủi ro, điều kiện xuất hiện | Ảnh hưởng | Giảm thiểu dự kiến | Kiểm chứng cần có |
|---|---|---|---|---|
| L-R01 | Hai task gọi camera/đổi mode cùng lúc | H: driver state/frame hỏng | `EventRuntime` là owner duy nhất; không tạo Camera thứ hai; event > remote > live | TC_LIVE_015, 019, 020 |
| L-R02 | Framebuffer driver bị giữ bởi socket hoặc double free/use-after-free | H: event chậm/crash | Copy JPEG vào slot PSRAM, reset RAII trước send; state ownership rõ, fault injection | TC_LIVE_015, 016 |
| L-R03 | PSRAM thiếu hoặc slot copy quá lớn | H: init lỗi/event capture lỗi | Preallocate trước Start, ngưỡng headroom đo thật, no PSRAM/alloc fail thì Live DISABLED | TC_LIVE_017, 018 |
| L-R04 | Cấp phát/free theo frame gây fragmentation | M/H: suy giảm dài hạn | Một buffer cố định, không realloc per frame; đo min-free/fragmentation qua nhiều phiên | TC_LIVE_025, 026 |
| L-R05 | CPU/JPEG/TLS saturate | H: sensor/heartbeat/watchdog trễ | Giới hạn cadence, một viewer, ưu tiên event; đo control loop và CPU/stack | TC_LIVE_021, 023, 024, 026 |
| L-R06 | TLS socket/chunk send chặn hoặc client chậm | H: Stop/status không phản hồi, frame giữ lâu | Hai execution context control/stream hoặc async đã chứng minh; tổng send deadline, drop/close client | TC_LIVE_013, 030 |
| L-R07 | NetworkRuntime outbound bị đói bởi inbound stream | H: Cloud ACK/replay/heartbeat trễ | Task inbound riêng, không giữ mutex qua TLS, đo heartbeat/replay jitter; fail closed nếu vượt ngưỡng | TC_LIVE_019, 022, 023 |
| L-R08 | Event đến khi Live frame trong driver hoặc V1 handoff chờ mạng | H: ảnh sự kiện trễ/mất event queue | Pause credit ngay, phục vụ event trước Live ở ranh giới; đo driver và handoff; không hứa preempt | TC_LIVE_019, 020, 024 |
| L-R09 | Wi-Fi đổi IP/mất kết nối giữa phiên | M: stream treo/replay phiên cũ | Đóng phiên, không auto-resume, capability mới sau reconnect | TC_LIVE_011, 028 |
| L-R10 | Watchdog/brownout do tải HTTPS+camera+SD | H: reboot/mất dữ liệu | Không tắt watchdog/brownout; đo nguồn/UPS/heap/stack/nhiệt độ trên board | TC_LIVE_021, 022, 026 |
| L-R11 | Client không quyền xem hoặc token lộ qua URL/log | H: lộ ảnh | TLS pin, header auth, không URL token/log ảnh, no-store, ACL Backend | TC_LIVE_005, 029, 031 |
| L-R12 | Replay capability sau Stop/reboot hoặc clock rollback | H: xem trái phép | jti một lần, bind boot ID, trusted UTC+monotonic cap; không dùng untrusted server_time | TC_LIVE_007, 008, 028 |
| L-R13 | Backend revoke không tới thiết bị khi Cloud mất | H: tiếp tục xem sau mất quyền | Proof freshness hữu hạn; stale → STOPPING; chốt độ trễ với Cloud/App | TC_LIVE_009, 011 |
| L-R14 | Cert/key server lưu không an toàn hoặc pin sai khi IP đổi | H: MITM/credential compromise | Provision key/cert riêng, App pin, rotation/recovery; security review trước production | TC_LIVE_029, 031 |
| L-R15 | Chính sách Disarmed/Remote Capture chưa chốt | H: ảnh ngoài ý muốn, sai quyền | Default từ chối Live khi Disarmed, stop trên Disarm; không tự thay P-004/O-007 | TC_LIVE_020, 027 |
| L-R16 | Ghi Live video lên SD/Cloud ngoài phạm vi | M/H: đầy bộ nhớ, privacy | Không nối Live vào SyncManager/Pending/FCM; kiểm log và file hệ thống | TC_LIVE_032 |

Không đóng rủi ro chỉ từ source review, build, Native hay Mock. Board/HW, TLS/Cloud/App thật và 49 TC V1.0 vẫn chưa nghiệm thu. Nếu feasibility HTTPS/memory thất bại, **không** hạ bảo mật xuống HTTP plaintext; báo gate và xin quyết định snapshot polling/gateway bảo vệ.
