# Prompt 15.1 — Live Camera V1.1: báo cáo thiết kế và gate

Ngày 05/12/2026. **DESIGN ONLY — chưa triển khai Live Camera, chưa chạy Live test, chưa phê duyệt Prompt 15.2.** Bộ tài liệu riêng tại [`docs/live_camera/`](../live_camera/). Mọi endpoint, tham số và module Live trong báo cáo là DRAFT/PROVISIONAL cho đến khi các chủ sở hữu quyết định và có bằng chứng board.

## 1. Bảo toàn baseline V1.0

- ZIP `release/SnapDoor_IoT_Firmware_Handover.zip` SHA-256 hiện tại `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`, đúng báo cáo Prompt 14; 13.130.039 byte. Release verifier chạy exit 0, xác minh manifest 576 data files, source 372 files, secret scan, workbook 195/49 và cách ly binary. Log: `artifacts/live_camera/prompt15_1/v1_release_verify.log`.
- So sánh SHA-256 123 file source/config/test/tài liệu tham chiếu hiện tại với snapshot source trong gói V1.0: **0 khác biệt**. Log: `artifacts/live_camera/prompt15_1/baseline_integrity.txt`. Đây là tập file được chọn để chứng minh Prompt 15.1 không sửa firmware/config/test/Excel gốc; release verifier kiểm riêng toàn bộ manifest gói.
- Baseline theo hồ sơ Prompt 14: 122 Native + 54 Mock/Integration + 19 QC = 195/195 PASS trên host; 49/49 TC nghiệm thu V1.0 NOT RUN. Production build RAM tĩnh 54.888 B, Flash 1.133.577 B, `firmware.bin` 1.140.160 B. Không chạy lại build/test V1.0 vì không thay mã; các số trên là **lịch sử V1.0**, không chứng minh Live hoạt động. Gói ZIP và tài liệu/log lịch sử không sửa.
- Git đang có nhiều thay đổi chưa commit từ các mốc trước; giữ nguyên, không reset/clean/commit/push. Prompt 15.1 chỉ thêm bộ thiết kế V1.1, artifact kiểm tra và dòng trạng thái mốc này.

## 2. Phát hiện từ kiến trúc thật

`EventRuntime` sở hữu duy nhất `Camera camera_` trong task capture. `CameraFrame` RAII trả framebuffer driver đúng một lần; `Camera::capture()` gọi `esp_camera_fb_get()` ngoài mutex nội bộ nên mutex đó không điều phối hai task. `CaptureWorker` giữ frame cho tới khi `NetworkRuntime::submit()` đồng bộ hoàn tất; `submit()` có thể chờ vô hạn để bảo toàn lifetime request. Network task cũng làm outbound Cloud, SyncManager, control, replay và heartbeat. Vì vậy Live không được gọi camera driver ở HTTPS handler, không được giữ framebuffer trong socket, không được đặt handler streaming vào `NetworkRuntime::run()`.

Một sai lệch ưu tiên có thật: worker hiện thăm remote queue **trước** event queue. Thiết kế V1.1 yêu cầu đổi thứ tự ở Prompt 15.2 thành event → remote → Live. Ưu tiên chỉ có hiệu lực ở ranh giới frame/worker; không thể cắt ngang driver đang chạy hoặc handoff V1.0 đang chờ. Đây là giới hạn cần đo và có thể cần thiết kế handoff bổ sung trước production, không tuyên bố SLA.

Failover Firebase → Supabase → microSD, Pending, cửa/còi, GPIO và sáu endpoint V1.0 giữ nguyên. GPIO12 vẫn khóa; Cloud production chưa provisioned và `configureCloud()` chưa có caller production. Live không tạo sự kiện, Pending hay video liên tục.

## 3. Phương án chính và lý do

Đề xuất **MJPEG qua HTTPS trên LAN, một phiên/một client, khởi động theo yêu cầu**, với điều kiện khả thi kỹ thuật và quyền được duyệt. OV2640 và V1.0 đã tạo JPEG; multipart MJPEG cho DoorGuard nhận từng frame mà không thêm RTSP/RTP hoặc WebSocket protocol. So với snapshot polling, nó tránh một request mới cho mỗi ảnh; đổi lại response dài, TLS socket và client chậm phải được kiểm soát. RTSP và WebSocket tăng protocol/state/backpressure cần bảo trì trong V1.1. Không có FPS/băng thông/độ trễ đã đo. So sánh chi tiết: [`LIVE_CAMERA_ARCHITECTURE.md`](../live_camera/LIVE_CAMERA_ARCHITECTURE.md).

Giữ task capture làm **arbiter camera duy nhất**. Live chỉ có một credit chờ; worker chỉ nhận khi event/remote rỗng. Frame JPEG Live được copy vào một slot PSRAM hữu hạn và trả `CameraFrame` trước khi HTTPS gửi. Slot bận, frame lỗi hoặc thiếu bộ nhớ thì bỏ frame Live, không giữ driver framebuffer để chờ client. `StreamSessionManager` quản FSM, `StreamAuth` kiểm capability ký, `CameraStreamingService` quản HTTPS/slot. Config/monitor là hằng và counters trong module, không tạo thêm camera owner. Chi tiết ownership và hạn chế: [`LIVE_CAMERA_RESOURCE_MANAGEMENT.md`](../live_camera/LIVE_CAMERA_RESOURCE_MANAGEMENT.md).

**Feasibility blocker:** pinned Arduino-ESP32 2.0.17 có `esp_https_server.h` và thư viện, nhưng `esp_http_server.h` cài tại máy không expose `httpd_req_async_handler_begin/complete`. Một handler MJPEG đồng bộ kéo dài trên một HTTPD task có thể chặn Stop/Status. Prompt 15.2 trước code sản phẩm phải chứng minh hai HTTPS execution context/listener hoặc async tương đương an toàn, cùng RAM/stack/TLS. Nếu không khả thi, đề xuất snapshot polling **qua HTTPS** để người dùng duyệt; không chuyển âm thầm sang HTTP plaintext. Tài liệu nền tảng: [ESP-IDF HTTPS server v4.4](https://docs.espressif.com/projects/esp-idf/en/v4.4/esp32/api-reference/protocols/esp_https_server.html), [ESP-IDF HTTP server v4.4](https://docs.espressif.com/projects/esp-idf/en/v4.4/esp32/api-reference/protocols/esp_http_server.html), [esp32-camera](https://github.com/espressif/esp32-camera/blob/master/README.md). Khả năng của SDK không phải bằng chứng chạy trên SnapDoor.

## 4. File/module dự kiến đổi ở Prompt 15.2

| File/module | Thay đổi dự kiến, chỉ sau gate |
|---|---|
| `src/services/EventRuntime.{h,cpp}` | Ưu tiên event → remote → Live; một Live credit, sole camera owner; copy/reset frame an toàn |
| `src/services/StreamSessionManager.{h,cpp}` | FSM phiên, timeout/revoke/Disarm/Wi-Fi, một client, trạng thái và reason |
| `src/services/StreamAuth.{h,cpp}` (có thể adapter crypto tại `src/network`) | Verify chữ ký/claim/time/boot/jti thật, không stub production |
| `src/network/CameraStreamingService.{h,cpp}` | HTTPS local control + MJPEG trong execution contexts đã chứng minh, auth mỗi request, bounded socket/send, copy slot |
| `include/config.h` và `docs/DECISIONS.md` | Hằng/threshold Live tập trung, trạng thái PROVISIONAL hoặc APPROVED đúng thực tế |
| `src/network/NetworkRuntime.{h,cpp}`, `src/main.cpp`, `platformio.ini` | Chỉ wiring/proof cần thiết; giữ outbound Cloud, board/profile và failover V1.0 |
| Test Native/Mock và docs V1.1 | Test mới tách khỏi 195 V1.0/49 TC nghiệm thu; traceability/risk cập nhật khi triển khai |

Không cần `CameraResourceManager`, `StreamConfig` hay `StreamMonitor` độc lập ngay: EventRuntime đã là camera owner; config nằm trong `config.h`, monitor là counters. `Camera`/`CameraFrame` tái sử dụng trước, chỉ sửa nếu kiểm thử chứng minh cần thiết.

## 5. Điều kiện bảo mật và quyết định OPEN

Live mặc định **DISABLED** khi thiếu identity/pairing, quyền Backend, trusted time, HTTPS server certificate/key, App cert pin, revocation proof hoặc tài nguyên. Đề xuất capability do Backend ký (ECDSA P-256 cần compile proof), device verify public key với `device_id`, `boot_id`, scope, `jti`, `nbf/exp`; token trong Authorization header, không ở URL/log. Backend/App quản quyền, cấp/revoke, cert/pin, UI; firmware không mang Cloud admin credential. Revocation stale đóng phiên, không hứa revoke tức thì khi Cloud mất. Tất cả API Cloud/device là **DRAFT**, tách khỏi 6 endpoint V1.0. Xem [`LIVE_CAMERA_SECURITY_DESIGN.md`](../live_camera/LIVE_CAMERA_SECURITY_DESIGN.md), [`LIVE_CAMERA_API_DRAFT.md`](../live_camera/LIVE_CAMERA_API_DRAFT.md), [`LIVE_CAMERA_CLOUD_APP_HANDOVER.md`](../live_camera/LIVE_CAMERA_CLOUD_APP_HANDOVER.md).

| Quyết định | Chủ sở hữu cần xác nhận |
|---|---|
| LIVE-O01: xem khi DISARMED; mặc định từ chối/đóng | Product/Privacy; tách P-004 event và O-007 remote |
| LIVE-O02: identity, authority, claim/capability và Cloud mapping | Cloud & App |
| LIVE-O03: cấp/lưu/xoay cert/key HTTPS và App pin | Cloud/App/Security/HW |
| LIVE-O04: revocation freshness, offline behavior | Cloud/Product/Security |
| LIVE-O05: giới hạn event latency khi driver/handoff chặn, ngưỡng chấp nhận | Firmware/HW/Product |
| LIVE-O06: heartbeat/status schema và retention privacy | Cloud/App/Product |

L-01–L-04 (một client, VGA/JPEG tối đa, nhịp thử 1 FPS, slot tối đa 512 KiB, session thử 60 s) là **PROVISIONAL**, không phải thông số vận hành đã đo. L-05 (send/driver/resource bounds) OPEN. Rủi ro L-R01–L-R16 là giả định cần kiểm chứng, không phải defect đã tái hiện; xem [`LIVE_CAMERA_RISK_REGISTER.md`](../live_camera/LIVE_CAMERA_RISK_REGISTER.md).

## 6. Kiểm thử và kế hoạch Prompt 15.2

[`LIVE_CAMERA_TEST_CASES.md`](../live_camera/LIVE_CAMERA_TEST_CASES.md) có 32 TC riêng, bảy cột; **Actual đều trống, Status đều NOT RUN**. Bộ test bao phủ auth/replay/revoke, Start/Stop, hai client, Wi-Fi/client chậm, frame ownership, PSRAM/heap, event/remote/còi/SD/heartbeat và long-run/privacy. 49 TC nghiệm thu gốc và workbook 195 bài V1.0 giữ nguyên.

Thứ tự triển khai đề xuất: (0) chốt quyền/API/crypto/cert và proof HTTPS/heap trên pinned toolchain + board; (1) FSM/Auth pure logic với Native tests; (2) EventRuntime arbitration/copy slot, test ownership và fault injection; (3) HTTPS local + Backend/App mock contract, không dùng Cloud thật để ghi PASS; (4) hai profile build, toàn bộ 195 bài host regression, static secret/profile checks và board/staging E2E có phép đo. Kiểm lại P09-DEF-01/02, 49 TC V1.0 khi có precondition HW/Cloud/App. Kế hoạch cụ thể: [`LIVE_CAMERA_IMPLEMENTATION_PLAN.md`](../live_camera/LIVE_CAMERA_IMPLEMENTATION_PLAN.md).

Không chạy build firmware hoặc Native/Mock mới ở Prompt 15.1 vì không đổi source; không có kết quả thực nghiệm Live. Không nạp board, Cloud thật, phát còi/chụp ảnh, sửa source V1.0 hoặc gói bàn giao. **Gate Prompt 15.1:** chờ duyệt thiết kế và các quyết định nêu trên trước khi bắt đầu Prompt 15.2; nếu TLS/resource/latency không đạt, Live production tiếp tục DISABLED.
