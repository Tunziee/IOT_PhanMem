# SnapDoor V1.1 — yêu cầu Live Camera (DRAFT)

> **Cập nhật trạng thái 15.2:** Prompt 15.2: pure FSM/Auth/slot và ưu tiên camera đã được code/test Native; HTTPS endpoint và streaming trên board vẫn BLOCKED. Các giá trị L-01–L-04/L-06 trong config là PROVISIONAL, Live production DISABLED.

Ngày 05/12/2026. Baseline thiết kế Prompt 15.1; trạng thái code Prompt 15.2 ghi tại `LIVE_CAMERA_IMPLEMENTATION_STATUS.md`. Nguồn yêu cầu là Prompt 15.1/15.2 của người dùng; V1.0 trong `docs/requirements/REQUIREMENTS.md`, `docs/architecture/ARCHITECTURE.md`, `docs/API_CONTRACT.md` vẫn là baseline. Live Camera là phiên xem chủ động, không phải stream 24/7. Không đổi FR01–FR15 hoặc 49 TC V1.0.

## Mục tiêu và ranh giới

| ID | Yêu cầu V1.1 | Tiêu chí thiết kế / kiểm chứng |
|---|---|---|
| LIVE-F01 | DoorGuard yêu cầu bắt đầu/dừng, đọc trạng thái và xem MJPEG trên cùng LAN | DRAFT API phân biệt Backend và thiết bị; không xem Internet công cộng |
| LIVE-F02 | Một phiên/một client đầu tiên; không giành phiên âm thầm | Start trùng cùng phiên idempotent; client khác nhận BUSY |
| LIVE-F03 | Xác thực/quyền từng thao tác, thời hạn và thu hồi | Capability thiết bị kiểm được; không anonymous, không token URL; đồng hồ tin cậy và giới hạn monotonic |
| LIVE-F04 | Giới hạn ảnh, tốc độ và bộ nhớ | JPEG, tối đa cấu hình camera V1, không queue JPEG driver; slot bản sao hữu hạn; bỏ frame Live khi thiếu tài nguyên |
| LIVE-F05 | Ưu tiên an ninh | Event mở cửa > Remote Capture hợp lệ > Live tại ranh giới frame; sensor/còi vẫn ở control loop |
| LIVE-F06 | Tắt phiên khi hết hạn, mất Wi-Fi, client rời, quyền bị thu hồi, reboot hoặc lỗi không phục hồi | Không tự khởi động lại phiên; buffer/socket được giải phóng sau khi thao tác đang dùng hoàn tất |
| LIVE-F07 | Trạng thái và lỗi rõ ràng | DISABLED/IDLE/AUTHENTICATING/STARTING/STREAMING/PAUSED_FOR_EVENT/STOPPING/ERROR; reason code, counters, không log token/ảnh |
| LIVE-F08 | Giữ hành vi V1.0 | Firebase → Supabase → microSD, Pending, heartbeat, remote command, GPIO, config và alarm không đổi |
| LIVE-F09 | Privacy by default | Chưa provision quyền và kênh bảo vệ thì DISABLED; không ghi video liên tục, không tự chụp lúc boot |

## Phi chức năng và mức bằng chứng

- NFR02/NFR03 của V1.0 tiếp tục áp dụng: ISR/control loop không camera, SD, TLS hay chờ socket. Live task riêng không chiếm `NetworkRuntime::run()` vốn chịu trách nhiệm outbound Cloud, heartbeat và replay. Queue/buffer hữu hạn; mỗi thao tác chặn phải có timeout tổng và đường giải phóng.
- Không đưa JPEG driver `camera_fb_t`/`CameraFrame*` qua queue Live. Bản sao JPEG có chủ sở hữu rõ ràng; driver framebuffer được trả trước khi gửi TLS. Không cắt ngang `esp_camera_fb_get()` hoặc `esp_camera_fb_return()` đang chạy.
- Event trong queue phải có cơ hội được xử lý trước frame Live kế tiếp. Không hứa giới hạn độ trễ sự kiện cụ thể khi worker còn chờ handoff V1.0 hoặc đang trong driver; cần đo board và giải quyết trước khi bật production.
- Không xem cùng Wi-Fi là xác thực hay mã hóa. Chỉ HTTPS được xác minh và quyền hợp lệ mới cho phép dữ liệu ảnh; nếu TLS server/cert chưa khả thi trên ESP32-CAM, Live production giữ DISABLED, phương án gateway bảo vệ phải được duyệt riêng.
- Không có số liệu FPS, latency, throughput, heap/PSRAM/stack, nhiệt độ hoặc điện năng thực tế. Mọi giới hạn ban đầu dưới đây là **PROVISIONAL**, dùng để thiết kế test chứ chưa là SLA.

## Tham số đề xuất, chưa dùng trong firmware

| Mã đề xuất | Giá trị khởi đầu | Trạng thái / điều kiện |
|---|---|---|
| L-01 | 1 client/1 phiên trên thiết bị | PROVISIONAL; ưu tiên của Prompt 15.1; xác nhận App use case |
| L-02 | Trần Live: VGA/JPEG như V1.0, không đổi camera mode giữa frame; nhịp thử 1 frame/giây | PROVISIONAL; đo board mới chốt FPS và có thể hạ xuống QVGA bằng chuyển mode an toàn sau |
| L-03 | Một slot bản sao JPEG trong PSRAM; dung lượng không vượt `CAMERA_MAX_JPEG_BYTES` V1.0 (512 KiB) | PROVISIONAL; reserve trước Start; thiếu PSRAM/heap an toàn thì từ chối; không cấp phát theo từng frame |
| L-04 | Session tối đa 60 giây; mỗi authorization/revocation freshness ngắn hơn session | PROVISIONAL; Backend/App và nhóm bảo mật chốt TTL, cadence và biên clock |
| L-05 | Socket send timeout tổng, frame acquisition budget, CPU/heap headroom | OPEN — phải đo và xác nhận với framework/board trước khi đưa số vào `include/config.h` |

Nếu thực hiện ở Prompt 15.2, mọi hằng số L-xx sẽ được chốt hoặc tiếp tục ghi PROVISIONAL trong `docs/DECISIONS.md` rồi mới đặt tập trung ở `include/config.h`; không hardcode trong module. Những giá trị này không được coi là phê duyệt nghiệp vụ.

## Các điểm cần quyết định trước khi bật tính năng

| ID | Câu hỏi | Trạng thái / mặc định an toàn |
|---|---|---|
| LIVE-O01 | Có cho xem khi DISARMED không? | OPEN; mặc định từ chối/đóng phiên khi Disarm; không đồng nghĩa chốt P-004 của ảnh sự kiện |
| LIVE-O02 | Authority cấp/revoke quyền, claim capability, device ID và mapping với MAC-derived ID hiện có? | OPEN; không dùng ID MAC như quyền Cloud đã duyệt |
| LIVE-O03 | Chứng chỉ và khóa riêng HTTPS trên thiết bị được cấp, lưu, xoay vòng và pin trong App thế nào? | BLOCKED; không nhúng key thật vào source/ZIP, không giả bảo mật bằng HTTP LAN |
| LIVE-O04 | Revocation freshness và hành vi offline Cloud khi LAN vẫn có Wi-Fi? | OPEN; không có bằng chứng quyền còn hiệu lực thì dừng Live |
| LIVE-O05 | Event/Remote Capture đã vào driver hoặc V1.0 đang chờ network handoff xử lý thế nào? | OPEN; chỉ nhường ở ranh giới an toàn, đo trước khi công bố SLA |
| LIVE-O06 | Trạng thái stream có đưa vào heartbeat/Cloud API/App không, retention log privacy? | OPEN; không thay schema 6 endpoint hiện hữu khi chưa được nhóm Cloud duyệt |

## Phạm vi ngoài mốc

Không triển khai backend, màn hình DoorGuard, stream công cộng, port forwarding/UPnP, ghi video Cloud liên tục, AI, MQTT, Web Dashboard/PWA, thay GPIO, mở khóa GPIO12 hoặc Durable Outbox. Prompt 15.1 chỉ sinh thiết kế và TC mới ở thư mục này; tất cả `TC_LIVE_*` **NOT RUN**.
