# BÁO CÁO PROMPT 08 — REMOTE CONTROL, CONFIG & HEARTBEAT

Ngày 2026-12-04. Workspace: C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT. Gate đạt ở mức **mã nguồn, BUILD, NATIVE và MOCK theo API draft**; chưa đạt HW/CLOUD/APP. Không nạp board, không truy cập Cloud thật, không commit/push. CLAUDE.md và tài liệu tham chiếu gốc được giữ nguyên.

## 1. File tạo và chỉnh sửa

- Tạo: `src/services/RemoteControl.h/.cpp`, `src/services/NvsCommandLedger.h/.cpp`, `test/test_native_remote_control/test_main.cpp`, `tools/remote_control_integration/remote_client.cpp`, `tools/remote_control_integration/test_remote_mock.py`, `tools/remote_control_integration/README.md`, báo cáo này.
- Chỉnh sửa: `src/network/NetworkRuntime.h/.cpp`, `src/services/EventPipeline.h/.cpp`, `src/services/EventRuntime.h/.cpp`, `src/storage/SDStorage.h/.cpp`, `src/main.cpp`, `include/config.h`, `platformio.ini`, `AGENTS.md`, `docs/API_CONTRACT.md`, `docs/IMPLEMENTATION_STATUS.md`, `docs/DECISIONS.md`, `docs/RISK_REGISTER.md`, `scripts/gen_traceability.py` và file traceability được sinh lại. Log build/test nằm trong `artifacts/`.
- Git status trước/sau cho thấy các thay đổi chưa commit từ mốc trước vẫn được giữ; không reset, clean, commit hoặc push.

## 2. CommandManager

`CommandManager` parse lệnh theo schema draft, chỉ cho TEST_BUZZER và TEST_CAPTURE. Nó kiểm command_id/device_id/type/issued_at/expires_at, payload rỗng nếu có, UTC hợp lệ, cửa sổ tối đa 60 giây, ID trùng và ID xung đột. Nó ghi IN_PROGRESS vào `ICommandLedger` trước khi giao tác vụ. Sau kết quả thực thi, nó ghi outcome rồi mới gửi ACK. Trạng thái InProgress qua reboot được chuyển thành Unverified/FAILED, không chạy lại side effect.

## 3. Remote Configuration

Network task GET desired config từ Firebase ingress theo P-014 mỗi 5 giây khi có provisioning, Wi-Fi và giờ TLS hợp lệ. Body tối đa 255 byte được đưa qua queue sang control loop. `ConfigManager` hiện hữu kiểm 6 trường, device_id, kiểu, duration 1–60 giây, version stale/conflict/idempotent và ghi NVS trước khi công bố applied. Lỗi poll giữ cấu hình hợp lệ cuối cùng và đặt `config_stale=true`; không lấy Supabase làm authority.

## 4. Arm/Disarm từ xa

Control loop là chủ sở hữu ConfigManager, AlarmPolicy và Buzzer. Khi apply ARMED, các sự kiện cửa tiếp tục đi qua chính sách hiện hữu. Khi apply DISARMED hoặc buzzer disabled, `Buzzer::applyConfig` dừng còi đang hoạt động. Chế độ DISARMED không tự bật capture/log theo P-004 chưa duyệt. Desired nhận qua HTTP không tự được báo là applied; chỉ kết quả NVS/ConfigManager mới cập nhật snapshot heartbeat.

## 5. Test Buzzer

Lệnh chỉ được thực thi khi applied ARMED, buzzer_enabled và `Buzzer::hardwareEnabled()` đúng. Thời lượng test hiện là 1 giây (P-028 PROVISIONAL); BuzzerTimer không chặn. GPIO12 hiện khóa vì `BUZZER_LEVEL_VERIFIED=false`, nên firmware thật sẽ REJECTED/GPIO12_UNVERIFIED. Không tạo sự kiện xâm nhập và không bypass khóa phần cứng.

## 6. Remote Capture

Control loop tạo `EventType::TestCapture` qua `EventManager::prepareTestCapture`, chỉ khi ARMED. Event giữ ID/boot/time riêng và không bật còi/notification intent. `EventRuntime` nhận request qua queue dung lượng 1; Capture Worker dùng CameraFrame/SyncManager/handoff cũ. Completion chỉ về network task sau khi `CaptureWorker::process` kết thúc. ACK EXECUTED đòi ảnh OK và trạng thái lưu SYNCED hoặc PENDING; lỗi camera/storage trả FAILED. Cờ atomic chặn request còn chờ nếu thiết bị vừa DISARMED; thao tác camera đã vào driver không thể hủy an toàn tức thời (R-52). Chính sách test khi DISARMED và quyền chi tiết còn O-007 OPEN.

## 7. Validation và expiry

Datetime chỉ nhận ISO UTC `Z`, có hoặc không có phần microsecond; ngày/giờ và leap year được kiểm. Thiết bị phải có UTC NTP hợp lệ; `server_time` được kiểm định dạng nhưng không thay thế UTC thiết bị nếu NTP chưa hợp lệ. Lệnh sai thiết bị, quá hạn, chưa phát hành, type/payload không hợp lệ đều không tác động phần cứng. Thời điểm nhận lệnh không được dùng làm issued_at. Không hỗ trợ shell/OTA/mã tùy ý.

## 8. Duplicate và ledger

`NvsCommandLedger` có 16 slot cố định, checksum/readback, không tự evict ID; đầy thì block lệnh mới. ID trùng cùng fingerprint không thực thi lại; cùng ID khác nội dung là conflict. Sau reset, IN_PROGRESS được báo UNVERIFIED_REBOOT/FAILED, không coi là đã thành công. Cửa sổ reset giữa side effect và ghi result vẫn tồn tại; không tuyên bố exactly-once. Chính sách retention, NVS wear và quyền lệnh cần nhóm phê duyệt.

## 9. Command ACK

Network task gửi POST ACK với EXECUTED/FAILED/REJECTED và error_code. Chỉ HTTP 200 với body command_id + status khớp mới đánh dấu ACKed. Lost ACK giữ outcome đã lưu, retry cùng status sau backoff 5 giây, không thực thi lại. 401/403 ngừng control polling/ACK trong phiên; cần sửa provisioning. Invalid ACK không bị coi là hoàn tất.

## 10. Heartbeat

Chu kỳ 30 giây P-010. Payload lấy applied config, door và boot snapshot của control loop; NetworkRuntime thêm uptime/UTC/Wi-Fi và số Pending từ scan SD có cờ hoàn tất. Camera health=null vì chưa kiểm chứng; nếu scan SD không hoàn tất, pending_count=null và health.sd=false, không giả số 0. Chỉ HTTP 200 kèm received_at UTC hợp lệ được xem là ACK HTTP; không suy ra App Online. Ngưỡng Offline 90 giây do backend/App diễn giải, chưa đo.

## 11. Kiến trúc task và ownership

```text
Control loop: DoorSensor/FSM/AlarmPolicy/ConfigManager/NVS/Buzzer
  ↕ queue request/result + snapshot (trivially copyable, zero-wait)
NetworkRuntime: Wi-Fi/NTP/HTTPS, config/command polling, ACK, heartbeat, SyncManager
  → remote capture queue → Capture Worker: CameraFrame, EventRuntime
  ← completion queue (không mang framebuffer)
```

Network task không sửa ConfigManager hoặc GPIO. CameraFrame không bị byte-copy vào queue; worker giữ frame tới khi HTTPS hoàn tất như Prompt 07. Queue request/result 2/2, remote capture 1 (P-027 PROVISIONAL).

## 12. Network scheduling

Mỗi lượt network xử lý event upload mới trước; tiếp theo kết quả control/capture và ACK; sau đó command poll, config poll, heartbeat, cuối cùng Pending replay. Command/config/heartbeat dùng 3/5/30 giây; mỗi lượt poll xét tối đa 4 lệnh; tối đa một GET và một ACK tiếp theo. Mọi phép so chu kỳ dùng hiệu `uint32_t` để qua millis rollover. 401/403 chặn control polling, không retry nóng. DNS/TLS/socket/scan SD vẫn có thể chặn lâu hơn budget phần mềm và chưa đo trên board.

## 13. Phòng ngừa deadlock

NetworkRuntime chỉ enqueue TEST_CAPTURE và tiếp tục phục vụ handoff/HTTPS; không chờ Capture Worker đồng bộ. Worker trả completion sau capture/upload. Control loop chỉ dùng queue zero-wait, không HTTP/SD/camera. Prompt 07 vẫn không có caller timeout trong handoff đang sở hữu framebuffer, tránh trả frame sớm. Deadlock/latency trên FreeRTOS thật **NOT VERIFIED**.

## 14. Bảo mật và provisioning

Không có host/CA/token/Cloud device_id chính thức nên `configureCloud()` không có caller production; control polling/heartbeat/command và event capture không được kích hoạt trong firmware hiện tại. MAC-derived local ID không được coi là Cloud ID. HTTPS yêu cầu CA/time/hostname; mock token không được phép trong release. Không log Authorization/token, không dùng setInsecure, service_role/admin key hay FCM admin key.

## 15. Kết quả Build

| Lệnh | Kết quả thực tế |
|---|---|
| `pio run -e esp32cam` | SUCCESS, exit 0; RAM **54.880 B**, Flash **1.131.177 B**, firmware.bin **1.137.760 B**; `artifacts/build_logs/build_12_prompt08.log` |
| `pio run -e esp32cam_hw_test` | SUCCESS, exit 0; RAM **55.144 B**, Flash **1.131.557 B**, firmware.bin **1.138.128 B**; chỉ build, `artifacts/build_logs/build_12_hw_test_profile.log` |

Lệnh PlatformIO thực chạy bằng `C:\Users\tayb1\.platformio\penv\Scripts\pio.exe` vì phiên terminal không có `pio` trong PATH.

## 16. Native Test và Regression

`pio test -e native`: **109/109 PASS, 0 FAIL**, gồm 96 hồi quy và 13 test mới. Test mới phủ schema/type, UTC/expiry, ledger durable marker/duplicate/conflict/full/reboot, ACK, heartbeat payload và TestCapture không phải intrusion. Log: `artifacts/test_logs/native_prompt08.log`, exit 0. Fake NVS/queue không chứng minh NVS/FreeRTOS/GPIO thật.

## 17. Mock Server Self-test

`python -I -m unittest discover -s tools/mock_cloud/tests -v`: **27/27 OK**, exit 0. Log: `artifacts/test_logs/mock_cloud_prompt08.log`.

## 18. Cloud Adapter Integration

`python -I tools/cloud_adapter_integration/test_adapter_mock.py`: **10/10 OK**, exit 0. Log: `artifacts/test_logs/cloud_adapter_mock_prompt08.log`.

## 19. SyncManager Integration

`python -I tools/sync_integration/test_sync_mock.py`: **8/8 OK**, exit 0. Log: `artifacts/test_logs/sync_mock_prompt08.log`.

## 20. Remote Control Integration

`python -I tools/remote_control_integration/test_remote_mock.py`: **9/9 OK**, exit 0. Host client dùng chính RemoteControlClient, CommandManager, ConfigManager và HttpsTransport qua localhost Mock Cloud. Phủ config hợp lệ/invalid, offline không request, heartbeat/429, command ACK, duplicate, lost ACK retry, 401 và loại lệnh không hỗ trợ. Test double chỉ mô phỏng kết quả thực thi; **không** chứng minh còi/camera thật. Log: `artifacts/test_logs/remote_mock_prompt08.log`.

## 21. RAM, Flash và giới hạn runtime

So Prompt 07 production: RAM **+1.456 B**, Flash **+19.660 B**, firmware.bin **+19.664 B**. Task stack cấu hình: network 8.192 B, capture 8.192 B. Event queue 8 records ≤256 B/record; network handoff 1 con trỏ; control request/result 2/2, snapshot 1, remote capture request/completion 1/1. Ledger 16 slot trong NVS; JSON command response tối đa 4.096 B, config body 255 B, heartbeat body 512 B. Cấp phát động còn có ArduinoJson/TLS/socket/Preferences/SD/FreeRTOS. `nm -C firmware.elf` xác nhận NetworkRuntime::controlTick, CommandManager::accept, RemoteControlClient::sendHeartbeat, EventRuntime::requestRemoteCapture và NvsCommandLedger::save được linker giữ. Peak heap/PSRAM/TLS, stack high-water, latency và watchdog **NOT VERIFIED**.

## 22. Lỗi phát hiện và xử lý

Parser UTC ban đầu chỉ nhận giây nguyên, trong khi Mock Cloud phát fractional seconds; đã sửa parser kiểm microsecond, ngày/giờ và expiry. Test Mock ban đầu có 4 FAIL do kỳ vọng sai số enum AckUnverified (26 thay vì 25); đã sửa test expectation, chạy lại 8/8. Build profile HW lần đầu mất phản hồi công cụ sau khi log SUCCESS; đã chạy lại build và nhận exit 0. Scan SD thiếu cờ hoàn tất có thể báo pending_count=0 giả khi lỗi đọc; đã thêm `RecoveryReport.complete`, chỉ công bố count khi scan hoàn tất. Không xóa test để đạt PASS.

## 23. Rủi ro còn lại

R-47 Cloud ID/config local ID chưa ánh xạ; R-48 ledger đầy/flash wear/power loss; R-49 latency/queue/FreeRTOS; R-50 SD scan và null schema; R-51 API/permission draft; R-52 race DISARMED với capture đang diễn ra. R-38 DNS/TLS blocking và R-43 định danh Cloud từ Prompt 07 vẫn còn. Test Buzzer thực tế bị khóa GPIO12. Con trỏ CloudEndpoint do provisioning cấp phải có vòng đời ổn định; hiện chưa có caller production.

## 24. 11 module nghiệp vụ

| Module | Mức hiện tại |
|---|---|
| DoorSensor | BUILD/NATIVE; GPIO13 HW chưa kiểm |
| Camera | BUILD/NATIVE; JPEG/PSRAM HW chưa kiểm |
| Buzzer | BUILD/NATIVE timer; GPIO12 khóa |
| WiFiManager | BUILD/NATIVE; AP thật chưa kiểm |
| FirebaseService | BUILD/NATIVE/MOCK; Cloud thật chưa kiểm |
| SupabaseService | BUILD/NATIVE/MOCK; Cloud thật chưa kiểm |
| SDStorage | BUILD/NATIVE fake FS; SD thật chưa kiểm |
| EventManager | BUILD/NATIVE; event ID Cloud chưa provision |
| SyncManager | BUILD/NATIVE/MOCK; Cloud/SD thật chưa kiểm |
| ConfigManager | BUILD/NATIVE/MOCK; NVS board/Cloud ID chưa kiểm |
| main/models/config | BUILD; tích hợp runtime board chưa kiểm |

CommandManager, NvsCommandLedger, TimeService và NetworkRuntime là module hỗ trợ đã build/test logic theo phạm vi nêu trên.

## 25. Trạng thái 49 Test Case

`python -I scripts/gen_traceability.py`: 15 FR/49 TC, exit 0; log `artifacts/test_logs/traceability_prompt08.log`. **49/49 Status nghiệm thu vẫn NOT RUN**. Bằng chứng BUILD/NATIVE/MOCK mới cho TC_CFG_001–003, TC_CMD_001/002, TC_APP_001, TC_ALM_005 chỉ phủ phần logic; HW/CLOUD/APP còn BLOCKED. Không sửa Excel gốc, Expected Result hoặc Status.

## 26. Quyết định OPEN/PROVISIONAL

D-019 và P-027/P-028/P-029 được ghi PROVISIONAL; P-010/P-011/P-014/P-018 và các quyết định tạm trước vẫn chưa được duyệt. O-007 về lệnh test khi DISARMED/quyền chi tiết là OPEN; P-004 DISARMED capture chưa được duyệt. Không tự chốt retention ledger, API schema/ACK production, App Online hoặc định danh Cloud.

## 27. Điều kiện chuyển Prompt 09

Gate Prompt 08 ở mức mã nguồn/BUILD/NATIVE/MOCK đạt, dừng để người dùng kiểm tra. Prompt 09 có thể bắt đầu test-plan/mô phỏng theo phạm vi được duyệt, nhưng nghiệm thu phải có Cloud provisioning/ID nhất quán, schema và quyền được nhóm Cloud/App xác nhận, GPIO12/13/SD/camera/PSRAM được nhóm phần cứng kiểm chứng, rồi đo NVS power loss, heap/stack/latency/watchdog trên ESP32-CAM thật. Chưa được đánh PASS cho test HW/CLOUD/APP hoặc tự bật production control plane.
