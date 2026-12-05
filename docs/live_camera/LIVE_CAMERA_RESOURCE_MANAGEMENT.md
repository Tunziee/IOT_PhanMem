# Điều phối Camera, framebuffer và tài nguyên (DRAFT)

> **Cập nhật trạng thái 15.2:** Prompt 15.2: `LiveFrameSlot` trả `CameraFrame` sau copy, có allocator PSRAM không fallback DRAM và test Native ownership. Chưa có sender/service gắn slot; không có số đo PSRAM/heap trên board.

## 1. Ownership hiện tại và thay đổi tối thiểu

V1.0: `EventRuntime::camera_` sống suốt firmware. `Camera::capture()` reserve `inFlight_` dưới mutex, gọi `esp_camera_fb_get()` ngoài mutex và trả move-only `CameraFrame`. `CaptureWorker::process()` giữ frame cho `NetworkRuntime::submit()` đồng bộ; destructor trả driver framebuffer đúng một lần. `NetworkRuntime::frame_gate_` bảo vệ khỏi Pending replay cấp phát JPEG đồng thời, **không** phải camera mutex. Queue chỉ mang metadata/remote request, không chứa JPEG.

V1.1 đề xuất giữ duy nhất camera owner tại capture worker; thêm một `LiveFrameCredit` không chặn (tối đa 1) và một **copy slot** PSRAM do `CameraStreamingService` quản lý. Không tạo camera instance/thao tác driver trong HTTPS handler. Không dùng `NetworkRuntime::frame_gate_` cho Live, vì gate này chờ `portMAX_DELAY` và buộc Live phụ thuộc Cloud provisioning; Live không phải event/pending. V1.0 event delivery giữ nguyên trừ thay thứ tự lập lịch đã nêu.

```mermaid
sequenceDiagram
  participant L as Control loop
  participant C as Capture worker (sole Camera owner)
  participant S as HTTPS stream task
  participant N as NetworkRuntime
  L->>C: enqueue DOOR_OPEN (zero wait); mark event pending
  S->>C: Live credit nếu slot EMPTY và session hợp lệ
  C->>C: ưu tiên event queue trước remote rồi Live
  C->>N: event CameraFrame + handoff đồng bộ (V1.0)
  N-->>C: complete; frame RAII trả driver
  C->>C: nếu hết event/remote, capture Live frame
  C->>S: copy JPEG vào slot đã reserve; publish READY
  C->>C: frame.reset() → esp_camera_fb_return() đúng một lần
  S->>S: gửi multipart HTTPS từ copy; timeout/abort nếu chậm
  S->>S: release slot → EMPTY
```

Thứ tự trong sequence là mô hình **khi worker rảnh**. Nếu worker đã vào handoff đồng bộ hoặc driver blocking, event mới phải chờ; không ghi nhận event latency PASS cho đến khi đo board. Cờ event pending khiến HTTP task dừng cấp credit và bỏ frame Live đang chờ; dữ liệu đã gửi trên socket không thu hồi được.

## 2. Slot và hợp đồng giữa task

| Trạng thái slot | Chủ sở hữu | Thao tác hợp lệ |
|---|---|---|
| EMPTY | StreamingService | Có thể cấp credit; worker ghi bản sao chỉ sau CAS/reserve thành FILLING |
| FILLING | Capture worker | Copy `CameraFrame::data()` theo size đã kiểm; nếu lỗi/too large, reset slot và frame; không giao con trỏ driver cho task khác |
| READY | StreamingService | Handler claim thành SENDING; không có queue nhiều frame; frame tiếp theo bị drop nếu slot bận |
| SENDING | HTTPS handler | Đọc buffer đến khi send hoàn tất/timeout; Stop chỉ đặt cờ và đóng sau khi send unwinds |
| STOPPING | Task đang sở hữu slot | Không cấp credit mới; owner hiện tại release; session chỉ về IDLE khi slot EMPTY |

**Code Prompt 15.2:** `LiveFrameSlot` hiện có state lưu `Empty/Ready/Sending`; `FILLING` là lời gọi `publish()` đồng bộ và `STOPPING` thuộc FSM phiên. `cancel()` khi `Sending` đánh dấu chờ, `release()` mới free nếu `end()` đã yêu cầu; caller tương lai phải đồng bộ hóa truy cập hai task bằng lock hữu hạn. Chưa có HTTPS sender/consumer gắn slot nên bảng trên vẫn là hợp đồng tích hợp, chưa có runtime evidence.

Preallocate một buffer PSRAM hữu hạn trước Start, không malloc/free mỗi frame. Kích thước đề xuất tối đa bằng `CAMERA_MAX_JPEG_BYTES` 512 KiB, **PROVISIONAL** và chỉ khi đo free PSRAM/internal heap, TLS socket, camera driver buffer, stacks, SD và Cloud cùng lúc. Nếu không có PSRAM hoặc reserve thất bại, trả 503 và Live DISABLED; V1 event capture vẫn dùng hành vi thiếu PSRAM hiện tại. Nếu JPEG vượt capacity, drop Live frame, tăng counter, không cắt ảnh và không thay `CAMERA_MAX_JPEG_BYTES` của event.

Không giữ mutex khi gửi TLS, ghi SD hoặc gọi Cloud. Dùng atomic/queue thông điệp nhỏ, thứ tự lock cố định nếu cần: session state → slot state, **không** lock camera. Capture worker không chờ slot hay socket; offer frame zero wait. HTTPS handler có thể chờ frame với timeout hữu hạn nhưng không chặn capture worker.

## 3. Preemption và giới hạn V1.0

1. Khi control loop enqueue hoặc cố enqueue event, đặt cờ pause Live ngay; local buzzer và door FSM vẫn chạy. Worker khi trả về vòng lặp phải drain event queue trước remote queue; remote command phải kiểm deadline như V1; chỉ khi cả hai rỗng mới tiêu thụ Live credit.
2. Trước `camera_.capture()` Live, kiểm session/expiry, event/remote queue, capture policy và slot EMPTY. Sau driver return, kiểm lại event pending; nếu có, reset frame ngay và không copy/send. Không mở/đóng camera driver mỗi frame và không tự đổi VGA event mode trong V1.1 đầu tiên.
3. `esp_camera_fb_get()` không thể bị cưỡng chế hủy an toàn. Nếu client chậm, chỉ HTTPS handler bị chặn trên **copy**; driver framebuffer đã trả. Send timeout tổng và đóng socket phải chứng minh trên toolchain pinned, không dựa vào timeout per-chunk nếu nhiều chunk có thể kéo dài vô hạn.
4. V1.0 `CaptureWorker::process()` hiện chờ `NetworkRuntime::submit()` không timeout; task capture có thể bị giữ bởi DNS/TLS/SD. Không dùng `vTaskDelete`, `xSemaphoreGive` giả hoặc free stack request để thoát. Nếu đo thấy event trễ quá mức, thiết kế bounded handoff/ownership mới cần một quyết định kỹ thuật riêng và test hồi quy P09-DEF-01/02; Live giữ DISABLED cho tới đó.
5. `NetworkRuntime` có 1 handoff request, outbound Cloud/control/heartbeat/replay trong một task. Inbound HTTPS server task dùng Wi-Fi stack nhưng không thực hiện `WiFi.begin`, NTP hay outbound Cloud; đo socket/TLS contention và heartbeat jitter. Không sửa failover.

## 4. Mốc đo bắt buộc trên board

Đo free internal heap và PSRAM trước/sau server TLS, sau allocate slot, khi capture/send/event+Cloud+SD đồng thời; min-free, fragmentation, stack high-water, queue high-water, watchdog/reset reason, điện áp/dòng/nhiệt độ. Đo event t0–t1/t2, frame latency/FPS/drop, send timeout, heartbeat gap và reconnect; ghi median/max, không chỉ trung bình. Chạy cả client nhanh/chậm/disconnect, mất Wi-Fi, no PSRAM, JPEG quá lớn và ít nhất một phiên dài hạn theo TC mới. **Không có số đo nào tại Prompt 15.1.**
