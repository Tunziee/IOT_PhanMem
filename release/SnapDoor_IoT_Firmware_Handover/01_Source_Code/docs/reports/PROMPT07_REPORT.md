# BÁO CÁO PROMPT 07 — FAILOVER, PENDING & OFFLINE SYNC

Ngày: 2026-12-04. Workspace chính thức: `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`. Gate đạt ở mức **mã nguồn, BUILD, NATIVE và MOCK integration theo API draft**. Firmware chưa có provisioning Cloud chính thức, chưa chạy trên ESP32-CAM hay Cloud thật; 49 Test Case nghiệm thu vẫn NOT RUN.

## 1. Tiếp nhận và file thay đổi

Đã đọc AGENTS.md, CLAUDE.md, Prompt Pack mục 07, báo cáo Prompt 02–06, API Contract/Architecture/Requirements/Decisions/Risk, 49 TC và Requirement Traceability. Đã kiểm tra Git status trước khi sửa; các thay đổi chưa commit từ mốc trước được giữ. Không sửa tài liệu tham chiếu gốc, CLAUDE.md hoặc Expected Result/Status của Excel. Không nạp board, truy cập Cloud thật, commit hay push.

| Nhóm | File |
|---|---|
| Mới | `src/services/SyncManager.h/.cpp`; `src/storage/PendingCodec.h/.cpp`, `SDPendingRepository.h/.cpp`; `test/test_native_sync/test_main.cpp`; `tools/sync_integration/{sync_client.cpp,test_sync_mock.py,README.md}` |
| Chỉnh sửa firmware | `src/services/{CaptureWorker.h/.cpp,EventPipeline.h,EventRuntime.h/.cpp}`; `src/network/NetworkRuntime.h/.cpp`; `src/storage/{PendingStore.h/.cpp,SDStorage.h/.cpp}`; `src/cloud/CloudAdapter.cpp`; `src/main.cpp`; `include/{config.h,models.h}`; `platformio.ini` |
| Chỉnh sửa test/hỗ trợ | `test/test_native_event_pipeline/test_main.cpp`, `test/test_native_storage/test_main.cpp`; `tools/cloud_adapter_integration/adapter_client.cpp` (cho phép tái sử dụng test-only loopback wire) |
| Trạng thái | `AGENTS.md`, `docs/{API_CONTRACT.md,IMPLEMENTATION_STATUS.md,DECISIONS.md,RISK_REGISTER.md,REQUIREMENTS_TRACEABILITY.md}`, `scripts/gen_traceability.py`, báo cáo này và log Prompt 07 |

## 2. SyncManager, failover và trạng thái

Luồng cho event mới **sau khi provisioning hợp lệ**:

```text
EventRecord + CameraFrame
  → Firebase (ảnh JPEG → metadata → ACK đủ)
  → nếu chưa commit và lỗi đủ điều kiện: Supabase cùng ID/frame/timestamp
  → nếu Cloud chưa commit: SD Pending (.tmp → final → .ready)
```

Firebase commit đầy đủ thì dừng, không gọi Supabase/SD. Supabase commit đầy đủ cũng dừng. `SyncResult` giữ riêng `CloudResult` của hai provider, đã gọi provider nào, partial/uncertain, kết quả SD và provider commit. `EventRecord.sync_status` có NEW, PROCESSING, PARTIAL, UNVERIFIED, PENDING, SYNCED, FAILED; ảnh vẫn có `ImageStatus` riêng. `prior_cloud_partial` và `prior_cloud_unverified` giữ chẩn đoán khi đổi provider và trong Pending metadata. Không đánh SYNCED từ HTTP 2xx hoặc khi thiếu ACK; không đánh PENDING trước `.ready`. Dùng cùng `event_id`/`boot_id`/timestamp qua failover và replay.

| Tình huống | Quyết định hiện tại (PROVISIONAL) |
|---|---|
| Không có endpoint/CA/token/Cloud ID hợp lệ hoặc ID không khớp | Consumer `readyFor()` từ chối trước capture; không tạo lỗi Cloud giả, không ép SD |
| Wi-Fi hoặc giờ TLS không hợp lệ, nhưng đã provisioning | Bỏ qua Cloud, lưu SD Pending; nếu SD lỗi → FAILED |
| ACK Firebase đầy đủ | SYNCED Firebase, dừng |
| Firebase 401/403, timeout, TLS lỗi, 408/429/5xx, ACK sai/thiếu, PartialImage | Thử Supabase độc lập; nếu chưa commit → SD Pending; không retry nóng trong cùng lượt |
| Payload/schema xác định lỗi (400/404/409/413, InvalidEvent) | FAILED, không gửi cùng payload sang tầng tiếp; Pending replay bị đánh `.blocked` không phá hủy |
| Cả hai Cloud chưa commit | SD ghi `.ready` mới là PENDING; SD hết chỗ/partial write → FAILED |

Chính sách lỗi xác định, failover auth/TLS và sidecar blocked là D-018 PROVISIONAL; cần nhóm Cloud/App chốt. Mất ACK sau Cloud commit vẫn có thể tạo cùng ID ở hai Cloud; test Mock đã chứng minh trường hợp này. Không tuyên bố exactly-once, backend upsert thật hoặc App dedup đã được kiểm chứng.

## 3. Handoff và ownership giữa task

`main.cpp` gắn `EventRuntime` với `NetworkRuntime`, nhưng `NetworkRuntime::readyFor()` chỉ mở khi có cấu hình tin cậy và `event_id` khớp Cloud `device_id`. **Hiện không có caller `configureCloud()` production**, nên firmware mặc định suy giảm: không capture/upload/ghi Pending giả. Local alarm/control loop vẫn chạy.

Capture Worker lấy semaphore một frame trước capture, giữ `CameraFrame` move-only trên stack, gửi **con trỏ tới request stack** qua queue network dung lượng 1; network task dùng duy nhất `HttpsTransport`, trả kết quả qua semaphore completion. Caller chờ đến khi network task hoàn thành; **không có caller timeout** khiến framebuffer được trả trước khi HTTPS ngừng đọc. Frame được hủy đúng một lần trước khi nhả frame semaphore. Nếu queue handoff đầy, request không được nhận và frame được giải phóng; lỗi được đếm/ghi chẩn đoán. Replay chỉ lấy frame semaphore khi rảnh, nạp **một JPEG đúng kích thước trong PSRAM**, giải phóng trước khi nhả semaphore. Không HTTP trong ISR/control loop, không giữ mutex Camera/SD khi HTTP, không byte-copy `CameraFrame` vào FreeRTOS queue.

Giới hạn: DNS/TLS/socket có thể block lâu hơn budget parser 20 s; Capture Worker có thể đợi network task và event queue 8 có thể đầy. Sensor/alarm không chờ worker nhưng không thể cam kết không mất event khi queue đầy hay power cut. Không có caller timeout hoặc hủy request đang dùng frame; kịch bản timeout/cancellation in-flight cần kiểm chứng trên FreeRTOS/board trước khi thêm cơ chế hủy. High-water/heap/watchdog thực tế chưa đo trên board (R-20/R-37/R-38/R-42/R-45).

## 4. Pending transaction, reboot và offline replay

`PendingStore` giữ giao dịch `.jpg.tmp/.json.tmp` → final → `.ready` cuối cùng, kiểm ID/JSON/JPEG và từ chối ghi trùng. Metadata-only cho `ImageStatus::Error` không tạo JPEG. `PendingCodec` lưu snapshot event với `storage_provider=sdcard`, `sync_status=PENDING`, timestamp null nếu chưa có giờ; JSON vượt 2.048 B bị từ chối, không cắt. `SDPendingRepository` remount SD có giới hạn bởi mỗi lượt truy cập, nạp JPEG replay đúng kích thước bằng PSRAM; thiếu PSRAM để nguyên Pending. Không format, xóa hoặc tự ghi đè SD.

Replay xử lý **một record mỗi lượt** sau scan interval 5 s (P-025), theo cursor ID; record lỗi/thiếu ảnh không cản record khác. Network task xem queue event mới trước replay. Backoff 5/10/20/40/60 s + jitter theo P-003, xử lý `Retry-After` số giây và `millis()` rollover, không delay control loop; không xóa Pending vì quá số lần thử. Sau Cloud ACK đủ mới ghi `/pending/<id>.ack` (`SYNCED1F`/`SYNCED1S`) và đọc lại. `.ready`/JPEG/JSON vẫn giữ để phục hồi; reboot sau Cloud commit nhưng trước local ACK sẽ replay cùng ID. Lỗi payload/schema xác định thêm `/pending/<id>.blocked` (`BLOCK1`) để tránh retry cùng payload vô hạn; bản Pending vẫn giữ. Marker ghi dở/hỏng không được coi là ACK hoặc blocked. Chính sách xóa/move `/synced` chưa duyệt nên không thực hiện. Recovery đếm ready, acknowledged, blocked, invalid và unfinished.

## 5. Build, test và tài nguyên

| Lệnh | Kết quả thực tế | Log |
|---|---|---|
| `pio run -e esp32cam` | SUCCESS, exit 0; RAM **53.424 B**, Flash **1.111.517 B**, `firmware.bin` **1.118.096 B** | `artifacts/build_logs/build_11_prompt07.log` |
| `pio run -e esp32cam_hw_test` | SUCCESS, exit 0; RAM **53.696 B**, Flash **1.113.249 B**, `firmware.bin` **1.119.824 B**; chỉ build | `artifacts/build_logs/build_11_hw_test_profile.log` |
| `pio test -e native` | **96/96 PASS**: 75 hồi quy + 21 mới (15 Sync, 3 handoff, 3 storage) | `artifacts/test_logs/native_prompt07.log` |
| `python -I -m unittest discover -s tools/mock_cloud/tests -v` | **27/27 OK**, Mock S01–S24 | `artifacts/test_logs/mock_cloud_prompt07.log` |
| `python -I tools/cloud_adapter_integration/test_adapter_mock.py` | **10/10 OK** | `artifacts/test_logs/cloud_adapter_mock_prompt07.log` |
| `python -I tools/sync_integration/test_sync_mock.py` | **8/8 OK**; SyncManager+adapter+PendingStore qua Mock localhost | `artifacts/test_logs/sync_mock_prompt07.log` |
| `python -I scripts/gen_traceability.py` | 15 FR/49 TC, 49 NOT RUN, exit 0 | `artifacts/test_logs/traceability_prompt07.log` |

Native mới phủ Firebase dừng chuỗi, Supabase failover cùng ID, offline Pending, SD đầy, 400/401, partial, lost ACK, replay + local ACK, local ACK lỗi, Pending/JPEG corrupt, backoff/Retry-After/rollover, marker reboot/partial write, no provisioning và handoff frame release. Mock integration phủ Firebase success, Firebase 503→Supabase, hai Cloud lỗi→Pending, offline, partial image→Supabase, replay sau lỗi tạm, ACK JSON hỏng và mất ACK sau Firebase commit tạo hai bản ghi. Không có test trên Cloud/SD/PSRAM thật; loopback plaintext và mock token chỉ nằm trong executable Native test.

So với Prompt 06: production RAM **+192 B**, Flash **+12.548 B**, firmware.bin **+12.544 B**. Capture/network task stack cấu hình 8.192 B mỗi task, EventRecord queue 8 phần tử (mỗi phần tử ≤256 B), handoff queue 1 con trỏ, MAX_JPEG_IN_FLIGHT=1, replay PSRAM đúng kích thước ≤512 KiB, metadata buffer 2.049 B, HTTPS response buffer 4.097 B. Cấp phát động còn gồm ArduinoJson, TLS/socket, SD file, FreeRTOS semaphore cho completion và JPEG replay. `nm -C firmware.elf` xác nhận `SyncManager::deliver`, `replayOne`, `NetworkRuntime::submit`, `SDPendingRepository::load` được linker giữ. Build RAM không đại diện peak heap/PSRAM/stack; runtime latency/watchdog **NOT VERIFIED**.

## 6. Lỗi đã xử lý, giới hạn và gate

Khi chạy Native lần đầu trong sandbox, PlatformIO không ghi được `platforms.lock`; sau khi cấp quyền cache, executable Native vẫn treo trong sandbox. Chạy lệnh test ngoài sandbox theo đúng compiler đã dùng cho Prompt 06 thì bộ 96/96 hoàn tất. Đã sửa phân loại HTTP metadata 400 sau image ACK (không failover payload xác định), tránh coi cấu hình Cloud sai là lỗi giả để ghi SD, bổ sung remount SD và backoff khi local ACK/SD lỗi. Không có kết quả test giả.

Rủi ro còn lại: R-20 cửa sổ mất dữ liệu cloud-first; R-38 blocking DNS/TLS/socket; R-41 API draft; R-42 chờ handoff/queue đầy; R-43 ID Cloud chưa provision; R-44 marker ghi dở cần quy trình sửa; R-45 thiếu PSRAM/scan SD lớn; R-46 duplicate trên hai Cloud. Cần nhóm Cloud/App cấp host/CA/token/Cloud device_id, xác nhận schema/ACK/upsert/dedup, bucket riêng tư, metadata-only và cleanup/block marker. P-004, O-001/O-003/O-006, D-008/D-016/D-017/D-018, P-025/P-026 và các quyết định OPEN/PROVISIONAL khác vẫn chưa được phê duyệt. GPIO12 vẫn khóa; không triển khai command/heartbeat của Prompt 08.

**49/49 Test Case nghiệm thu vẫn NOT RUN.** Native/Mock là bằng chứng phần logic cho TC_CLOUD_001–006, TC_SYNC_001–004, TC_SD_001–004, TC_NET_003/004, TC_PERF_002; HW/CLOUD/APP vẫn BLOCKED. Không sửa Expected Result/Status của Excel.

Gate mã nguồn/BUILD/NATIVE/MOCK Prompt 07 **đạt**, dừng để người dùng kiểm tra. Trước Prompt 08/production cần Cloud provisioning và chính sách quyền/định danh được duyệt, API/ACK thật, kiểm thử board/SD/PSRAM/TLS và đo stack/heap/latency; thiếu những mục này không ngăn phát triển Mock-first Prompt 08 nhưng không cho phép đánh PASS nghiệm thu hay bật upload production.
