# ARCHITECTURE — SnapDoor IoT firmware (BẢN NHÁP)

Trạng thái: **đối chiếu mã nguồn Prompt 11; kiến trúc sản phẩm/API vẫn PROVISIONAL, chưa kiểm chứng trên board/Cloud/App.** Mô tả runtime dưới đây dựa trên `src/main.cpp`, `EventRuntime`, `NetworkRuntime`, `CaptureWorker`, `SyncManager` và `RemoteControl`; thông số trong `include/config.h`.

## 1. Khối logic (docx 3.1)
```mermaid
flowchart LR
  MC38[MC-38 GPIO13] --> DS[DoorSensor]
  APP[App / Cloud config, commands]
  DS --> EM[EventManager]
  CFG --> EM
  EM --> BZ[Buzzer GPIO12]
  EM --> EQ[Event queue 8]
  EQ --> CW[Capture worker / Camera OV2640]
  CW --> NH[Network handoff 1]
  NH --> SM[SyncManager trong network task]
  SM --> FB[(Firebase: Storage + RTDB)]
  SM --> SB[(Supabase: Storage + PostgreSQL)]
  SM --> SD[(microSD /pending)]
  APP --> NR[NetworkRuntime: config/command poll]
  NR --> CQ[Control request queue]
  CQ --> CFG
  CQ --> RCQ[Remote capture queue]
  RCQ --> CW
  FB -. backend .-> FCM[FCM → điện thoại]
```

## 2. Luồng sự kiện mở cửa (docx 6.1–6.3)
```mermaid
sequenceDiagram
  participant ISR as ISR GPIO13 (CHANGE)
  participant L as Arduino control loop
  participant C as Capture worker
  participant N as NetworkRuntime task
  ISR->>L: tăng counter ISR-safe; không làm việc nặng
  L->>L: poll/debounce 50 ms (P-001), FSM
  Note over L: chỉ CLOSED→OPEN ổn định tạo event
  L->>L: AlarmPolicy + buzzer timer, EventRecord snapshot
  L->>C: xQueueSend(event, zero-wait)
  C->>N: handoff đồng bộ, giữ CameraFrame tới completion
  N->>N: SyncManager Firebase → Supabase → microSD
  N-->>C: completion; worker giải phóng framebuffer một lần
```
FSM: `CLOSED` —(LOW→HIGH ổn định)→ `OPEN` (tạo event); `OPEN` giữ HIGH: không tạo lặp; `OPEN` —(HIGH→LOW)→ `CLOSED` (chỉ cập nhật). Mức LOW=đóng là giả định chưa đo.

Quy tắc theo chế độ (docx 6.2) — hiện thực ở `src/services/AlarmPolicy` (`decideActions`), tách khỏi EventManager (D-013). DISARMED chụp ảnh = P-004 PROVISIONAL; BOOT_OPEN = O-001 OPEN (mặc định chỉ báo trạng thái ban đầu, không tạo DOOR_OPEN, không còi/ảnh/push):

| Chế độ | Còi | Ảnh/log | FCM |
|---|---|---|---|
| ARMED | theo `buzzer_enabled`, tự tắt sau `buzzer_duration` | Có | theo `notification_enabled` |
| DISARMED | Tắt (tắt ngay nếu đang hú) | P-004 PROVISIONAL, chưa nối capture thật | Không |

## 3. Thực thi và queue hiện tại

| Ngữ cảnh | Trách nhiệm thực tế | Ranh giới |
|---|---|---|
| Arduino `loop()` | Sensor poll/FSM, AlarmPolicy, buzzer, ConfigManager, control request và snapshot | Không camera/SD/HTTPS trong loop; queue send zero-wait |
| `EventRuntime` capture task | Camera/SD init, event queue và remote capture queue, `CaptureWorker` | Giữ `CameraFrame` đến khi network handoff hoàn tất; remote deadline kiểm trước driver |
| `NetworkRuntime` task | Wi-Fi/NTP/TLS, SyncManager, Pending replay, desired config/command polling, ACK, heartbeat | Không chờ đồng bộ capture worker; xử lý completion bất đồng bộ |

`SyncManager` chạy **trong network task**, không có task Sync riêng. `EVENT_QUEUE_SIZE=8`, handoff queue 1, control request/result 2/2, remote capture queue 1, tối đa một JPEG in-flight (P-008/P-025/P-027). Queue đầy: cảnh báo cục bộ vẫn hoạt động, event bị đếm từ chối; không hứa tự lưu SD nếu consumer không nhận event. Các queue và stack chưa được đo trên board.

## 4. Failover 3 lớp (docx 11.1, slide 17)
```mermaid
flowchart TD
  E[event + jpeg] --> W{Wi-Fi?}
  W -- có --> F[Firebase: ảnh + metadata]
  F -- ACK đủ --> OK1[SYNCED, dừng]
  F -- lỗi --> S[Supabase: ảnh + metadata, cùng event_id]
  S -- ACK đủ --> OK2[SYNCED, dừng]
  S -- lỗi --> P
  W -- không --> P[SD savePending]
  P -- ghi đủ + .ready --> PEND[PENDING]
  P -- lỗi --> FAIL[FAILED + log/counter; giám sát vẫn chạy]
```
Thành công một lớp = ACK đúng `event_id` cho cả ảnh (nếu có) và metadata. Ảnh OK + metadata lỗi ≠ SYNCED.

## 5. Ghi Pending an toàn (docx 8.2, 11.2)
1. Ghi `<id>.jpg.tmp`, `<id>.json.tmp`; kiểm tra số byte; đóng file.
2. Rename thành `.jpg`, `.json`.
3. Tạo `<id>.ready.tmp`, kiểm tra rồi rename thành `.ready` **cuối cùng**.
4. Khi khởi động: chỉ nhận event có `.ready`; file thiếu/`.tmp` → ghi lỗi, không gửi như event hợp lệ.
5. Sau Cloud ACK hợp lệ, ghi `.ack.tmp`, đọc kiểm tra, rename `.ack`, đọc lại. Marker hỏng được giữ dưới `.badN` rồi phục hồi chỉ sau ACK mới; `.ready`/JPEG/JSON không bị xóa/move. Đây chưa phải bảo đảm atomic power-loss trên FAT.

Camera lỗi: metadata `image_status=ERROR`, không cần `.jpg`.

## 6. Quyền sở hữu buffer JPEG (docx 8.1, 8.3)
`esp_camera_fb_get()` → `CameraFrame` trong capture worker sở hữu → handoff đồng bộ sang network task bằng con trỏ stack còn sống tới completion → `esp_camera_fb_return()`/free **đúng một lần** khi frame RAII ra scope. Không đặt framebuffer trong FreeRTOS queue; giới hạn một JPEG in-flight. Worker chờ completion để bảo toàn lifetime, nên cần đo timeout/watchdog trên board.

Remote command: NetworkRuntime nhận/validate bằng NTP và ghi IN_PROGRESS vào NVS trước khi gửi `ControlRequest` qua queue. `CommandDeadline` mang ID, device ID, fingerprint, UTC expiry và thời gian monotonic còn lại. NetworkRuntime kiểm trước enqueue; control loop kiểm khi dequeue và ngay trước còi/remote enqueue; capture worker kiểm khi dequeue và trước `camera.begin/capture`. UTC invalid/rollback hoặc quá hạn từ chối, outcome ghi ledger trước ACK. Khi camera driver đã bắt đầu, không cưỡng chế hủy; chính sách kết quả sau deadline/Disarm vẫn O-007 OPEN. Lost ACK chỉ retry ACK, không chạy lại side effect.

## 7. Đồng bộ lại (docx 11.3)
Backoff 5/10/20/40/60 s (+ jitter, P-003); ưu tiên event mới nhưng vẫn dành lượt cho Pending; giới hạn batch; cùng `event_id` và object path khi retry; upsert phía Cloud.

## 8. Mở rộng Durable Outbox (O-003, chưa bật)
Giao diện lưu trữ sẽ tách "ghi bền cục bộ" khỏi "đồng bộ Cloud" để có thể chuyển sang: chụp → ghi SD `.ready` → upload → đánh dấu synced, **chỉ khi được duyệt**. Mặc định giữ cloud-first; cửa sổ rủi ro mất dữ liệu ghi tại RISK_REGISTER R-20.

## 9. Mock Cloud (kiểm thử)
`tools/mock_cloud/` mô phỏng hai ingress độc lập theo API_CONTRACT (D-012). Firmware production không được biên dịch với chế độ mock (D-014).
