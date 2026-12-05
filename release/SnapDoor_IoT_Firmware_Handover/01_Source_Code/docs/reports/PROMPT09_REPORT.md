# Báo cáo Prompt 09 — Developer Testing SnapDoor IoT

Ngày: 04/12/2026 (Asia/Saigon). Workspace: `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`. Mốc này dừng ở gate Prompt 09; không upload board, không dùng Cloud thật/App, không commit/push. Prompt Pack và các tài liệu đính kèm được dùng làm nguồn yêu cầu dự án, không thay thế chỉ dẫn trực tiếp của người dùng. Git HEAD `c2e9b35300b376ad5626a937629b3b3bab9bc353`, working tree có nhiều thay đổi chưa commit từ các mốc trước và được giữ nguyên.

## 1. Phạm vi kiểm thử

Rà static code, build hai profile, Native, Mock Server, Adapter/Sync/Remote integration, fault injection, stress giả lập, regression và traceability FR01–FR15/NFR01–NFR09/49 TC. Đọc AGENTS.md, CLAUDE.md, Prompt Pack 09, thiết kế Word, slide tham khảo, báo cáo PRE-00/PRE-01/P02–P08, Requirements/Architecture/API/Decisions/Risk/Status/Traceability, toàn bộ nguồn/test và workbook gốc. Không thay tài liệu gốc hay 7 cột TC.

## 2. Môi trường kiểm thử

Windows/PowerShell; PlatformIO Core tại `C:\Users\tayb1\.platformio\penv\Scripts\pio.exe`; `espressif32@7.1.3`, Arduino ESP32 `4.20017.260907`, Xtensa toolchain `8.4.0+2021r2-patch5`, `native@1.2.1`, WinLibs GCC 16.2.0 POSIX UCRT. Python 3.12, `openpyxl` đọc Excel. Mock Cloud localhost, host adapter GCC. Đặt riêng PATH phiên thử: `$env:PATH='C:\Users\tayb1\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin;'+$env:PATH`. Không có `include/secrets.h`, board/COM, token/CA/endpoint production hoặc App để nghiệm thu. Mock không chứng minh TLS ESP32.

## 3. Baseline và phiên bản mã nguồn

Baseline P08: Native 109/109; Mock Server 27/27; Adapter 10/10; Sync 8/8; Remote 9/9; RAM 54.880 B, Flash 1.131.177 B, bin 1.137.760 B; 49 TC NOT RUN. Mã nguồn sản phẩm không sửa ở P09. Thêm 3 test Native vào `test/test_native_sync/test_main.cpp`; trạng thái cuối Native 112/112. `git status --short` được kiểm trước việc viết, không reset/clean.

## 4. Kết quả Static Code Review

Quét 60 file `src/` và `include/` (log `artifacts/test_logs/static_prompt09.log`). Không thấy lệnh `setInsecure()`, tắt brownout/watchdog hoặc hardcode secret đang thực thi; chuỗi `setInsecure()` xuất hiện duy nhất trong comment cấm của `secrets.example.h`. `configureCloud()` chỉ có định nghĩa/khai báo, không có caller production: Firebase/Supabase/remote control được build/link, nhưng fail-closed và không phát request production. `secrets.h` không tồn tại. Không kết luận thiếu bug chỉ từ quét chuỗi.

| Nhóm | Kiểm tra và giới hạn thực tế |
|---|---|
| Sensor/alarm | ISR đổi cờ/count, FSM debounce hai cạnh và timer unsigned rollover có Native; GPIO13/12 và boot strap chưa HW. AlarmPolicy giữ P-004/BOOT_OPEN chưa chốt. |
| Camera/SD | CameraFrame có release một lần, NULL/JPEG-size guard; SD 1-bit, `.tmp`→`.ready`, ACK/blocked sidecar. Marker `.ack` ghi dở không tự phục hồi: P09-DEF-01. Driver camera/SD thật chưa chạy. |
| Event/multitask | Event queue 8, remote capture queue 1, control request/result queue 2; control loop không gọi HTTP/SD/camera. `NetworkRuntime::submit` chờ semaphore `portMAX_DELAY` cho request/frame stack-owned; worker/transport stall có thể kéo dài, không có hard timeout được chứng minh. Frame gate ngăn replay song song với frame mới. |
| Network/HTTPS/time | CA/time/hostname guard, response-size/HTTP parser, close guard; DNS/TLS/socket framework có thể vượt budget 20 s. NTP holdover/rollback được test logic; chưa board. |
| Cloud/sync | Thứ tự Firebase→Supabase→SD, dừng sau ACK đủ, cùng event_id; D-018 dừng 400/404/409/413 là PROVISIONAL. CloudEndpoint chứa con trỏ raw; caller tương lai phải bảo đảm host/token/CA/ID sống suốt NetworkRuntime. Không có caller hiện tại nên ghi rủi ro ownership, chưa ghi defect runtime. |
| Remote/config | NVS ledger 16 slot, IN_PROGRESS trước side effect, duplicate/reboot và ACK được test Native/Mock; lệnh có thể hết hạn trong queue trước side effect: P09-DEF-02. Capture đã vào camera driver khi Disarm là R-52, chưa đo trên board. |

Rà `main.cpp`, các lớp hardware, services, network, cloud, storage và cả helper. Chưa đo race/priority inversion/heap/stack bằng board; kết luận static chỉ áp dụng đường mã được đọc.

## 5. Kết quả Build

`& 'C:\Users\tayb1\.platformio\penv\Scripts\pio.exe' run -e esp32cam`: SUCCESS, exit 0, log `artifacts/build_logs/build_13_prompt09.log`. `run -e esp32cam_hw_test`: SUCCESS, exit 0, log `artifacts/build_logs/build_13_hw_test_profile.log`. Không upload. Lần đầu build production trong sandbox bị `{Illegal System DLL Relocation}` tại `checkprogsize`, exit 1; chạy lại với quyền thực thi công cụ ngoài sandbox đạt exit 0, không đổi nguồn sản phẩm. Đây là lỗi môi trường công cụ, không phải product defect. Bin thực: 1.137.760 B và 1.138.128 B.

## 6. Native Unit Test

Lệnh: `& 'C:\Users\tayb1\.platformio\penv\Scripts\pio.exe' test -e native` sau khi thêm WinLibs `bin` vào PATH phiên Terminal. **112/112 PASS, 0 FAIL, exit 0**; 12 bộ test. Log `artifacts/test_logs/native_prompt09.log`. Native fake GPIO/NVS/FS/wire không chứng minh board hoặc Cloud thật.

## 7. Regression Test

Trước test mới, baseline được chạy lại 109/109. Sau 3 test mới, toàn bộ Native 112/112 và bốn bộ Mock integration vẫn đạt. Không xóa hoặc skip test. Mã nguồn sản phẩm không đổi nên build P09 giữ đúng số P08. Regression liên quan Sync riêng: `pio test -e native -f test_native_sync`, **18/18 PASS, exit 0**, log `artifacts/test_logs/native_sync_fault_prompt09.log`.

## 8. Mock Server Self-test

`python -I -m unittest discover -s tools/mock_cloud/tests -v`: **27/27 PASS, 0 FAIL, exit 0**; 24 scenario S01–S24 và test contract/TLS mock. Log `artifacts/test_logs/mock_cloud_prompt09.log`.

## 9. Cloud Adapter Integration

`python -I tools/cloud_adapter_integration/test_adapter_mock.py`: **10/10 PASS, 0 FAIL, exit 0**. Adapter host thật gọi Mock Cloud localhost; có partial commit, 401/403/409/413/429/5xx, invalid ACK, lost ACK, duplicate. Log `artifacts/test_logs/cloud_adapter_mock_prompt09.log`.

## 10. SyncManager Integration

`python -I tools/sync_integration/test_sync_mock.py`: **8/8 PASS, 0 FAIL, exit 0**. Firebase first, Supabase fallback, Pending/offline/replay, ACK lỗi trên localhost. Log `artifacts/test_logs/sync_mock_prompt09.log`.

## 11. Remote Control Integration

`python -I tools/remote_control_integration/test_remote_mock.py`: **9/9 PASS, 0 FAIL, exit 0**. Config, command, duplicate, 401, ACK/lost ACK, heartbeat qua Mock. Log `artifacts/test_logs/remote_mock_prompt09.log`.

## 12. Fault Injection Test

Ba bài Native mới dùng fake Cloud/SD có thể tái hiện: (a) `.ready` JPEG hỏng đứng trước Pending hợp lệ → `ReplayInvalid` rồi bản hợp lệ vẫn SYNCED; (b) 90 event với Cloud outcomes luân phiên; (c) `.ack` partial write → lần sau Cloud commit cùng ID nhưng local ACK `Corrupt`. Bài (c) xác nhận P09-DEF-01; test PASS vì kiểm tra đúng hành vi thực tế đã quan sát, không phải xác nhận sản phẩm đáp ứng yêu cầu. Fixture và assertion trong `test/test_native_sync/test_main.cpp`, log `native_sync_fault_prompt09.log`.

## 13. Stress Test giả lập

90 lượt `deliver()` liên tiếp, mẫu cố định `i % 3`: 30 Firebase ACK, 30 Firebase lỗi→Supabase ACK, 30 cả hai lỗi→Pending. Kiểm từng lần thứ tự call, disposition, Pending `.ready` và tổng counters; **90/90 vòng kiểm tra đạt trong 1 Unity test**. Không dùng RNG nên không cần seed; input được xác định bởi chỉ số 0–89. Đây là stress host không đo throughput, heap/PSRAM, watchdog hay độ bền ESP32-CAM.

## 14. Các test bổ sung

Mixed corrupt/valid Pending xác nhận record hỏng không cản record sau. Partial local ACK giữ `.ready` và JPEG, nhưng hiện bị kẹt trạng thái ACK. Native cũ đã bao phủ queue full/local alarm, timer/millis rollover, NTP rollback/holdover, bad JPEG/NULL frame, SD full/rename/reboot giả lập, HTTP status/size/partial, ledger full/reboot/duplicate. Chưa có test giải lập FreeRTOS scheduling thật, allocation failure PSRAM thực, DISARM trong camera driver, DNS/TLS ESP32, hay power-loss vật lý; checklist tiếp theo ghi rõ.

## 15. Defect đã xác nhận

| ID | Mức | Bằng chứng | Trạng thái |
|---|---|---|---|
| P09-DEF-01 | Medium/P2 | Native fault injection: marker `.ack` ghi dở; replay lại cùng ID vẫn `Corrupt`, Cloud bị gọi lại | OPEN; cần chính sách phục hồi D-018 |
| P09-DEF-02 | Medium/P2 | Đường mã `accept` kiểm expiry, queue không mang deadline, control loop không kiểm lại trước side effect | OPEN; cần chốt expired-in-queue/O-007 và test clock giả |

Chi tiết môi trường, precondition, steps, expected/actual, root cause và suggested fix: `docs/testing/PROMPT09_DEFECTS.md`. Không sửa mã nguồn sản phẩm ở mốc này vì các sửa đổi liên quan chính sách OPEN/PROVISIONAL; không đổi Expected Result Excel.

## 16. Rủi ro tiềm ẩn

R-20 cloud-first mất event/ảnh trong cửa sổ chưa ACK/.ready; R-37/42/45/49 về heap/PSRAM/stack/queue/scheduling; R-38 TLS/DNS/socket không có hard timeout; R-43/47 local ID khác Cloud ID và chưa provisioning; R-48 ledger đầy/NVS wear; R-52 Disarm khi camera đã chạy; CloudEndpoint raw pointer lifetime. Đây chưa phải defect xác nhận trên board. `docs/RISK_REGISTER.md` cập nhật bằng chứng P09.

## 17. Lỗi môi trường

Build trong sandbox đầu tiên exit 1 ở `checkprogsize` với Illegal System DLL Relocation; output tool đầu tiên không được giữ thành file vì lượt chạy thành công dùng cùng tên log. Lần tái hiện sau trong sandbox exit 1 sớm hơn do quyền `.platformio/.cache` (`artifacts/build_logs/build_13_sandbox_environment.log`). Build ngoài sandbox đạt exit 0 (`build_13_prompt09.log`). Các host adapter cần WinLibs DLL trong PATH phiên kiểm thử; đã đặt đúng thư mục `mingw64\bin`, không sửa PATH hệ thống. Không có board, Cloud/App hay `secrets.h`: blocker kiểm thử, không quy thành lỗi firmware.

## 18. Đối chiếu 15 FR, 9 NFR và 49 TC

| FR | Thành phần / TC | Bằng chứng mức P09 | Thiếu để nghiệm thu |
|---|---|---|---|
| FR01 | Sensor; SEN_001/002 | NATIVE | GPIO13/MC-38 |
| FR02 | Debounce/Event; SEN_002–007 | NATIVE | Timing HW, upload concurrency |
| FR03 | Camera; CAM_001–003 | NATIVE | JPEG thật, 50 ảnh, PSRAM |
| FR04 | Buzzer; ALM_001–006 | NATIVE/BUILD | GPIO12/driver/timer thật |
| FR05 | Wi-Fi; NET_001–004 | NATIVE | AP/reconnect board |
| FR06 | Arm/Disarm; CFG_001/003, ALM_002/005 | NATIVE/MOCK | App/Cloud/GPIO, P-004 |
| FR07 | Firebase; CLOUD_001/003/005/006 | NATIVE/MOCK | Firebase staging/TLS thật |
| FR08 | Supabase; CLOUD_002–004 | NATIVE/MOCK | Supabase staging/ACK |
| FR09 | SD; SD_001–004, NET_003, CLOUD_004 | NATIVE/MOCK | SD 1-bit + GPIO thực |
| FR10 | Replay; SYNC_001–004, NET_004 | NATIVE/MOCK; DEF-01 | SD/Cloud/reboot thật |
| FR11 | Event/time; EVT_001–003, CAM_002, SEN_006 | NATIVE | NVS/NTP/JPEG thật |
| FR12 | Remote test; CMD_001/002 | NATIVE/MOCK; DEF-02 | quyền/Cloud/GPIO/camera |
| FR13 | Config; CFG_001/002, ALM_003/004, APP_002 | NATIVE/MOCK | App/NVS/GPIO/FCM |
| FR14 | Heartbeat; APP_001 | NATIVE/MOCK; chỉ 1 TC | App/backend online/offline |
| FR15 | Restore; CFG_003, SYNC_004, SD_004 | NATIVE; DEF-01 | reboot NVS/SD thật |

| NFR | Bằng chứng / thiếu |
|---|---|
| NFR01 | Native nonblocking logic; chưa đo ≤2 s board |
| NFR02 | Static control loop không gọi HTTP/SD/camera; chưa đo FreeRTOS |
| NFR03 | Queue hữu hạn/build RAM; chưa đo heap/stack/PSRAM/long stress |
| NFR04 | Mock offline→Pending; chưa thử AP/SD thật |
| NFR05 | Event ID/status log trong code; chưa đối chiếu Serial/Cloud thật |
| NFR06 | Static CA/time guard, Mock TLS; chưa TLS/token/quyền thật |
| NFR07 | Không có số liệu mất dữ liệu/pin để cam kết; UPS chưa đo |
| NFR08 | t0–t4 chưa đo 20 lượt; median/max chưa có |
| NFR09 | Quét static không thấy hardcode secret; chưa audit private bucket/ảnh thật |

49 hàng TC với requirement/module/Precondition/Steps/Expected nguyên văn/mức/bằng chứng/thiếu/phụ thuộc/test bổ sung: `docs/testing/PROMPT09_49_TC_EVIDENCE.md` (SHA-256 Excel gốc được ghi ở đó). **49/49 NOT RUN nghiệm thu; 0 PASS/FAIL nghiệm thu**. `python -I scripts/gen_traceability.py` exit 0: 15/15 FR có TC; 49/49 TC có liên kết FR/NFR; FR14 phủ mỏng. Log `artifacts/test_logs/traceability_prompt09.log`.

## 19. Mức bao phủ kiểm thử thực tế

12/12 bộ Native đạt, 112/112 assertion Unity test case đạt; Mock server 27/27, adapter 10/10, sync 8/8, remote 9/9. Mapping requirement: 15/15 FR và 49/49 TC có liên kết, 38 TC có đường logic Native, 15 TC có đường Mock theo traceability (mức bằng chứng thành phần, không là tỷ lệ nghiệm thu). Không đo code/branch coverage bằng công cụ, nên không nêu phần trăm code coverage.

## 20. Kiểm thử HW/CLOUD/APP còn thiếu

Toàn bộ 49 TC cần board để nghiệm thu; trong đó Cloud/backend 21, App 6 theo traceability hiện có. Thiếu GPIO12/13 boot/active, camera JPEG và 50 lần capture, SD 1-bit đồng thời, NTP/TLS/Wi-Fi thật, Firebase/Supabase ACK, NVS/UPS/power-loss, Mobile App/FCM và 20 lần t0–t4. Bản 22 kịch bản thực thi: `docs/testing/PROMPT09_HW_E2E_CHECKLIST.md`.

## 21. Tài nguyên RAM và Flash

| Profile | RAM | Flash | firmware.bin |
|---|---:|---:|---:|
| Production | 54.880/327.680 B (16,7%) | 1.131.177/3.145.728 B (36,0%) | 1.137.760 B |
| HW test build | 55.144/327.680 B (16,8%) | 1.131.557/3.145.728 B (36,0%) | 1.138.128 B |

Build size không cho biết heap/PSRAM/TLS socket/stack high-water lúc chạy.

## 22. Quyết định OPEN/PROVISIONAL

D-008 ưu tiên tài liệu, D-018 failover/blocked/ACK/cleanup, D-019 control plane; P-001–P-029 thông số tạm gồm P-004 Disarmed capture; O-001 BOOT_OPEN, O-003 Durable Outbox (tắt), O-006 cross-cloud dedup, O-007 quyền lệnh khi Disarmed, O-002 thông số thiếu. Không mục nào được P09 chuyển thành APPROVED. Cloud/App phải xác nhận provisioning, identity, contract, ACL/FCM, retention và deadline lệnh; HW phải xác nhận GPIO/nguồn.

## 23. Checklist kiểm thử tích hợp thực tế

`docs/testing/PROMPT09_HW_E2E_CHECKLIST.md` theo thứ tự build/upload/Serial→MC-38→GPIO12/còi→camera→SD 1-bit cùng GPIO→Wi-Fi/NTP/TLS→Firebase→Supabase→offline/replay→config/command/App/FCM→UPS/performance. Mỗi hàng có công cụ đo, dữ liệu/ảnh/log/ID cần thu. Chưa thực thi.

## 24. Điều kiện chuyển sang Prompt 10

Gate P09 về Developer Testing trong phạm vi được phép: **đủ bằng chứng build/Native/Mock và traceability, còn 2 defect OPEN; nghiệm thu tích hợp chưa đạt**. Người dùng đánh giá P09 trước khi bắt đầu Prompt 10. Prompt 10 cần xử lý/định hướng P09-DEF-01/02 theo quyết định nghiệp vụ, cấp board/Cloud/App khi muốn nghiệm thu thật, xác nhận hardware/identity/API/retention; không giả PASS khi các điều kiện này chưa có. Không tự chuyển mốc.

## Lệnh và file P09 thay đổi

Lệnh đã chạy (PowerShell, PATH WinLibs phiên test như mục 2):

```powershell
& 'C:\Users\tayb1\.platformio\penv\Scripts\pio.exe' run -e esp32cam
& 'C:\Users\tayb1\.platformio\penv\Scripts\pio.exe' run -e esp32cam_hw_test
& 'C:\Users\tayb1\.platformio\penv\Scripts\pio.exe' test -e native
& 'C:\Users\tayb1\.platformio\penv\Scripts\pio.exe' test -e native -f test_native_sync
python -I -m unittest discover -s tools/mock_cloud/tests -v
python -I tools/cloud_adapter_integration/test_adapter_mock.py
python -I tools/sync_integration/test_sync_mock.py
python -I tools/remote_control_integration/test_remote_mock.py
python -I scripts/gen_traceability.py
python -I scripts/gen_prompt09_evidence.py
```

P09 sửa/thêm: `test/test_native_sync/test_main.cpp`, `scripts/gen_prompt09_evidence.py`, `docs/testing/PROMPT09_49_TC_EVIDENCE.md`, `docs/testing/PROMPT09_DEFECTS.md`, `docs/testing/PROMPT09_HW_E2E_CHECKLIST.md`, `docs/reports/PROMPT09_REPORT.md`, `docs/IMPLEMENTATION_STATUS.md`, `docs/RISK_REGISTER.md`, `docs/REQUIREMENTS_TRACEABILITY.md` và log mới trong `artifacts/build_logs/`, `artifacts/test_logs/`. `gen_traceability.py` cập nhật lại file traceability trước khi thêm mục P09; không sửa Excel/Word/pptx/CLAUDE.md, mã sản phẩm hay Git history.
