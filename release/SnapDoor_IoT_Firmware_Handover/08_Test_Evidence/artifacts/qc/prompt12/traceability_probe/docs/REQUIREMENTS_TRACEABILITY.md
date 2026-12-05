# REQUIREMENTS TRACEABILITY — SnapDoor IoT

> Sinh bởi `python -I scripts/gen_traceability.py` (đã rà soát lại ở PRE-01). Mapping FR↔TC do agent lập theo nội dung Title/Steps/Expected — **cần nhóm review**. Không thay đổi ID/Expected/cấu trúc Excel.

Trạng thái nghiệm thu: **49/49 NOT RUN.** Cột "Bằng chứng hiện có" chỉ là mức BUILD/NATIVE/MOCK cho logic và adapter, **không** phải PASS (D-009).

## 1. Kết quả rà soát

- FR có TC: **15/15**. FR chỉ có 1 TC (phủ mỏng): FR14.
- TC liên kết ít nhất một FR/NFR: **49/49**. TC chỉ liên kết NFR (không có FR): TC_ENV_001, TC_PWR_001, TC_PERF_001, TC_PERF_002, TC_SEC_001.
- TC có mâu thuẫn/điểm chưa chốt với tài liệu: 6 — xem cột Mâu thuẫn và `SOURCE_CONFLICTS.md`.
- **Mọi TC đều cần board thật để nghiệm thu** (firmware chạy trên ESP32-CAM).
- TC phụ thuộc Cloud/backend: 21; phụ thuộc App: 6.
- TC kiểm thử sớm được phần logic bằng Native Test: 38; bằng Mock Integration: 15.
- Mock Integration với firmware **trên board** cần mock lắng nghe trên LAN (hiện chỉ 127.0.0.1 — thay đổi phải có cờ opt-in rõ ràng); trước đó, kiểm thử lớp Cloud client bằng bản build native trên PC.
- Thay đổi so với PRE-00: FR06 +TC_CFG_003 (không tự đổi Armed khi mất mạng); FR10 +TC_SYNC_004; FR11 +TC_CAM_002 (image_status=ERROR), +TC_SEN_006 (event_id riêng).
- Test case bổ sung (không sửa Excel): `docs/testing/SUPPLEMENTARY_TESTS.md`.

## 2. FR → module → TC

| FR | Yêu cầu | Module | TC-ID | Số TC |
|---|---|---|---|---|
| FR01 | Đọc cảm biến | DoorSensor | TC_SEN_001, TC_SEN_002 | 2 |
| FR02 | Chống nhiễu | DoorSensor, EventManager | TC_SEN_002, TC_SEN_003, TC_SEN_004, TC_SEN_005, TC_SEN_006, TC_SEN_007 | 6 |
| FR03 | Chụp ảnh | Camera | TC_CAM_001, TC_CAM_002, TC_CAM_003 | 3 |
| FR04 | Điều khiển còi | Buzzer, AlarmPolicy | TC_ALM_001, TC_ALM_002, TC_ALM_003, TC_ALM_004, TC_ALM_005, TC_ALM_006 | 6 |
| FR05 | Wi-Fi | WiFiManager | TC_NET_001, TC_NET_002, TC_NET_003, TC_NET_004 | 4 |
| FR06 | Arm/Disarm | ConfigManager, AlarmPolicy, Buzzer | TC_CFG_001, TC_CFG_003, TC_ALM_002, TC_ALM_005 | 4 |
| FR07 | Firebase | FirebaseService, SyncManager | TC_CLOUD_001, TC_CLOUD_003, TC_CLOUD_005, TC_CLOUD_006 | 4 |
| FR08 | Supabase | SupabaseService, SyncManager | TC_CLOUD_002, TC_CLOUD_003, TC_CLOUD_004 | 3 |
| FR09 | microSD | SDStorage, SyncManager | TC_SD_001, TC_SD_002, TC_SD_003, TC_SD_004, TC_NET_003, TC_CLOUD_004 | 6 |
| FR10 | Đồng bộ lại | SyncManager, SDStorage | TC_SYNC_001, TC_SYNC_002, TC_SYNC_003, TC_SYNC_004, TC_NET_004 | 5 |
| FR11 | Nhật ký | EventManager, TimeService, Logger | TC_EVT_001, TC_EVT_002, TC_EVT_003, TC_CAM_002, TC_SEN_006 | 5 |
| FR12 | Test từ xa | CommandManager, Buzzer, Camera | TC_CMD_001, TC_CMD_002 | 2 |
| FR13 | Cấu hình | ConfigManager | TC_CFG_001, TC_CFG_002, TC_ALM_003, TC_ALM_004, TC_APP_002 | 5 |
| FR14 | Heartbeat | Heartbeat (Network), backend | TC_APP_001 | 1 |
| FR15 | Khôi phục | ConfigManager, SDStorage, SyncManager | TC_CFG_003, TC_SYNC_004, TC_SD_004 | 3 |

## 3. TC → yêu cầu, phụ thuộc, khả năng kiểm thử

| TC-ID | Title (Excel) | FR / NFR | Cloud | App | Native (logic) | Mock | Mâu thuẫn | Bằng chứng hiện có | Status Excel |
|---|---|---|---|---|---|---|---|---|---|
| TC_ENV_001 | Build và nạp firmware | Môi trường build/nạp |  |  |  |  |  | BUILD: build_06_prompt02.log (chưa nạp) | NOT RUN |
| TC_SEN_001 | Đọc trạng thái cửa ban đầu | FR01 |  |  | trạng thái đầu, không giả cạnh |  |  | NATIVE: native_prompt02.log (chưa HW) | NOT RUN |
| TC_SEN_002 | Phát hiện mở và đóng cửa | FR01, FR02 |  |  | FSM 1 cạnh mở và 1 cạnh đóng |  |  | NATIVE: native_prompt02.log (chưa event_id/HW) | NOT RUN |
| TC_SEN_003 | Giữ cửa mở lâu | FR02 |  |  | giữ mở không lặp |  |  | NATIVE: native_prompt02.log (chưa camera/log HW) | NOT RUN |
| TC_SEN_004 | Chống nhiễu ngắn | FR02 |  |  | lọc xung < debounce |  |  | NATIVE: native_prompt02.log (chưa mô phỏng GPIO HW) | NOT RUN |
| TC_SEN_005 | Kiểm tra ngưỡng debounce | FR02 |  |  | biên 49/50 ms (logic) |  | D22 (độ phân giải) | NATIVE: native_prompt02.log (chưa đo 51 ms trên HW) | NOT RUN |
| TC_SEN_006 | Mở cửa nhiều lần liên tiếp | FR02, FR11 |  |  | tái kích hoạt sau CLOSED; ID riêng (logic) |  |  | NATIVE: native_prompt04.log (FSM/reopen/ID riêng; chưa HW) | NOT RUN |
| TC_SEN_007 | Cạnh mở khi đang upload | FR02, NFR02 |  |  | queue không chặn, consumer chưa sẵn sàng (logic) |  |  | NATIVE: native_prompt07.log (queue/handoff fail-closed; chưa FreeRTOS/HW) | NOT RUN |
| TC_ALM_001 | Armed và bật còi | FR04 |  |  | AlarmPolicy Armed |  |  | NATIVE: test_native_policy | NOT RUN |
| TC_ALM_002 | Disarmed và mở cửa | FR04, FR06 |  |  | AlarmPolicy Disarmed |  | D15 (Disarmed chưa chốt) | NATIVE: test_native_policy (P-004 PROVISIONAL) | NOT RUN |
| TC_ALM_003 | Armed nhưng tắt chức năng còi | FR04, FR13 |  |  | AlarmPolicy buzzer off |  |  | NATIVE: test_native_policy | NOT RUN |
| TC_ALM_004 | Còi tự tắt theo timer | FR04, FR13, NFR02 |  |  | timer không chặn, rollover |  | D21 (dung sai) | NATIVE: native_prompt02.log (chưa đo còi HW) | NOT RUN |
| TC_ALM_005 | Disarm khi đang hú | FR04, FR06 | x | x | Disarm → stop |  |  | NATIVE: test_native_policy (quy tắc stop) | NOT RUN |
| TC_ALM_006 | Khởi động không hú còi ngoài ý muốn | FR04 |  |  | timer mặc định inactive; GPIO12 chưa drive |  |  | BUILD/NATIVE: build_06_prompt02.log, native_prompt02.log (chưa kiểm boot HW) | NOT RUN |
| TC_CAM_001 | Chụp JPEG thành công | FR03 |  |  | kiểm tra marker JPEG (chưa chụp thật) |  |  | NATIVE: native_prompt03.log (chưa JPEG thật/HW) | NOT RUN |
| TC_CAM_002 | Camera khởi tạo hoặc chụp lỗi | FR03, FR11 |  |  | frame null/JPEG lỗi ở lớp validation (chưa driver HW) |  |  | NATIVE: native_prompt03.log (chưa lỗi driver/còi HW) | NOT RUN |
| TC_CAM_003 | Chụp nhiều ảnh và giải phóng buffer | FR03 |  |  | quyền sở hữu buffer, move/release một lần (chưa 50 ảnh HW) |  |  | NATIVE: native_prompt03.log (chưa 50 ảnh/heap HW) | NOT RUN |
| TC_SD_001 | SD 1-bit hoạt động cùng GPIO | FR09 |  |  | đọc/ghi JPEG+JSON qua fake FS (chưa GPIO/SD HW) |  |  | NATIVE: native_prompt03.log (fake FS; chưa GPIO/SD HW) | NOT RUN |
| TC_SD_002 | Thẻ nhớ không có hoặc init thất bại | FR09 |  |  | fake FS unavailable (chưa tháo thẻ HW) |  |  | NATIVE: native_prompt03.log (fake unavailable; chưa SD HW) | NOT RUN |
| TC_SD_003 | Thẻ nhớ đầy hoặc ghi thất bại | FR09 |  |  | thẻ đầy/ghi dở, không tạo .ready (fake FS) |  |  | NATIVE: native_prompt07.log (fake full/partial, Pending; chưa SD HW) | NOT RUN |
| TC_SD_004 | Phục hồi file Pending ghi dở | FR09, FR15 |  |  | file chưa hoàn tất bị loại khỏi Pending hợp lệ (fake FS) |  |  | NATIVE: native_prompt07.log (fake reboot/ack/block marker; chưa SD HW) | NOT RUN |
| TC_NET_001 | Kết nối Wi-Fi thành công | FR05 | x |  | state connected khi có IP (fake) |  |  | NATIVE: native_prompt05.log (có IP fake; chưa AP/Cloud thật) | NOT RUN |
| TC_NET_002 | Wi-Fi sai mật khẩu hoặc không có AP | FR05, NFR02, NFR04 |  |  | timeout/backoff khi không có IP (fake) |  |  | NATIVE: native_prompt05.log (timeout/backoff/jitter; chưa AP/SD thật) | NOT RUN |
| TC_NET_003 | Mất Wi-Fi khi đang giám sát | FR05, FR09, NFR04 |  |  | mất IP không chặn local loop (logic) |  |  | NATIVE/MOCK: offline→Pending; chưa AP/SD HW | NOT RUN |
| TC_NET_004 | Tự kết nối lại Wi-Fi | FR05, FR10 | x |  | reconnect và retry (fake) | S24 |  | NATIVE/MOCK: retry/replay sau lỗi tạm; chưa reconnect HW/Cloud | NOT RUN |
| TC_CLOUD_001 | Firebase lưu ảnh và metadata thành công | FR07 | x |  |  | S01 | D19 (Durable Outbox) | NATIVE/MOCK: Firebase ingress mock; chưa Cloud thật | NOT RUN |
| TC_CLOUD_002 | Firebase lỗi tạm thời, Supabase thành công | FR08 | x |  |  | S02, S11–S14 |  | NATIVE/MOCK: Firebase 503→Supabase; chưa Cloud thật | NOT RUN |
| TC_CLOUD_003 | Firebase upload ảnh OK nhưng metadata lỗi | FR07, FR08 | x |  | phân loại ACK chưa đủ | S16 |  | NATIVE/MOCK: partial image/metadata, hai provider có cùng ID; chưa Cloud thật | NOT RUN |
| TC_CLOUD_004 | Cả Firebase và Supabase đều lỗi | FR08, FR09 | x |  |  | S03 |  | NATIVE/MOCK: hai Cloud 503→Pending fake FS; chưa SD/Cloud thật | NOT RUN |
| TC_CLOUD_005 | Xác thực bị từ chối | FR07, NFR06 | x |  |  | S05, S06, S22 |  | NATIVE/MOCK: 401/403/429; chưa token thật | NOT RUN |
| TC_CLOUD_006 | TLS không hợp lệ | FR07, NFR06 | x |  | TLS guard/fake wire, chưa ESP32 TLS | S23 |  | NATIVE/MOCK: guard CA/time + mock TLS S23; chưa TLS ESP32 | NOT RUN |
| TC_SYNC_001 | Đồng bộ Pending khi mạng trở lại | FR10 | x |  |  | S24 |  | NATIVE/MOCK: Pending replay sau lỗi tạm; chưa Cloud/SD thật | NOT RUN |
| TC_SYNC_002 | Mất ACK sau khi Cloud đã lưu | FR10 | x |  |  | S17, S18 |  | NATIVE/MOCK: lost ACK/retry cùng event_id, local ack marker; chưa Cloud thật | NOT RUN |
| TC_SYNC_003 | Backoff khi Cloud tiếp tục lỗi | FR10 | x |  | chuỗi backoff | S10, S12 |  | NATIVE: backoff/jitter/Retry-After/rollover; chưa thời gian board | NOT RUN |
| TC_SYNC_004 | Khôi phục hàng đợi sau reboot | FR10, FR15 | x |  | khôi phục hàng đợi (fake FS) |  |  | NATIVE: failover→Pending, NoConsumer gate; chưa power-loss HW | NOT RUN |
| TC_EVT_001 | Event ID duy nhất sau reboot | FR11 |  |  | ID duy nhất qua reboot |  |  | NATIVE: native_prompt04.log (epoch fake NVS; chưa reset board/ảnh thật) | NOT RUN |
| TC_EVT_002 | Đồng bộ NTP và thời gian sự kiện | FR11 |  | x |  |  |  | — | NOT RUN |
| TC_EVT_003 | Chưa đồng bộ NTP sau khởi động | FR11 |  |  | timestamp null/time_valid/NTP fake |  |  | NATIVE: native_prompt05.log (fake NTP/rollback, timestamp event; chưa NTP/HW) | NOT RUN |
| TC_CFG_001 | Đổi Arm/Disarm từ xa | FR06, FR13 | x | x | áp dụng JSON/version cục bộ | config + heartbeat |  | NATIVE/MOCK: native_prompt08.log, remote_mock_prompt08.log (chưa Cloud/App) | NOT RUN |
| TC_CFG_002 | Cấu hình không hợp lệ hoặc phiên bản cũ | FR13 | x |  | validate schema/range/version/conflict | S21 |  | NATIVE/MOCK: version/schema/range/conflict + S21; chưa Cloud thật | NOT RUN |
| TC_CFG_003 | Khôi phục cấu hình khi offline sau reboot | FR06, FR15 |  |  | last-known-good và lỗi dữ liệu (fake NVS) |  |  | NATIVE: last-known-good, reboot fake NVS; chưa NVS HW | NOT RUN |
| TC_CMD_001 | Lệnh test còi và test ảnh hợp lệ | FR12 | x |  | parse/ledger/ACK lệnh test (chưa GPIO/camera HW) | commands + ack |  | NATIVE/MOCK: parse/expiry/ledger/ACK; GPIO12 khóa, chưa camera/Cloud thật | NOT RUN |
| TC_CMD_002 | Lệnh trùng hoặc hết hạn | FR12 | x |  | chống trùng/hết hạn lệnh | S19, S20 |  | NATIVE/MOCK: duplicate/lost ACK/reboot in-progress; chưa NVS/Cloud thật | NOT RUN |
| TC_APP_001 | Heartbeat và trạng thái thiết bị | FR14 | x | x | payload heartbeat (chưa App) | heartbeat | D20 (ngưỡng offline) | NATIVE/MOCK: heartbeat applied snapshot và received_at; chưa App/Cloud thật | NOT RUN |
| TC_APP_002 | Push cảnh báo đúng cấu hình | FR13 | x | x | notify theo cấu hình |  |  | NATIVE: notify theo cấu hình | NOT RUN |
| TC_PWR_001 | Ngắt adapter, UPS duy trì thiết bị | NFR07 nguồn/UPS |  |  |  |  | D10 (pin) | — | NOT RUN |
| TC_PERF_001 | Đo độ trễ phát hiện và cảnh báo | NFR01, NFR08 độ trễ | x | x |  |  |  | — | NOT RUN |
| TC_PERF_002 | Hàng đợi đầy khi nhiều sự kiện | NFR03 tài nguyên/queue |  |  | queue đầy |  |  | NATIVE: queue/handoff/replay batch1; chưa tải FreeRTOS/HW/SD | NOT RUN |
| TC_SEC_001 | Bảo vệ bí mật và dữ liệu ảnh | NFR06, NFR09 bảo mật | x |  |  |  |  | BUILD/NATIVE: không secret trong firmware, CA/time guard; chưa kiểm bucket/board | NOT RUN |

## 4. Đối chiếu docx 13.1 (TC01–TC20) → TC-ID Excel

| docx | TC-ID Excel |
|---|---|
| TC01 | TC_SEN_001, TC_SEN_002 |
| TC02 | TC_SEN_003 |
| TC03 | TC_SEN_004, TC_SEN_005 |
| TC04 | TC_ALM_001 |
| TC05 | TC_ALM_002 |
| TC06 | TC_ALM_004, TC_ALM_005 |
| TC07 | TC_CAM_001, TC_SD_001 |
| TC08 | TC_CLOUD_001 |
| TC09 | TC_CLOUD_002 |
| TC10 | TC_CLOUD_004 |
| TC11 | TC_NET_003 |
| TC12 | TC_SYNC_001, TC_NET_004 |
| TC13 | TC_SYNC_002 |
| TC14 | TC_SD_003 |
| TC15 | TC_CFG_003, TC_SYNC_004 |
| TC16 | TC_PWR_001 |
| TC17 | TC_CFG_001 |
| TC18 | TC_CMD_001, TC_CMD_002 |
| TC19 | TC_CAM_002 |
| TC20 | TC_SEN_006, TC_PERF_002 |

## 5. Đối chiếu thực thi Prompt 09

- `python -I scripts/gen_traceability.py`: 49 TC, 15 FR; FR14 chỉ 1 TC; 5 TC chỉ NFR. Bản 49 hàng đọc trực tiếp Excel và ghi Precondition/Expected nguyên văn: `docs/testing/PROMPT09_49_TC_EVIDENCE.md`.
- Mức thành phần đã chạy: BUILD production/HW profile; NATIVE 112/112; Mock Server 27/27; Adapter 10/10; Sync 8/8; Remote 9/9. 49 TC nghiệm thu vẫn NOT RUN vì thiếu board, staging Cloud/App và quyết định còn OPEN/PROVISIONAL.
- FR10/FR15: fault injection xác nhận P09-DEF-01 (marker ACK dở); FR12: static review xác nhận P09-DEF-02 (lệnh quá hạn khi chờ queue). Đây không phải kết quả FAIL của Steps Excel trên HW.
- NFR01/NFR08 chưa đo t0–t4; NFR03 chưa đo heap/PSRAM/stack/queue trên board; NFR06/NFR09 chưa kiểm chứng TLS/token/bucket/ảnh thật. Xem checklist `docs/testing/PROMPT09_HW_E2E_CHECKLIST.md`.

## 6. Đối chiếu Prompt 10 — Final Audit

- Generator được chạy lại: 49 TC, 15 FR; evidence generator xác nhận 49 dòng trace và hash Excel gốc, log `artifacts/test_logs/traceability_prompt10.log`, `artifacts/test_logs/evidence_prompt10.log`. Sau generator, phụ lục đối chiếu P09/P10 được ghi lại vì generator tạo lại toàn bộ tài liệu này.
- Regression mới: build hai profile SUCCESS, Native 112/112, Mock Server 27/27, Adapter 10/10, Sync 8/8, Remote 9/9. Bằng chứng chỉ ở mức BUILD/NATIVE/MOCK. 49/49 TC nghiệm thu giữ **NOT RUN**, không suy ra PASS/FAIL từ Mock hoặc test thành phần.
- FR10/FR15 liên quan P09-DEF-01: Native fault injection tái hiện trạng thái ACK cục bộ bị kẹt; FR12 liên quan P09-DEF-02: đường mã thiếu kiểm expiry trước side effect. Cả hai defect OPEN, chưa có kiểm thử HW/Cloud/App chứng minh hành vi thực tế.
- FR14 chỉ có TC_APP_001; NFR01/NFR08 chưa đo t0–t4, NFR03 chưa profiling trên board, NFR06/NFR09 chưa kiểm TLS/token/bucket/App thật. Chưa đủ điều kiện release production; xem `docs/reports/PROMPT10_FINAL_AUDIT_REPORT.md`.

## 7. Đối chiếu Prompt 11 — Bug Fixing

- FR10/FR15, TC_SYNC_001/002/004 và TC_SD_004: P09-DEF-01 được sửa ở mức code/Native bằng marker `.ack.tmp`, readback, quarantine marker hỏng sau ACK Cloud mới hợp lệ; không xóa `.ready`/JPEG/JSON. Xem `docs/reports/PROMPT11_BUG_FIX_REPORT.md` cho log thực tế. Mất điện trên SD thật chưa kiểm chứng.
- FR12, TC_CMD_001/002: P09-DEF-02 được sửa ở mức code/Native bằng deadline UTC và monotonic qua control/capture queue, kiểm lại trước side effect; Cloud/board/App thật còn BLOCKED. O-007 và D-019 vẫn PROVISIONAL/OPEN.
- Các bằng chứng Prompt 09/10 ở trên là lịch sử, không đổi thành kết quả nghiệm thu. 49/49 TC Excel vẫn NOT RUN; không có PASS/FAIL nghiệm thu từ Build/Native/Mock.
