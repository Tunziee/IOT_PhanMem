# BÁO CÁO PROMPT 04 — EventManager & FreeRTOS

Ngày 03/12/2026. Workspace chính thức: `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`. Phạm vi: mã nguồn, build, native test và mô phỏng. Không upload board, truy cập Cloud thật, commit/push hoặc sửa tài liệu gốc/`CLAUDE.md`. Các thay đổi PRE-01 và Prompt 02–03 chưa commit được giữ nguyên.

## 1. File tạo/chỉnh sửa

| File | Nội dung |
|---|---|
| `src/services/EventPipeline.{h,cpp}` | EventRecord, ID generator, EventManager, dispatch và bộ đếm queue. |
| `src/services/CaptureWorker.{h,cpp}` | Ranh giới camera/handoff, trạng thái lỗi, quyền sở hữu CameraFrame. |
| `src/services/EventRuntime.{h,cpp}` | NVS boot epoch, FreeRTOS queue/task, Camera/SDStorage worker. |
| `src/main.cpp` | Nối sensor/config/AlarmPolicy/buzzer với EventManager và worker. |
| `include/config.h`, `platformio.ini` | P-021 task stack/priority, build pure logic trong native. |
| `test/test_native_event_pipeline/test_main.cpp` | 10 test logic/fault injection mới. |
| `AGENTS.md`, `docs/DECISIONS.md`, `docs/RISK_REGISTER.md`, `docs/IMPLEMENTATION_STATUS.md`, `scripts/gen_traceability.py`, `docs/REQUIREMENTS_TRACEABILITY.md` | Quy tắc, quyết định tạm, rủi ro, trạng thái và bằng chứng. |
| `artifacts/build_logs/build_08_prompt04.log`, `build_08_hw_test_profile.log`, `artifacts/test_logs/native_prompt04.log` | Log lệnh thực chạy. |

Không sửa DoorSensor, Buzzer, AlarmPolicy, ConfigManager, Camera hoặc SDStorage hiện hữu. Không đổi GPIO13/GPIO12.

## 2. Chức năng và Event Pipeline thực tế

```mermaid
flowchart LR
  ISR[GPIO13 ISR: đếm cạnh] --> Control[Arduino loop: poll/debounce/FSM]
  Control --> Policy[EventManager + AlarmPolicy + snapshot config]
  Policy -->|yêu cầu còi| Buzzer[Buzzer timer, GPIO12 khóa]
  Policy -->|EventRecord copy, 0 wait| Q[FreeRTOS Queue: 8]
  Q --> Worker[Capture Worker]
  Worker --> SD[SDStorage begin/recover: tạo thư mục nếu thiếu, quét Pending không xóa]
  Worker --> Gate{Consumer sẵn sàng?}
  Gate -->|chưa có Prompt 05–07| Rejected[Ghi NoConsumer; event chưa lưu]
  Gate -->|interface cho mốc sau| Camera[Camera.capture + CameraFrame]
  Camera --> Handoff[IEventHandoff synchronous, không nhận ownership frame]
```

- Control loop là chủ sở hữu duy nhất của DoorSensor, ConfigManager và Buzzer. ISR không giữ mutex hay chạm camera/SD. Mỗi cạnh CLOSED→OPEN hợp lệ được xét một lần; phải có CLOSED ổn định trước cạnh kế tiếp.
- `EventRecord` là struct trivially copyable, `sizeof <= 256`, chỉ chứa giá trị nhỏ, không chứa JPEG/pointer/std::string. Queue sao chép byte với `xQueueSend(..., 0)`. Queue nhận 8 record, tối đa 2 KiB payload chưa kể overhead FreeRTOS. Không overwrite bản chưa đọc.
- `EventManager` chụp `ConfigSnapshot` và AlarmPolicy cùng lần xử lý; ghi event type, trạng thái cửa, Armed, yêu cầu còi/ảnh/thông báo, `boot_id`, uptime quan sát/xác nhận, image/provider/sync status. `time_valid=false`, `timestamp_utc` rỗng (serialize thành JSON `null` ở adapter sau). `observed_ms` hiện là lúc poll xác nhận; chưa đo được cạnh vật lý/ISR t0.
- Buzzer được yêu cầu tại control loop cả khi ID/queue thất bại. GPIO12 vẫn khóa vì `BUZZER_LEVEL_VERIFIED=false`. P-004 chưa duyệt: event/capture DISARMED được chặn ở EventManager dù AlarmPolicy có cấu hình tạm `true`. BOOT_OPEN chỉ là trạng thái ban đầu; không tạo DOOR_OPEN hoặc ảnh.
- Worker sở hữu Camera, SDStorage và framebuffer. SD mount 1-bit/recover trong worker, không format/xóa Pending. Nếu chưa có consumer, worker không gọi camera capture hoặc lưu SD, trả `NoConsumer` và tăng rejected. Đây là trạng thái **suy giảm có chủ đích**: chưa có Cloud adapter, không giả lập Firebase/Supabase fail để ép SD. Không có event mới nào được tuyên bố đã lưu hay SYNCED ở mốc này.
- `CaptureWorker` đã có đường đi camera capture và handoff cho consumer tương lai: kiểm JPEG, đặt `ImageStatus::Error` khi capture lỗi và chuyển metadata-only, phân loại lỗi storage/handoff; `CameraFrame` chỉ sống đến khi `submit` đồng bộ trả về rồi giải phóng một lần. Consumer phải giới hạn thời gian thực thi và không giữ con trỏ frame. Không có consumer production ở Prompt 04, nên nhánh capture thật chưa chạy trên board.

## 3. Event ID và trạng thái

`NvsEpochStore` commit boot epoch 64 bit tăng một lần mỗi lần khởi động qua Preferences namespace `event_ids`, key `boot_epoch`. Sau khi commit thành công, `EventIdGenerator` tạo `event_id = <local-id>-<epoch hex 16>-<counter hex 8>`; `boot_id = B-<epoch hex 16>`. Counter tăng trong RAM, không quay về 0 trong một boot; đến giới hạn 32 bit thì từ chối ID. NVS lỗi/epoch overflow khiến firmware từ chối event, giữ báo động tại chỗ. ID hợp lệ với `PendingStore::validId` và giữ nguyên trong `EventRecord`. `<local-id>` hiện lấy từ `ConfigManager`/MAC theo D-016 **PROVISIONAL**, không được coi là Cloud `device_id` chính thức. ID chỉ bảo đảm khác nhau nếu NVS epoch được giữ bền và local ID không bị clone; xóa/restore NVS cũ có thể gây trùng (R-36).

`SyncStatus::New` và `StorageProvider::None` khi tạo. `ImageStatus::None` trước capture; `Ok`/`Error` chỉ sau kết quả capture. Chưa có mạng/NTP/Cloud ACK nên không có `Synced`, đường dẫn ảnh hay timestamp UTC giả.

## 4. Quá tải, lỗi và ownership

| Trường hợp | Hành vi |
|---|---|
| Queue đầy | `QueueFull`, tăng `rejected` và `overflow`; không block/overwrite; yêu cầu còi vẫn xử lý. |
| Queue/task tạo thất bại | `QueueUnavailable`, tăng `rejected` nhưng không tăng overflow; setup ghi lỗi. |
| NVS epoch thất bại | `IdUnavailable`, từ chối tạo ID/event; còi tại chỗ tiếp tục. |
| Consumer chưa sẵn sàng | Worker lấy record, ghi `NoConsumer`, không capture, không lưu SD, tăng `processed`/`rejected`. |
| Camera/JPEG lỗi (mô phỏng) | `ImageStatus::Error`, handoff metadata-only nếu consumer sẵn sàng. |
| Storage/handoff lỗi (mô phỏng) | Phân loại `StorageError`/`HandoffError`; frame vẫn được release. Không đánh SYNCED. |
| Reset trước handoff bền vững | Sự kiện trong RAM có thể mất. Không cam kết không mất dữ liệu; O-003 Durable Outbox vẫn OPEN. |

Không có khóa chung giữa control loop và worker. Camera/SDStorage tự khóa nội bộ, chỉ worker sở hữu các đối tượng này; không giữ khóa Camera khi gọi SD/network. `IEventHandoff` chỉ nhận tham chiếu frame trong lúc gọi đồng bộ; không được giữ sau return. Worker hiện không có consumer nên không giữ frame lâu. Số liệu `accepted`, `rejected`, `overflow`, `processed`, queue high-water và stack high-water có trong runtime; giá trị thực trên board **NOT VERIFIED**. `volatile` counters phục vụ chẩn đoán nhẹ, chưa là API thống kê đồng bộ xuyên task.

## 5. Build, test và tài nguyên

| Lệnh | Kết quả | Bằng chứng |
|---|---|---|
| `pio run -e esp32cam` | SUCCESS, exit 0 | `artifacts/build_logs/build_08_prompt04.log` |
| `pio run -e esp32cam_hw_test` | SUCCESS, exit 0; chỉ build, không upload | `artifacts/build_logs/build_08_hw_test_profile.log` |
| `pio test -e native` | **52/52 PASSED**: 42 hồi quy + 10 mới | `artifacts/test_logs/native_prompt04.log` |
| `python -I scripts/gen_traceability.py` | 49 TC / 15 FR; mọi TC vẫn NOT RUN | `docs/REQUIREMENTS_TRACEABILITY.md` |

| Profile | Prompt 03 (chưa nối pipeline) | Prompt 04 (đã nối worker) | Chênh lệch |
|---|---:|---:|---:|
| Production RAM build | 22.284 B | 27.844 B | +5.560 B |
| Production Flash build | 319.517 B | 469.213 B | +149.696 B |
| HW profile RAM build | 22.556 B | 28.116 B | +5.560 B |
| HW profile Flash build | 324.021 B | 473.689 B | +149.668 B |

`firmware.bin` production 469.584 B, HW profile 474.048 B. Build RAM không bao gồm đầy đủ cấp phát runtime: FreeRTOS queue, stack 8.192 B, camera frame/PSRAM, SD filesystem, NVS/JSON. Queue 8, `MAX_JPEG_IN_FLIGHT=1`, trần JPEG 512 KiB (P-019), task priority 1/stack 8.192 B (P-021 PROVISIONAL). Free Heap, minimum heap, PSRAM và task stack high-water thực tế: **NOT VERIFIED**.

## 6. Kiểm thử mới, lỗi phát hiện và giới hạn

Native test mới chứng minh ID khác nhau qua fake restart, định dạng hợp lệ, fail-closed/biên counter, snapshot config, không trùng sự kiện khi giữ mở, BOOT_OPEN, P-004 deferred, queue đầy/queue unavailable, không capture khi consumer vắng, camera lỗi metadata-only, storage failure, frame release đúng một lần. Fake epoch/queue/camera/handoff chỉ nằm trong test. Native không chứng minh NVS commit, FreeRTOS scheduling, task timing hoặc camera/SD thật.

Trong lúc review, đã sửa phân loại queue/task unavailable riêng với overflow để không báo sai bộ đếm; thêm xác thực JPEG ở ranh giới worker và compile-time assert EventRecord trivially copyable/nhỏ. Sau sửa, build và 52 native test chạy lại đều đạt. Không có bug phần cứng được xác nhận.

**HW BLOCKED:** GPIO13/polarity và debounce thực; GPIO12 active level/strap/driver; đồng thời camera–SD 1-bit–GPIO; NVS epoch qua reset/mất điện; thời gian sensor khi worker bận, heap/PSRAM/stack high-water, watchdog, queue overflow dưới tải, card full/camera fail/slow consumer thật, ảnh JPEG và ACK Cloud. Không upload hoặc phát còi/chụp ảnh thật.

**49/49 Test Case nghiệm thu vẫn NOT RUN**, kể cả TC_SEN_006/007, TC_EVT_001 và TC_PERF_002; chỉ có bằng chứng native từng phần, chưa đủ precondition board/Cloud. Không sửa Expected Result của Excel.

## 7. Quyết định và điều kiện sang Prompt 05

P-004, O-001, O-003, P-018, D-016, P-019, P-020 và P-021 vẫn **OPEN/PROVISIONAL** như tương ứng; không tự phê duyệt. Các mục OPEN/PROVISIONAL khác giữ nguyên. ID prefix cần nhóm Cloud/App xác nhận trước khi dùng API thật. Event consumer/failover cần triển khai theo Firebase → Supabase → microSD ở Prompt 05–07; cho đến lúc đó event mới không được lưu bền và có thể mất khi reset/quá tải.

Gate mã nguồn **Prompt 04 đạt ở mức BUILD/NATIVE**, với giới hạn suy giảm trên. Dừng tại gate Prompt 04. Để chuyển Prompt 05, người dùng cần cho phép mốc mới; khi triển khai phải nối consumer có timeout/ACK đúng hợp đồng, giữ quyền sở hữu frame rõ ràng, không gọi network trong control loop, và tiếp tục giữ mọi test nghiệm thu ở NOT RUN cho tới khi có bằng chứng thật.
