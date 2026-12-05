# Prompt 10 — Final Audit & Release Readiness

Ngày 04/12/2026 (Asia/Saigon). Workspace chính thức `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`. Đây là kiểm toán mã nguồn và kiểm thử trên máy tính; **không phải nghiệm thu ESP32-CAM, Cloud hoặc Mobile App**. Không sửa mã sản phẩm, không upload, không dùng Cloud thật, không commit/push. Các chỉ dẫn trong tài liệu dự án được đối chiếu với yêu cầu trực tiếp của người dùng; quyết định OPEN/PROVISIONAL vẫn nguyên trạng.

## 1. Phạm vi kiểm toán

Đối chiếu 11 module nghiệp vụ, kiến trúc, FR01–FR15, NFR01–NFR09, 49 TC, hai defect P09, API/Cloud, concurrency, bộ nhớ, bảo mật, lưu trữ và tài liệu bàn giao. Rà AGENTS/CLAUDE, Prompt Pack 10, bản trích thiết kế Word/slide, workbook Excel gốc, báo cáo PRE-00/PRE-01/P02–P09, code/test/log, các tài liệu hiện hành. Mức được thực thi: BUILD/NATIVE/MOCK, không board/Cloud/App. Kết quả test được đọc từ lệnh mới ở P10, không mặc định baseline P09.

## 2. Phiên bản mã nguồn và working tree

Git HEAD `c2e9b35300b376ad5626a937629b3b3bab9bc353`. `git status --short` trước audit cho thấy nhiều file modified/untracked từ PRE-01 đến P09; `git diff --stat` phần tracked: 15 file, 843 insertions/298 deletions (không bao gồm rất nhiều untracked). Audit giữ nguyên tất cả thay đổi chưa commit. P10 chỉ thêm log, backlog và cập nhật trạng thái/báo cáo; mã sản phẩm `src/`, `include/`, `platformio.ini` không sửa. Workbook gốc SHA-256 `8c41e154b902788993ce3ada8045f5ba2b8dcccdf310e0a682c99691eef21b96` theo script đọc trực tiếp.

## 3. Đánh giá 11 module nghiệp vụ

| Module / yêu cầu gốc | File và chức năng thực tế; tích hợp runtime | Bằng chứng thành phần P10 | Khóa, defect/rủi ro; điều kiện thực tế | Kết luận |
|---|---|---|---|---|
| DoorSensor — FR01/02 đọc cửa, chống nhiễu | `src/hardware/DoorSensor*`, `DoorSensorCore*`; GPIO13 `INPUT_PULLUP`, `CHANGE` ISR chỉ đếm, poll FSM hai cạnh trong `main.cpp` | Native sensor, event pipeline 112/112 chung | Mức logic MC-38/GPIO13 và SD D3 chưa đo; cần board + pulse generator/Serial | Có mã và runtime; HW NOT VERIFIED |
| Buzzer — FR04 còi theo Armed, timer | `src/hardware/Buzzer*`, `BuzzerTimer*`, `AlarmPolicy*`; control loop start/stop/timer | Native buzzer/policy | `BUZZER_LEVEL_VERIFIED=false` giữ GPIO12 high-Z; strap/driver chưa ký duyệt; cần logic analyzer và board | Logic có; còi production bị khóa |
| ConfigManager — FR06/13/15 config/version/NVS | `ConfigManager*`, `NvsConfigStore*`; load factory-safe, validate JSON/version, ghi NVS trước applied; control queue gọi trong `main.cpp` | Native config 5/5, Mock Remote 9/9 tổng | Chưa caller Cloud provisioning; local ID MAC-derived khác ID Cloud; cần NVS/Cloud/App thật | Runtime local có; remote production khóa |
| Camera — FR03 JPEG hoặc lỗi | `Camera*`, `CameraFrame*`, `CaptureWorker*`; driver OV2640, PSRAM/fallback, JPEG guard, release RAII; Capture task | Native camera/worker | Chưa camera/PSRAM thật; P-004/Disarm race R-52; cần 50 ảnh + heap/PSRAM | Build/logic có; HW NOT VERIFIED |
| SDStorage — FR09/15 Pending/recovery | `SDStorage*`, `PendingStore*`, `PendingCodec*`, `SDPendingRepository*`; SD_MMC 1-bit, `.tmp`→`.ready`, sidecar `.ack/.blocked` | Native storage/sync; DEF-01 fault injection | SD thật chưa đo; `.ack` ghi dở kẹt (DEF-01); cần card/full/reset/GPIO đồng thời | Có runtime; recovery chưa release ready |
| EventManager — FR02/11 event/ID/queue | `EventPipeline*`, `EventRuntime*`, `main.cpp`; snapshot config/time, epoch NVS+counter, queue 8, local alarm ngay khi queue đầy | Native event pipeline | Consumer `readyFor()` fail-closed khi chưa provision; NVS/FreeRTOS chưa board; cần 10 ID sau reboot/queue load | Có runtime; event upload production khóa |
| WiFiManager — FR05 reconnect | `WiFiManager*`, `NetworkPolicy*`, `NetworkRuntime*`; state machine/backoff/jitter, network task | Native network | `secrets.h` vắng nên Wi-Fi Unconfigured; AP/DNS/NTP/latency chưa board | Code/build; Wi-Fi thực chưa cấu hình |
| FirebaseService — FR07 chính | `FirebaseService*`, `CloudAdapter*`, `HttpsTransport*`; ảnh rồi metadata, ACK ID/provider/committed đủ | Native cloud, Adapter Mock 10/10 | `configureCloud()` không caller; không host/CA/token/ID production; cần Firebase staging, TLS/ACK thật | Build/link + Mock; production inactive |
| SupabaseService — FR08 dự phòng | `SupabaseService*`, `CloudAdapter*`; provider độc lập qua SyncManager | Native cloud, Sync Mock 8/8 | Chưa ingress độc lập/contract production; cần staging Supabase | Build/link + Mock; production inactive |
| SyncManager — FR09/10/15 failover/replay | `SyncManager*`, `SDPendingRepository*`; Firebase→Supabase→SD, retry/backoff, replay 1 record/lượt | Native sync 18/18 mục tiêu, Mock Sync 8/8 | DEF-01; D-018 PROVISIONAL; Cloud/SD thật và cửa sổ mất nguồn chưa đo | Có runtime path; chưa tích hợp thật |
| CommandManager — FR12 lệnh test | `RemoteControl*`, `NvsCommandLedger*`, `NetworkRuntime*`, `main.cpp`; parse/expiry khi nhận, IN_PROGRESS trước queue, outcome/ACK | Native remote 13/13, Mock Remote 9/9 | DEF-02 expiry giữa queue/side effect; ledger 16 slot; GPIO12/camera/Cloud quyền chưa có | Mock/logic có; remote production khóa |

Không module nào được tuyên bố hoạt động thực tế trên board. App DoorGuard, FCM backend và Cloud provisioning thuộc nhóm Cloud & App, không nằm trong các module firmware đã nghiệm thu.

## 4. Kiểm toán kiến trúc

Đường event trong code: MC-38 GPIO13 → ISR đếm an toàn → `DoorSensor::poll`/FSM → `EventManager::transition`/AlarmPolicy → còi control loop + EventRuntime queue → CaptureWorker/CameraFrame → NetworkRuntime handoff → SyncManager → Firebase, Supabase hoặc SD. Đường điều khiển dự kiến: App DoorGuard → backend Firebase authority → NetworkRuntime polling → CommandManager/ConfigManager → control queue → control loop hoặc remote capture queue/worker → completion → ledger outcome/ACK. Đường App→Cloud chưa có bằng chứng production.

Module tách theo hardware/network/cloud/storage/services; camera/SD/HTTP ở worker, ISR không xử lý nặng, buffer RAII; event ID epoch NVS+counter, phép trừ unsigned cho timer/backoff. `SyncManager` dừng sau ACK Cloud đủ, giữ cùng ID khi retry/replay; backend/App dedup là hợp đồng **chưa duyệt**. NVS config last-known-good và ledger fail-closed. `ARCHITECTURE.md` còn mô tả 5 task riêng và ghi “chưa có code”; thực tế control loop Arduino + capture task + network task (sync trong network), cần đồng bộ tài liệu ở mốc cho phép. Không tự đổi kiến trúc.

## 5. Đối chiếu 15 FR và 9 NFR

| FR | Đường mã/bằng chứng P10 | Khoảng thiếu và kết luận |
|---|---|---|
| FR01 | DoorSensorCore/ISR; Native sensor | GPIO13/MC-38 thật chưa đo — PARTIAL |
| FR02 | FSM/EventManager, queue test | Nhiễu/edge/upload concurrency trên board chưa đo — PARTIAL |
| FR03 | CameraFrame/CaptureWorker, Native JPEG guard | JPEG OV2640/50 ảnh/PSRAM chưa thử — PARTIAL |
| FR04 | BuzzerTimer/AlarmPolicy Native | GPIO12 khóa; còi/boot chưa thử — BLOCKED HW |
| FR05 | WifiStateMachine Native | AP/reconnect thực và credentials chưa có — BLOCKED HW |
| FR06 | ConfigManager Native + Remote Mock | applied Cloud/App và GPIO chưa thử — BLOCKED |
| FR07 | CloudAdapter/Firebase Native + Mock | Firebase staging/ACK/TLS thật chưa có — BLOCKED |
| FR08 | CloudAdapter/Supabase Mock | ingress độc lập/Cloud thật chưa có — BLOCKED |
| FR09 | SD/PendingStore Native | SD 1-bit/GPIO/full card thật chưa thử — BLOCKED HW |
| FR10 | Sync Native/Mock; DEF-01 tái hiện | marker ACK và replay thực chưa đạt — OPEN/BLOCKED |
| FR11 | Event ID/TimeService Native | NVS/NTP/log/ảnh trên board chưa đối chiếu — PARTIAL |
| FR12 | CommandManager Native/Mock; DEF-02 đường mã | deadline tại side effect, Cloud quyền và GPIO/camera chưa đạt — OPEN/BLOCKED |
| FR13 | ConfigManager/AlarmPolicy Native/Mock | App desired/applied/FCM chưa kiểm — BLOCKED |
| FR14 | Heartbeat payload Native/Mock | backend `last_seen`/App Online chưa kiểm; chỉ 1 TC — BLOCKED |
| FR15 | NVS/SD fake recovery; DEF-01 | reboot/power-loss NVS/SD thật chưa kiểm — OPEN/BLOCKED |

| NFR | Bằng chứng hiện tại | Khoảng thiếu |
|---|---|---|
| NFR01 | Control loop không gọi HTTP/camera/SD trực tiếp | Chưa đo phát hiện ≤2 s trên board |
| NFR02 | Code path worker/queue; Native queue full | Chưa đo scheduling/watchdog, `portMAX_DELAY` có thể trì hoãn worker |
| NFR03 | Queue hữu hạn, build RAM/Flash | Heap/PSRAM/stack/TLS socket và tải dài hạn NOT VERIFIED |
| NFR04 | Native/Mock offline→Pending | Mất AP/Cloud thật + SD trên board chưa thử |
| NFR05 | Event/log fields trong code | Log Serial/Cloud thật chưa đối chiếu |
| NFR06 | CA/time/hostname guard, TLS Mock | Chứng chỉ/token/bucket staging thật chưa kiểm |
| NFR07 | Không đưa cam kết tuyệt đối; R-20 nêu cửa sổ mất dữ liệu | UPS/thời lượng/mất nguồn chưa đo |
| NFR08 | Schema t0–t4 đã lập checklist | 20 lần đo median/max chưa thực hiện |
| NFR09 | Secret scan/Git ignore, không active `setInsecure` trong source | Quyền ảnh/bucket/App và secret trên thiết bị chưa kiểm |

Các mức PARTIAL/BLOCKED là đánh giá release, không sửa status Test Case Excel. Traceability FR↔TC hiện 15/15, nhưng việc có liên kết không chứng minh đáp ứng requirement.

## 6. Kiểm toán 49 Test Case

`python -I scripts/gen_traceability.py` exit 0: 15 FR, 49 TC; FR14 chỉ 1 TC, 5 TC chỉ NFR. `python -I scripts/gen_prompt09_evidence.py` exit 0: đọc workbook gốc, 49 ID duy nhất và 49 dòng mapping. Mỗi dòng trong `docs/testing/PROMPT09_49_TC_EVIDENCE.md` có FR/NFR, module, Precondition, Steps, Expected Result gốc, bằng chứng thành phần, phụ thuộc, mức test và test bổ sung. Excel gốc không sửa. Nhóm TC: ENV 1, SEN 7, ALM 6, CAM 3, SD 4, NET 4, CLOUD 6, SYNC 4, EVT 3, CFG 3, CMD 2, APP 2, PWR 1, PERF 2, SEC 1 = 49.

**49/49 TC nghiệm thu vẫn NOT RUN; 0 PASS/FAIL nghiệm thu.** Với TC_SYNC_001/002/004 và TC_SD_004, DEF-01 là bằng chứng lỗi giả lập, chưa chạy Steps phần cứng/Cloud gốc; TC_CMD_001/002 liên quan DEF-02 là đường mã, chưa có test fake clock ở ranh giới side effect. TC_ALM_002 phụ thuộc P-004 chưa chốt; TC_PERF_001 cần 20 lần t0–t4, TC_CAM_003 cần 50 ảnh thật, TC_PWR_001 cần UPS an toàn. Checklist HW/E2E 22 kịch bản ở `docs/testing/PROMPT09_HW_E2E_CHECKLIST.md` vẫn NOT RUN.

## 7. Xác minh P09-DEF-01

`PendingStore::save` tạo `.jpg/.json/.ready`; `SyncManager::replayOne` chỉ gọi `pending_.acknowledge()` sau Cloud `Synced`. Fault injection fake FS cho ACK Cloud hợp lệ rồi ghi `.ack` nửa chừng. `acknowledged()` trả false, nhưng `acknowledge()` thấy file hỏng đã tồn tại và trả `Corrupt` ở lần sau. `nextReady()` không bỏ qua marker hỏng, nên cùng `event_id` được gửi lại. `def01_native_prompt10.log`: 18/18 test suite PASS, test tái hiện đúng `WriteFailed` rồi `Corrupt`, Cloud gọi hai lần cùng ID. `inspect()` vẫn OK; source `acknowledge()` không ghi/xóa `.ready`/JPEG/JSON. Bảo toàn byte vật lý chưa kiểm trên SD thật. Cloud commit và local ACK là hai trạng thái khác nhau; không tuyên bố đã local synced.

Root cause: ghi marker trực tiếp thiếu commit nguyên tử/đường hồi phục file hỏng. Phạm vi: replay Pending và quota/FCM nếu backend không idempotent; không thấy bằng chứng xóa Pending. Giữ Medium/P2 vì dữ liệu gốc còn nhưng có nguy cơ lặp request và không hoàn tất. Phương án Prompt 11: ACK đầy đủ đúng ID/provider trước khi ghi; `.ack.tmp` flush/verify rồi rename; marker `.ack` hỏng phải xử lý không phá hủy, có checkpoint reset/lỗi ghi và chính sách quarantine được D-018 duyệt. Retest từng cutpoint, card full, reboot, cùng ID, record sau; hồi quy Native storage/sync + Mock adapter/sync + build, sau đó HW/Cloud. **OPEN**, không RESOLVED.

## 8. Xác minh P09-DEF-02

Timeline từ source: backend phát `issued_at/expires_at` → network GET/parse → `CommandManager::accept` dùng trusted NTP kiểm expiry rồi ghi IN_PROGRESS NVS → `ControlRequest` (type/ID, không deadline) vào queue → control loop lấy request, kiểm applied Armed/buzzer/Cloud ID → TEST_BUZZER gọi `buzzer.start` hoặc TEST_CAPTURE đưa sang remote queue (cũng không deadline) → CaptureWorker vào camera driver → completion → ledger outcome → HTTP ACK. Không có kiểm expiry mới tại hai điểm bắt đầu side effect. Trễ scheduler/queue có thể đưa lệnh qua deadline. `def02_validation_prompt10.log`: 13/13 Native PASS chỉ cho parse/expiry **lúc nhận**, không phủ khoảng queue; `NetworkRuntime` và control loop Arduino chưa có fake clock harness Native. Không tuyên bố đã tái hiện trên board.

Giữ Medium/P2: chưa có production provisioning nên chưa kích hoạt, nhưng sẽ vi phạm điều kiện “chỉ thực thi khi còn hạn” khi bật. Prompt 11 cần mang deadline qua cả control và capture queue, kiểm trusted UTC/permission/applied config ngay trước còi hoặc camera; lưu REJECTED/EXPIRED/CLOCK_INVALID trước ACK, bảo toàn duplicate/reboot/lost ACK. Với camera đã vào driver, không hứa hủy tức thời (R-52); nhóm chốt thời điểm deadline và outcome theo O-007/D-019. Retest fake clock khi còn hạn, hết hạn trong mỗi queue, rollback/mất NTP, Disarm, reboot, ACK mất. **OPEN**, không RESOLVED.

## 9. Defect mới và lỗi tài liệu

Không xác nhận thêm product defect mới đủ bằng chứng ở P10. Ba vấn đề tài liệu chắc chắn: `README.md` vẫn ghi trạng thái PRE-01 và “src chưa triển khai/test chưa có”; `docs/architecture/ARCHITECTURE.md` vẫn ghi “chưa có code” và liệt kê 5 task khác runtime; `docs/API_CONTRACT.md` mục 5 nói dùng `server_time` khi thiếu NTP, mục 9/source lại yêu cầu NTP thiết bị hợp lệ. Đây là **inconsistency tài liệu**, cần sửa tại mốc được phép chỉnh tài liệu và nhóm chốt contract; không tự đổi source/contract trong Prompt 10. `gen_traceability.py` tái tạo file sẽ bỏ các phụ lục thêm tay, vì vậy phụ lục audit được nối lại sau khi chạy script; quy trình sinh báo cáo cần được chuẩn hóa.

## 10. Kiểm toán Cloud và API

`configureCloud()` chỉ có khai báo/định nghĩa, không caller trong `setup()` hay production; `secrets.h` nếu có hiện chỉ đưa SSID/password vào `WiFiManager`. Vì vậy `provisioned_` không được bật, `readyFor()` từ chối capture và control polling/heartbeat không gửi. ID runtime `SD-<MAC>` dùng làm prefix event/config, không tự trùng device_id draft `SD001`; tự đổi ID sẽ phá idempotency/NVS. `CloudEndpoint` giữ `const char*` host/CA/token/device_id qua `settings_`, không copy sâu; caller tương lai cần bộ nhớ sống lâu hoặc thay ownership sau khi contract được duyệt. Không thấy dangling pointer ở runtime hiện tại vì chưa có caller.

Native/Mock xác minh upload ảnh→metadata, ACK đúng event_id/provider/committed/image_committed, partial, metadata-only, 400/401/403/404/408/409/413/429/5xx, Retry-After, lost ACK và cross-cloud same ID. Không chứng minh Firebase Storage/RTDB, Supabase Storage/PostgreSQL, unique/upsert, FCM/dedup hoặc quyền ảnh App thật. `docs/CLOUD_INTEGRATION_REQUEST.md` liệt kê 28 mục chưa bàn giao; ưu tiên: hai ingress HTTPS độc lập, CA PEM, per-device token/rotation/ACL, Cloud device_id và ánh xạ local ID, endpoint/schema/ACK/upsert, rate limit, desired/applied/config version, command authority/expiry/ACK, heartbeat/offline threshold, FCM, App merge và private image access. Không tạo provisioning giả.

## 11. Kiểm toán bảo mật

Quét `src/` không có lời gọi `setInsecure()`, tắt brownout/watchdog, hardcode service account/`service_role`/FCM admin key. `include/secrets.h` không tồn tại, không tracked và đã được `.gitignore` chặn; Wi-Fi fail Unconfigured. `TlsWire` dùng CA, SNI/hostname và timeout framework; `HttpsTransport` cần timeValid, không theo redirect tự động, đóng socket RAII. Mock token bị chặn trên production theo compile guard; `SNAPDOOR_ALLOW_INSECURE_MOCK` không kèm test profile gây compile error. `firmware.elf` vẫn chứa chuỗi generic `setInsecure`/`BEGIN PRIVATE KEY` từ thư viện và `MOCK-ONLY-` từ guard; sự hiện diện chuỗi không chứng minh đã gọi bypass hay nhúng private key. Bằng chứng quét: `artifacts/test_logs/security_audit_prompt10.log`. TLS handshake, token quyền tối thiểu, private bucket và App access **NOT VERIFIED**. Command parser chỉ nhận 2 type, payload rỗng; expiry tại execution còn DEF-02.

## 12. Kiểm toán đa nhiệm

Control loop lấy sensor/config/buzzer, `xQueueSend` không chờ; CaptureWorker xử lý camera/SD và gọi `NetworkRuntime::submit` với request/frame stack-owned, chờ completion `portMAX_DELAY` để giữ lifetime; network task xử lý request trước control/replay, signal semaphore; frame gate loại trừ replay khi JPEG mới in-flight. NetworkRuntime **không chờ đồng bộ CaptureWorker** để ACK remote: `capture_queued_` chờ completion qua queue, nên chưa thấy chu trình chờ network↔capture xác nhận deadlock. Tuy nhiên `reserve()`/`submit()` và mutex SD/camera dùng `portMAX_DELAY`, DNS/TLS/SD scan có thể kéo dài, control result queue 2 và remote completion queue 1 có thể đầy; timeout end-to-end và starvation chưa đo. `controlTick` ưu tiên ACK→command poll→config→heartbeat, event mới ưu tiên hơn; replay chỉ khi controlTick không làm việc và frame gate trống. Queue high-water/stack high-water chỉ có counter, chưa có số board. R-37/38/42/49/R-52 vẫn OPEN.

## 13. Kiểm toán bộ nhớ

Build production RAM 54.880/327.680 B, Flash 1.131.177/3.145.728 B, `firmware.bin` 1.137.760 B; HW profile RAM 55.144 B, Flash 1.131.557 B, bin 1.138.128 B. Giới hạn cấu hình: event queue 8, network handoff 1, control request/result 2/2, remote capture 1, JPEG in-flight 1, JPEG tối đa 512 KiB, replay PSRAM allocation đúng kích thước, HTTP response 4096 B, metadata 2048 B, capture/network stack 8192 B mỗi task. Đây là giới hạn tĩnh, không phải heap/PSRAM/socket/ArduinoJson/stack usage lúc chạy. Không kết luận đủ RAM chỉ từ build; `TC_CAM_003`/`TC_PERF_002` và telemetry board còn thiếu.

## 14. Kiểm toán lưu trữ và phục hồi

`SyncManager` giữ Firebase→Supabase→microSD; thành công sau ACK đủ thì dừng; 400/404/409/413 là terminal theo D-018 PROVISIONAL. Pending ghi JPEG/JSON `.tmp` rồi rename và `.ready` cuối cùng; metadata-only khi camera lỗi; SD full/partial/rename hỏng không tạo `.ready` giả. Replay bỏ qua `.ack` hợp lệ và `.blocked` hợp lệ, giữ `.ready`/ảnh/JSON sau ACK vì retention chưa duyệt. Corrupt JPEG/JSON bị báo invalid, test mixed corrupt/valid cho thấy record sau vẫn được xử lý. DEF-01 là ngoại lệ local ACK. Cloud-first còn cửa sổ mất ảnh/event trước Cloud ACK hoặc SD `.ready` (R-20); không bật Durable Outbox, không hứa không mất dữ liệu tuyệt đối. NVS boot epoch fail-closed; NVS reset/clone/flash restore có rủi ro trùng ID R-36; chưa thử nguồn/SD/NVS thật.

## 15. Kết quả Build

Lệnh chính xác trong PowerShell:

```powershell
& 'C:\Users\tayb1\.platformio\penv\Scripts\pio.exe' run -e esp32cam
& 'C:\Users\tayb1\.platformio\penv\Scripts\pio.exe' run -e esp32cam_hw_test
```

Cả hai **SUCCESS, exit 0**, log `artifacts/build_logs/build_14_prompt10.log` và `build_14_hw_test_profile.log`; package `espressif32@7.1.3`, Arduino ESP32 `4.20017.260907`, Xtensa `8.4.0+2021r2-patch5`. Bin tồn tại ở `.pio/build/esp32cam/firmware.bin` và `.pio/build/esp32cam_hw_test/firmware.bin` với số byte mục 13. Không upload. Lỗi DLL relocation từng gặp trong sandbox ở P09 không ảnh hưởng lần build P10 đã ghi exit 0.

## 16. Native Test

PATH chỉ cho phiên Terminal: `$env:PATH='C:\Users\tayb1\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin;'+$env:PATH`. `& 'C:\Users\tayb1\.platformio\penv\Scripts\pio.exe' test -e native`: **112/112 PASS, 0 FAIL, exit 0**, 12 suite, log `artifacts/test_logs/native_prompt10.log`. Targeted `-f test_native_sync`: 18/18, `def01_native_prompt10.log`; `-f test_native_remote_control`: 13/13, `def02_validation_prompt10.log`. Test DEF-01 PASS vì tái hiện đúng lỗi, không phải lỗi đã được sửa.

## 17. Mock/Integration Test

| Lệnh `python -I ...` | Kết quả | Log |
|---|---:|---|
| `-m unittest discover -s tools/mock_cloud/tests -v` | 27/27, exit 0 | `mock_cloud_prompt10.log` |
| `tools/cloud_adapter_integration/test_adapter_mock.py` | 10/10, exit 0 | `cloud_adapter_mock_prompt10.log` |
| `tools/sync_integration/test_sync_mock.py` | 8/8, exit 0 | `sync_mock_prompt10.log` |
| `tools/remote_control_integration/test_remote_mock.py` | 9/9, exit 0 | `remote_mock_prompt10.log` |

Tổng **54/54 bài ở bốn bộ**, MOCK localhost; không phải Cloud/APP thật. Log trong `artifacts/test_logs/`, tất cả có `EXIT_CODE=0`.

## 18. Regression Test

Sau audit không thay mã sản phẩm/test assertion; full build hai profile, Native 112/112, Mock 54/54 vẫn bằng baseline P09. `python -I scripts/gen_traceability.py`: 49 TC/15 FR exit 0 (`traceability_prompt10.log`); `python -I scripts/gen_prompt09_evidence.py`: 49 Excel/49 trace, hash gốc khớp, exit 0 (`evidence_prompt10.log`). Không skip test, không dùng P09 log thay P10. Các test vẫn có giới hạn fake FS/NVS/wire, không chứng minh HW/Cloud/App.

## 19. Rủi ro còn lại

R-01/02 GPIO12 strap/boot/còi; R-03 GPIO13/SD D3; R-20 cloud-first power-loss window; R-22/41/47 Cloud provisioning/contract/identity; R-37/38/42/45/49 heap/PSRAM/FreeRTOS/TLS/queue/timeout; R-44 marker recovery (DEF-01); R-48 ledger 16 slot, wear/reboot; R-52 Disarm khi camera đã vào driver; CloudEndpoint raw pointer lifetime. Không thấy đường deadlock chắc chắn; không suy diễn runtime capacity từ build size. `docs/RISK_REGISTER.md` cập nhật theo audit.

## 20. Quyết định OPEN/PROVISIONAL

D-008 ưu tiên tài liệu; D-018 failover/marker/recovery; D-019 control/ACK; P-001–P-029 thông số tạm, đặc biệt P-004 Disarmed capture, P-014 Firebase config authority, P-029 ledger 16 slot; O-001 BOOT_OPEN, O-003 Durable Outbox (vẫn TẮT), O-006 cross-cloud dedup, O-007 lệnh/permission khi Disarmed và deadline tại side effect; retention/cleanup Pending và ledger còn cần chốt. Prompt 10 không chuyển bất kỳ mục nào thành APPROVED.

## 21. Blocker bàn giao thực tế

Chưa có board/COM, xác minh GPIO12/13 và nguồn/UPS, camera/PSRAM/SD 1-bit/NVS thật; không có `secrets.h` hoặc Cloud host/CA/token/device_id đã duyệt; `configureCloud()` chưa caller; API staging/FCM/App DoorGuard chưa có bằng chứng, 28 mục Cloud request chưa nhận; hai defect OPEN; 49 TC nghiệm thu NOT RUN. Tài liệu README/ARCHITECTURE lỗi thời và API Contract mâu thuẫn nội bộ cần đồng bộ trước bàn giao chính thức. Không coi thiếu phần cứng/Cloud là product defect.

## 22. Backlog sửa lỗi Prompt 11

`docs/testing/PROMPT11_FIX_BACKLOG.md` nêu P09-DEF-01 và P09-DEF-02 với root cause, evidence, file dự kiến sửa, quyết định cần chốt, retest/regression/acceptance. Ledger 16 slot là giới hạn thiết kế PROVISIONAL, chưa tự gọi defect hoặc evict: nhóm cần chính sách TTL, backend replay horizon, chống tái dùng command_id, retention ACK, NVS wear. Document sync (README/Architecture/API) là việc bàn giao cần lập lịch, không thay mã trong P10. Hai defect vẫn OPEN, Medium/P2; chưa có căn cứ thay severity.

## 23. Release Readiness Matrix

| Mức | Trạng thái | Bằng chứng | Điều kiện/blocker còn thiếu |
|---|---|---|---|
| SOURCE READY | PARTIAL | 11 module có mã/runtime path, audit source/trace | 2 defect OPEN, provisioning/identity, tài liệu lỗi thời, working tree chưa có release snapshot |
| BUILD READY | YES (build only) | 2 build exit 0, bin thật | Không chứng minh board boot |
| NATIVE READY | YES (host logic) | 112/112 | Fake không thay HW/NVS/FreeRTOS |
| MOCK READY | YES (localhost contract) | 54/54 | API production chưa duyệt |
| HARDWARE READY | NO | Checklist HW/E2E | GPIO12/13, nguồn, camera/SD/NVS, upload/Serial chưa thực hiện |
| CLOUD READY | NO | Mock-only; Cloud request 28 mục | host/CA/token/ID/schema/ACK/upsert/staging thật |
| APP READY | NO | Không có kết quả App/FCM | DoorGuard, quyền ảnh, status/FCM/dedup |
| END-TO-END READY | NO | 49 TC NOT RUN | T0–t4, event→App và power-loss chưa đo |
| PRODUCTION READY | **NO** | Build/Native/Mock chỉ mức thành phần | 2 defect OPEN, thiếu provisioning, HW/Cloud/App/E2E và nghiệm thu |

## 24. Điều kiện chuyển sang Prompt 11

Gate Prompt 10: báo cáo audit và backlog đã sẵn để người dùng/nhóm xem xét; **không tự bắt đầu Prompt 11**. Trước sửa: nhóm quyết D-018 cho khôi phục marker không phá hủy, O-007/D-019 cho expiry và outcome tại từng side effect; nhóm Cloud/App xác nhận identity/contract/retention/ACK. Prompt 11 mới được sửa mã sau khi phạm vi được duyệt, sau đó retest targeted/full regression, tiếp theo HW/Cloud/App thật khi được phép. Chưa đủ điều kiện release production.

### Việc cần làm trên VS Code/ESP32-CAM khi được phép

1. Mở workspace chính thức, kiểm Git status và đọc README/Pinout/HW checklist; đối chiếu đúng bản firmware/build log, không commit secrets.
2. Nhóm HW xác nhận nguồn 5V/GND, GPIO12 strap/driver/active level, GPIO13 với SD D3, camera/PSRAM/SD_MMC 1-bit, rồi mới chọn COM/upload và Serial Monitor 115200.
3. Ghi boot/reset reason, 50 JPEG, SD Pending/reboot, Wi-Fi/NTP/TLS và t0–t4 20 lần; lưu event_id/log/ảnh test, heap/PSRAM/stack/queue high-water và watchdog.
4. Sau khi có staging Cloud/App và quyền, chạy checklist 22 kịch bản và cập nhật bản kết quả TC riêng; không đánh PASS từ Native/Mock.

### Thông tin nhóm Cloud & App cần bàn giao

Hai ingress HTTPS độc lập, CA PEM; per-device token giới hạn quyền và rotation; Cloud device_id ánh xạ ổn định với local/event ID; schema request/response/ACK đủ event_id/provider/commit; upsert/unique và xử lý duplicate/cross-cloud; desired config/command authority/expiry/ACK, heartbeat/offline threshold; FCM dedup, App DoorGuard merge hai nguồn và quyền truy cập ảnh private. Danh sách chi tiết 28 mục: `docs/CLOUD_INTEGRATION_REQUEST.md`. Không gửi service account, `service_role` hay FCM admin key cho firmware.

### File audit thay đổi

Thêm `docs/reports/PROMPT10_FINAL_AUDIT_REPORT.md`, `docs/testing/PROMPT11_FIX_BACKLOG.md`, log build/test/security P10; cập nhật `docs/IMPLEMENTATION_STATUS.md`, `docs/RISK_REGISTER.md`, `docs/REQUIREMENTS_TRACEABILITY.md`. `scripts/gen_traceability.py` tái tạo traceability trước khi phụ lục P09/P10 được nối lại; `scripts/gen_prompt09_evidence.py` tái tạo bản đối chiếu từ Excel nguyên vẹn. Không sửa `CLAUDE.md`, Word/pptx/Excel gốc, README/Architecture/API hoặc source sản phẩm.
