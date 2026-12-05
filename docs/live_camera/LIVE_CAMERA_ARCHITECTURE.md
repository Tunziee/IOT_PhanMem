# Kiến trúc Live Camera đề xuất — SnapDoor V1.1 (DRAFT)

> **Cập nhật trạng thái 15.2:** Prompt 15.2: `EventRuntime` hiện phục vụ Door Event → Remote → Live credit, với credit bị `LIVE_CAMERA_ENABLED=false` khóa. `CameraStreamingService` trong sơ đồ vẫn là thành phần dự kiến; không có transport production.

## 1. Đường mã V1.0 đã đối chiếu

| Thành phần hiện có | Cơ chế thực tế và hệ quả đối với Live |
|---|---|
| `src/main.cpp` | `loop()` poll sensor/FSM, còi timer, config/control và `EventRuntime::push` không chờ; không đặt streaming ở đây |
| `EventRuntime` | Sở hữu duy nhất `Camera camera_`, task `capture`, queue event 8 và remote 1. Prompt 15.2 đã đổi worker thành **event trước remote**, sau đó Live credit (hiện bị feature gate khóa); vẫn đợi event tối đa 100 ms khi rảnh |
| `Camera` | `begin()` dùng JPEG VGA khi có PSRAM, `fb_count=MAX_JPEG_IN_FLIGHT=1`; `camera_fb_get()` nằm ngoài mutex sau khi tăng `inFlight_`. Mutex bảo vệ state, **không phải** bộ lập lịch ưu tiên giữa hai task. `end()` từ chối khi frame còn sống |
| `CameraFrame` | Move-only RAII giữ handle driver; destructor/reset trả đúng một lần qua `esp_camera_fb_return()`; `Camera` phải sống lâu hơn frame |
| `CaptureWorker` | Reserve `NetworkRuntime::frame_gate_` trước capture; giữ frame đến khi `submit()` đồng bộ hoàn tất. Handoff chỉ trả sau `SyncManager` trong network task; có thể chặn lâu bởi DNS/TLS/SD |
| `NetworkRuntime` | Một task hiện quản lý Wi-Fi/NTP, outbound HTTPS, SyncManager, Cloud control, replay và heartbeat; handoff queue 1. **Không** nhét handler MJPEG dài hạn vào task này |
| `SyncManager` | Chỉ chạy trong network task, giữ thứ tự Firebase → Supabase → microSD. Live không dùng đường lưu sự kiện hoặc ghi Pending/video |

Các dòng trên được đối chiếu với source sau Prompt 15.2; không tuyên bố đã kiểm FreeRTOS/camera/PSRAM thật. R-42/R-49/R-52 ở risk V1.0 còn mở.

## 2. So sánh công nghệ

| Cách | RAM/PSRAM, CPU, băng thông | Độ trễ và client chậm | DoorGuard, bảo mật, phối hợp sự kiện |
|---|---|---|---|
| **MJPEG qua HTTPS LAN** | JPEG đã có từ OV2640; một bản sao hữu hạn/frame và TLS socket dùng thêm RAM/CPU; băng thông liên tục trong phiên, chưa đo | Multipart response dài; socket chậm phải timeout/bỏ frame. Capture worker vẫn có ranh giới giữa các frame | App cần HTTP client đặt Authorization header, kiểm cert và parser multipart. Tách send khỏi driver framebuffer để event được ưu tiên. **Đề xuất chính**, có gate TLS/heap |
| JPEG snapshot polling qua HTTPS | Không giữ response dài; overhead TLS/HTTP lặp, tải/tốc độ phụ thuộc poll; vẫn cần buffer và điều phối | Mỗi request kết thúc, timeout dễ hơn nhưng app phải lập lịch/ghép ảnh; độ trễ ít nhất chu kỳ poll | Phương án dự phòng nếu MJPEG handler/TLS không giữ được tài nguyên; cùng mô hình quyền, không thêm backend video |
| JPEG qua WebSocket bảo vệ TLS | Cần protocol/session/frame queue và khả năng client riêng; không tự giảm chi phí JPEG/TLS | Cần backpressure, ping/pong, đóng client chậm; event vẫn cần camera arbitration | Tăng độ phức tạp firmware/App khi HTTP multipart đã đủ V1.1; không chọn ban đầu |
| RTSP | Thêm điều khiển RTP/RTCP, packetization và nhiều trạng thái/port; cần kiểm hỗ trợ cụ thể | Xử lý jitter, disconnect và preemption riêng | Phức tạp về NAT, quyền/ứng dụng di động; không phù hợp phạm vi LAN một client đầu tiên |

Đề xuất MJPEG **qua HTTPS** chỉ khi chứng minh được HTTPS server của toolchain pinned, cert pinning, auth, heap/stack/socket và latency. Framework Arduino-ESP32 2.0.17 cài ở máy hiện tại có `esp_https_server.h` và `libesp_https_server.a`; đây là kiểm tra **có thành phần**, chưa là build hoặc chạy server. Tài liệu Espressif nêu driver một framebuffer chờ theo từng frame; ≥2 framebuffer chạy liên tục, tăng áp lực CPU/bộ nhớ. Giữ một framebuffer để tránh thay đổi hành vi capture V1.0. Tài liệu HTTPS server v4.4 cảnh báo một socket TLS dùng khoảng 40 KiB RAM; đây là thông tin upstream, **không phải phép đo SnapDoor**. Nguồn: [esp32-camera](https://github.com/espressif/esp32-camera/blob/master/README.md), [ESP-IDF v4.4 HTTPS server](https://docs.espressif.com/projects/esp-idf/en/v4.4/esp32/api-reference/protocols/esp_https_server.html), [HTTP server chunk API](https://docs.espressif.com/projects/esp-idf/en/v4.4/esp32/api-reference/protocols/esp_http_server.html).

## 3. Tách vai trò task có lý do cụ thể

```mermaid
flowchart LR
  APP[DoorGuard LAN HTTPS] --> TLS[CameraStreamingService: inbound HTTPS task]
  TLS --> AUTH[StreamAuth + StreamSessionManager]
  TLS --> COPY[(một slot JPEG bản sao PSRAM)]
  GPIO[GPIO13 ISR + control loop] --> EQ[event queue 8]
  CLOUD[NetworkRuntime outbound Cloud] --> RQ[remote capture queue 1]
  EQ --> CAP[EventRuntime capture task]
  RQ --> CAP
  AUTH --> CAP
  CAP --> CAM[Camera + CameraFrame RAII]
  CAM --> COPY
  CAP --> HANDOFF[SyncManager qua handoff đồng bộ]
  HANDOFF --> CLOUD
  CLOUD --> FB[Firebase]
  CLOUD --> SB[Supabase]
  CLOUD --> SD[microSD]
```

Chỉ task `capture` được gọi `Camera::begin/capture` và (nếu cần) thay đổi sensor mode. HTTPS task chỉ quản lý socket, auth/session và **bản sao JPEG**, không gọi driver. `NetworkRuntime` vẫn sở hữu outbound Wi-Fi/NTP/HTTPS; inbound HTTPS server riêng là thay đổi ranh giới có lý do: response MJPEG dài hạn sẽ chặn heartbeat, control và replay nếu đặt trong vòng `NetworkRuntime::run()` hiện tại. Wi-Fi event được chuyển qua state nhỏ/atomic, không tạo task kết nối Wi-Fi thứ hai. Đây là **đề xuất Prompt 15.2**, chưa thay source.

`CameraStreamingService` là một module, nhưng control/Status/Stop và response MJPEG cần **hai HTTPS execution context** nếu dùng handler đồng bộ của framework pinned. Có thể là hai listener với task riêng và số socket hữu hạn; việc build được, dùng cùng certificate an toàn và còn đủ RAM/stack phải được chứng minh ở Gate 0. Sơ đồ trên gộp chúng thành một nút service. Nếu không đạt, không bật MJPEG; phương án snapshot polling HTTPS cần người dùng duyệt trước.

## 4. Thành phần đề xuất

| Module | Input / Output, interface dự kiến | Ownership, task, dependency, lỗi và giới hạn | TC |
|---|---|---|---|
| `StreamSessionManager` (`src/services`) | Đã có `start(grant, utc, trusted, ms)`, `stop(reason)`, `tick`, `fail`, `cleanup`, `reboot` | Pure FSM, một phiên, JTI ledger 16 slot fail closed; chưa có caller HTTP/Wi-Fi/policy production | LIVE_001–008, 024–026 |
| `StreamAuth` (`src/services`) | Đã có `verify(capability, context, publicKey)` và canonical DRAFT | Verify P-256 thật, scope/device/boot/time/revoke input; chưa có public key provisioned, wire decoder hoặc revocation proof production | LIVE_004–007, 023, 027–028 |
| `CameraStreamingService` (`src/network`) | **Chưa triển khai** HTTPS local endpoints/offerFrame/onDisconnect | Proof hai listener compile/link riêng; contract/cert/revocation và board resource blocker, production Live DISABLED | LIVE_001–003, 009–014, 021–022 |
| `EventRuntime` (mở rộng) | Đã có `requestLiveCapture(generation)` và `bindLiveSink`; một pending credit, mặc định bị gate khóa | Task capture là arbiter duy nhất, event queue trước remote rồi Live; frame được reset sau `accept`/drop. `LiveFrameSlot` pure chưa được gắn vào sink/HTTPS | LIVE_012–020, 025–026 |

`StreamConfig` là hằng tập trung trong `include/config.h` sau khi ghi `docs/DECISIONS.md`, không module runtime. `StreamMonitor` là counters/health trong service và `DIAG`/log hạn chế, không task riêng. `CameraResourceManager` độc lập sẽ tạo thêm owner và cạnh chờ; chỉ bổ sung nếu thử nghiệm chứng minh EventRuntime không thể arbitrate an toàn. Không dùng `AlarmPolicy` để cấp quyền xem; quyền Live tách biệt với policy event.

## 5. Giới hạn mà kiến trúc hiện tại chưa giải quyết

1. Worker V1.0 có thể giữ `CameraFrame` và chờ `NetworkRuntime::submit()` **không timeout** để bảo toàn lifetime. Khi đó dù ưu tiên event > Live ở vòng lặp, event sau vẫn đợi handoff trước kết thúc. Không hứa event latency hay heartbeat không bị ảnh hưởng trước khi đo và xem xét bounded handoff không làm use-after-free. Không tự hủy request stack/driver để tạo timeout giả.
2. `Camera::capture()` có thể đang trong `esp_camera_fb_get()` khi event đến. Không thể preempt frame đã vào driver; nhường tại ranh giới sau capture/reset. Cần đo thời gian gọi driver và mô tả giới hạn ưu tiên.
3. `Camera::begin()` chỉ gọi trong worker khi capture đầu tiên; camera có thể đã initialized sau sự kiện. Live không tự chụp lúc boot; chỉ init/capture khi Start hợp lệ và worker có slot. `Camera::end()` không được gọi khi frame còn sống.
4. Hiện Cloud production chưa provisioned và `NetworkRuntime::configureCloud()` không có caller. Live auth/HTTPS cert cũng chưa provisioned, nên V1.1 mặc định DISABLED; không nối Live vào Cloud failover hoặc sửa sáu endpoint V1.0.
