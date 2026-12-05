# Kế hoạch Prompt 15.2 — chỉ thực hiện sau gate Prompt 15.1

> **Cập nhật trạng thái 15.2:** Prompt 15.2: Phase A compile/link PASS; Phase B/C và phần D/E pure/source đã làm; Phase F transport BLOCKED bởi LIVE-O02/O03/O04 và đo board. Xem `LIVE_CAMERA_IMPLEMENTATION_STATUS.md`.

Prompt 15.1 không sửa source firmware. Kế hoạch này là thứ tự triển khai có điều kiện; không tự chốt các mục LIVE-O01–O06, P-004 hoặc O-007. Mọi test Live hiện NOT RUN, không dùng 195 PASS V1.0 để đánh dấu Live hoạt động.

## Gate 0 — quyết định và feasibility trước code sản phẩm

1. Nhóm Product/Privacy/Cloud/App trả lời LIVE-O01–O04, O06: quyền Armed/Disarmed, identity, capability ký, cert/key/pin, revocation và UI. Nếu không có quyền/cert/channel được duyệt, chỉ giữ code sau feature gate DISABLED, không bật production.
2. Trên pinned PlatformIO/Arduino-ESP32 2.0.17, compile một proof trong thư mục work riêng cho `esp_https_server`, ECDSA verify và cách xử lý Stop/Status trong lúc MJPEG response mở. Header pinned không có `httpd_req_async_handler_begin/complete`; phải kiểm hai HTTPS execution context/port hoặc lựa chọn API async tương đương được chứng minh, không dùng `httpd_req_t*` sau lifetime. Đo TLS heap/stack trên board; nếu hai context quá nặng, quay lại thiết kế snapshot polling qua HTTPS để người dùng duyệt.
3. Xác định threshold thực bằng board: min internal heap/PSRAM, 1 buffer JPEG copy, capture/blocking time, send total timeout, event latency, heartbeat jitter, nguồn/nhiệt. Các giá trị L-01–L-05 được ghi vào `docs/DECISIONS.md` trạng thái phù hợp và `include/config.h` tập trung **trước** khi sản phẩm dùng; không hardcode rải rác.

## Giai đoạn 1 — pure logic và kiểm thử Native

- Thêm `src/services/StreamSessionManager.{h,cpp}`: FSM, một phiên, expiry UTC+monotonic, Wi-Fi/Disarm/revoke, start idempotency/stop và reason codes. Không Arduino dependency trong core để test Native.
- Thêm `src/services/StreamAuth.{h,cpp}` hoặc interface verifier thuần và adapter crypto trong `src/network`: kiểm chữ ký thật bằng public key test, claim, boot ID, scope, jti/replay; không stub trả true. Secret test chỉ ở fixtures, không vào firmware production.
- Unit test bảng chuyển trạng thái, rollover, expiry boundary, replay/revoke, policy; lỗi và cleanup. Không thay Developer Test V1 để đạt PASS.

## Giai đoạn 2 — camera arbitration và ownership

- Mở rộng `src/services/EventRuntime.{h,cpp}` bằng Live credit hữu hạn, event-pending pause và thứ tự **event queue → remote queue → Live credit**. Giữ `Camera camera_` owner duy nhất. `src/services/CaptureWorker` chỉ đổi khi bằng chứng yêu cầu; không phá synchronous event handoff/lifetime.
- Live frame trong capture worker: `CameraFrame` RAII, kiểm JPEG/size, copy vào một slot PSRAM đã reserve, reset driver frame **trước** khi network send. Slot bận hoặc thiếu RAM thì drop Live. Không gọi `Camera::end()` khi inFlight, không tạo Camera thứ hai. Event và Remote Capture vẫn đi đường cũ; P09-DEF-01/02 được regression.
- Native fake camera/slot test ở mọi cutpoint: get/return once, copy fail, timeout, Stop/Disarm/event race, queue full. Build hai profile sau thay đổi quan trọng.

## Giai đoạn 3 — HTTPS local và Cloud/App contract

- Thêm `src/network/CameraStreamingService.{h,cpp}`: HTTPS control/stream execution contexts theo kết quả Gate 0, Auth header, one client, multipart JPEG, tổng send deadline, close/revoke/cleanup. Tách khỏi outbound `NetworkRuntime::run()`, không gọi WiFi.begin/NTP/Cloud upload trong handler. Nếu server TLS không đủ RAM, feature OFF và báo blocker.
- `src/network/NetworkRuntime.{h,cpp}` chỉ thêm Wi-Fi state/revocation proof inbound-to-session và outbound HTTPS poll theo contract được duyệt; không đổi Firebase/Supabase ACK/failover. Nếu cần snapshot Cloud status, không phá sáu endpoint V1.0.
- `src/main.cpp` chỉ wiring lifecycle/policy snapshot tối thiểu; logic session/HTTP ở module. `platformio.ini` chỉ bổ sung dependency/flag đã kiểm chứng; giữ board và production/HW test profile isolation.
- Mock integration chỉ mô phỏng API/session/revocation, không gán Cloud thật PASS. Backend/App do nhóm khác phát triển; firmware không chứa admin credential.

## Giai đoạn 4 — board, hồi quy và quyết định bật

- Chạy `pio run -e esp32cam`, `pio run -e esp32cam_hw_test`, `pio test -e native`, 27 Mock Server + 10 Adapter + 8 Sync + 9 Remote + 19 QC theo baseline; so RAM/Flash với P14, không sửa old tests/manifest để ép PASS. Profile isolation và static secret scan. Nếu mã V1 bị ảnh hưởng, sửa nguyên nhân gốc và hồi quy.
- Sau phê duyệt HW và provisioning staging: chạy `TC_LIVE_001`–`032`, đo heap/PSRAM/stack/queue, FPS/drop/latency/heartbeat, TLS identity, auth/revoke, sensor/còi/SD đồng thời và long-run. 49 TC nghiệm thu V1 vẫn độc lập, chỉ cập nhật khi đủ bằng chứng.
- Go/No-go: mọi quyền/cert/revoke đã chốt; event/alarm không suy giảm vượt ngưỡng duyệt; stream không chặn Stop/Status/heartbeat; không leak/watchdog/brownout; test HW/CLOUD/APP đủ minh chứng. Nếu một điều kiện thiếu, Live production DISABLED. Không tự bật Durable Outbox/GPIO12 hoặc nạp board trong Prompt 15.1.

## File/module dự kiến thay đổi (không thay ở Prompt 15.1)

`include/config.h`, `src/services/EventRuntime.{h,cpp}`, `src/services/StreamSessionManager.{h,cpp}`, `src/services/StreamAuth.{h,cpp}`, `src/network/CameraStreamingService.{h,cpp}`, có thể `src/network/NetworkRuntime.{h,cpp}` và `src/main.cpp` wiring, `platformio.ini` nếu linker cần; test Native/Mock mới và docs/DECISIONS/RISK/traceability V1.1. `src/hardware/Camera`/`CameraFrame` tái dùng trước; chỉ sửa nếu đo/Native chứng minh thiếu API an toàn. Release ZIP V1.0 và tài liệu tham chiếu gốc bất biến.
