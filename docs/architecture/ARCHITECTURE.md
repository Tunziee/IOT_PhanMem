# ARCHITECTURE — SnapDoor IoT firmware (BẢN NHÁP)

Trạng thái: **DRAFT — tổng hợp từ docx mục 3, 5, 6, 8, 9, 11; chưa có code tương ứng, chưa được nhóm duyệt.** Cập nhật theo code thật ở mốc 04 (Prompt 04 yêu cầu sơ đồ luồng và ownership).

## 1. Khối logic (docx 3.1)
```mermaid
flowchart LR
  MC38[MC-38 GPIO13] --> DS[DoorSensor]
  APP[App / Cloud config, commands] --> CFG[ConfigManager]
  DS --> EM[EventManager]
  CFG --> EM
  EM --> BZ[Buzzer GPIO12]
  EM --> CAM[Camera OV2640]
  CAM --> SM[SyncManager]
  SM --> FB[(Firebase: Storage + RTDB)]
  SM --> SB[(Supabase: Storage + PostgreSQL)]
  SM --> SD[(microSD /pending)]
  FB -. backend .-> FCM[FCM → điện thoại]
```

## 2. Luồng sự kiện mở cửa (docx 6.1–6.3)
```mermaid
sequenceDiagram
  participant ISR as ISR GPIO13 (CHANGE)
  participant S as Sensor task
  participant A as Alarm
  participant C as Capture
  participant N as Network/Sync worker
  ISR->>S: notify (ISR-safe), không làm gì khác
  S->>S: debounce ≥ 50 ms (P-001), FSM
  Note over S: chỉ CLOSED→OPEN ổn định tạo event
  S->>S: createEvent(DOOR_OPEN, config snapshot)
  S->>A: trigger nếu armed && buzzer_enabled
  S->>C: enqueue capture(event)
  C->>N: chuyển quyền sở hữu JPEG + metadata
  N->>N: processEvent (mục 4)
```
FSM: `CLOSED` —(LOW→HIGH ổn định)→ `OPEN` (tạo event); `OPEN` giữ HIGH: không tạo lặp; `OPEN` —(HIGH→LOW)→ `CLOSED` (chỉ cập nhật). Mức LOW=đóng là giả định chưa đo.

Quy tắc theo chế độ (docx 6.2):

| Chế độ | Còi | Ảnh/log | FCM |
|---|---|---|---|
| ARMED | theo `buzzer_enabled`, tự tắt sau `buzzer_duration` | Có | theo `notification_enabled` |
| DISARMED | Tắt (tắt ngay nếu đang hú) | Có (P-004 PROVISIONAL) | Không |

## 3. Task FreeRTOS (docx 8.3)
| Task | Trách nhiệm | Ưu tiên | Không được |
|---|---|---|---|
| Sensor | nhận notify, debounce, tạo event | Cao | chờ mạng/camera |
| Alarm | bật/tắt còi theo timer | Cao | `delay` dài |
| Capture | chụp, giao buffer cho worker | Trung bình–cao | giữ buffer sau khi giao |
| Network | gửi event mới, lấy config, heartbeat | Trung bình | giữ mutex khi gọi HTTP |
| Sync | xử lý Pending có giới hạn | Thấp | chiếm hết tài nguyên |

Queue hữu hạn (kích thước: O-002). Queue đầy: ưu tiên cảnh báo tại chỗ, thử lưu SD, tăng bộ đếm lỗi nếu không lưu được.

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
3. Tạo `<id>.ready` **cuối cùng**.
4. Khi khởi động: chỉ nhận event có `.ready`; file thiếu/`.tmp` → ghi lỗi, không gửi như event hợp lệ.
5. Chỉ chuyển `/synced` hoặc xóa sau ACK hợp lệ. Không xóa Pending cũ âm thầm khi thẻ đầy.

Camera lỗi: metadata `image_status=ERROR`, không cần `.jpg`.

## 6. Quyền sở hữu buffer JPEG (docx 8.1, 8.3)
`esp_camera_fb_get()` → Capture sở hữu → (sao chép hoặc chuyển giao) → worker sở hữu → `esp_camera_fb_return()` / free **đúng một lần** ở mọi nhánh. Không truyền con trỏ đã giải phóng qua queue. Giới hạn số ảnh đang xử lý cùng lúc.

## 7. Đồng bộ lại (docx 11.3)
Backoff 5/10/20/40/60 s (+ jitter, P-003); ưu tiên event mới nhưng vẫn dành lượt cho Pending; giới hạn batch; cùng `event_id` và object path khi retry; upsert phía Cloud.
