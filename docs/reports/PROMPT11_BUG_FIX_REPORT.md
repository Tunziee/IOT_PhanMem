# Prompt 11 — Bug Fixing, Documentation & Regression

Ngày 05/12/2026 (Asia/Saigon). Workspace `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`. Báo cáo này ghi kết quả **BUILD/NATIVE/MOCK** trên máy tính; không có board, microSD vật lý, Cloud/App thật hoặc nghiệm thu sản phẩm. Hai defect được người dùng cho phép sửa; các quyết định OPEN/PROVISIONAL vẫn nguyên trạng. Không upload, Cloud production, commit hoặc push.

## 1. Phạm vi sửa lỗi

Sửa P09-DEF-01 (ACK Pending ghi dở), P09-DEF-02 (command hết hạn sau queue), đồng bộ README/Architecture/API Contract, ổn định generator traceability, retest và regression. Giữ Firebase→Supabase→microSD, Cloud-first, GPIO12/13 và App DoorGuard; không bật Durable Outbox hoặc provisioning giả.

## 2. Phiên bản mã nguồn

Git HEAD `c2e9b35300b376ad5626a937629b3b3bab9bc353`. Trước sửa, working tree đã dirty với nhiều thay đổi PRE-01–P10 (15 file tracked trong `git diff --stat`, 868 insertions/298 deletions, cộng untracked). Không reset/clean hoặc ghi đè công việc cũ. `git diff --check` sau sửa exit 0; có cảnh báo Git CRLF→LF cho vài file, không phải lỗi whitespace. `CLAUDE.md` và tài liệu gốc Word/PPTX/Excel không sửa.

## 3. Danh sách file thay đổi Prompt 11

Mã: `src/storage/PendingStore.h/.cpp`; `src/services/RemoteControl.h/.cpp`, `CaptureWorker.h/.cpp`, `EventRuntime.h/.cpp`; `src/network/NetworkRuntime.h/.cpp`; `src/main.cpp`; `include/config.h`. Test: `test/test_native_storage/test_main.cpp`, `test/test_native_sync/test_main.cpp`, `test/test_native_remote_control/test_main.cpp`, `test/test_native_event_pipeline/test_main.cpp`. Generator: `scripts/gen_traceability.py`, thêm `docs/testing/TRACEABILITY_APPENDICES.md`. Tài liệu: `README.md`, `docs/architecture/ARCHITECTURE.md`, `docs/API_CONTRACT.md`, `docs/CLOUD_INTEGRATION_REQUEST.md`, `docs/DECISIONS.md`, `docs/IMPLEMENTATION_STATUS.md`, `docs/RISK_REGISTER.md`, `docs/REQUIREMENTS_TRACEABILITY.md`, `docs/testing/PROMPT09_DEFECTS.md`, `docs/testing/PROMPT11_FIX_BACKLOG.md`, báo cáo này. Log mới `artifacts/build_logs/build_15_*.log`, `artifacts/test_logs/*prompt11.log`. Không sửa `platformio.ini`, pinout hoặc Excel gốc trong P11.

## 4. Root Cause P09-DEF-01

`PendingStore::acknowledge` ghi thẳng `.ack`. Partial write để file hỏng hiện hữu; lần retry `acknowledged()` false nhưng `exists(.ack)` true, nên trả `Corrupt` mãi. `SyncManager::replayOne` vẫn gửi cùng `event_id` sau backoff; Cloud commit và local ACK là hai trạng thái khác nhau. File `.ready`/JPEG/JSON không bị xóa trong đường lỗi. Liên quan FR10/FR15, TC_SYNC_001/002/004, TC_SD_004, R-44/D-018.

## 5. Phương án sửa P09-DEF-01

Sau `SyncDisposition::Synced` (Cloud ACK đủ đúng ID/provider do CloudAdapter xác minh), `PendingStore` ghi `.ack.tmp`, `SDStorage::writeNew` flush/close và kiểm byte count/size, sau đó đọc lại **nội dung**, renameNew thành `.ack`, rồi đọc lại marker đã commit. `.ack` hợp lệ cùng provider là idempotent; hợp lệ khác provider là xung đột và không bị ghi đè. Marker `.ack` hỏng hoặc `.ack.tmp` cũ được rename sang `.bad0`…`.bad15` khi có ACK Cloud **mới**; hết slot/rename/read/write lỗi thì fail-closed. Không xóa `.ready`/JPEG/JSON hoặc thay failover. Giới hạn 16 slot tập trung ở `config.h` (P-030 PROVISIONAL). FAT rename và power-loss atomicity chưa được tuyên bố.

## 6. Before/After Evidence P09-DEF-01

Before Fix mới: `artifacts/test_logs/def01_before_prompt11.log`, 18/18, test cũ `test_partial_local_ack_marker_stays_unrecoverable_after_retry` PASS **vì tái hiện đúng lỗi**. After Fix: `def01_storage_final_prompt11.log` 17/17 và `def01_sync_final_prompt11.log` 18/18, exit 0; test sync mới `test_partial_local_ack_marker_recovers_after_valid_cloud_retry` xác nhận lần đầu LocalAckFailed, sau backoff Cloud được gọi lại cùng ID, local ACK hoàn tất và Pending gốc còn nguyên. Các test storage fault injection kiểm partial temp, marker hỏng, quarantine/rename/readback fail, full card, reboot, idempotence và provider conflict. Chưa có bằng chứng độ bền byte trên SD vật lý.

## 7. Root Cause P09-DEF-02

`CommandManager::accept` so `expires_at` khi nhận rồi lưu IN_PROGRESS. `ControlRequest` cũ không mang deadline; `main.cpp` và remote capture queue không kiểm lại trước `buzzer.start()`/camera driver. Queue/scheduler chậm có thể làm lệnh hết hạn mà vẫn có side effect. Liên quan FR12, TC_CMD_001/002, R-49/R-52 và O-007/D-019.

## 8. Phương án sửa P09-DEF-02

`CommandDeadline` là struct trivially copyable, mang command/device ID, fingerprint, UTC expiry, thời điểm nhận `millis` và thời gian còn lại **bảo thủ** theo monotonic. `CommandManager::checkExecution` là logic production thuần dùng ở network task trước enqueue, control loop sau dequeue và ngay trước còi/remote enqueue, capture worker sau dequeue và trước `camera.begin/capture`. Guard đòi trusted UTC, không chấp nhận rollback trước UTC lúc nhận, dùng phép trừ `uint32_t` cho rollover, so cả UTC lẫn monotonic để rollback không kéo dài hiệu lực. Applied Armed/buzzer_enabled, `hardwareEnabled()`, identity và capture_allowed vẫn được kiểm tại điểm thực thi. Lệnh bị từ chối không gọi side effect; `CaptureWorker::Aborted` không handoff ảnh/metadata giả. Network task ghi outcome REJECTED và mã lỗi vào ledger trước ACK cho lệnh đã được nhận; duplicate/lost ACK không enqueue lại. Các error_code mới là PROVISIONAL; không tự chốt O-007.

## 9. Before/After Evidence P09-DEF-02

Before Fix mới: `artifacts/test_logs/def02_before_prompt11.log`, 13/13 PASS chỉ chứng minh expiry lúc **nhận**, đường lỗi sau queue được xác nhận bằng source. After Fix: `def02_remote_final_prompt11.log` 16/16, `def02_pipeline_after_prompt11.log` 14/14, full Native 122/122. Fake-clock tests gọi đúng `CommandManager::checkExecution` mà production dùng; assertion trực tiếp side-effect counter = 0 cho expiry, clock invalid/rollback và policy block. Test capture abort xác nhận driver call = 0 và Cloud handoff = 0. Build xác nhận đường `NetworkRuntime`/`main`/`EventRuntime` với FreeRTOS, nhưng chưa có board scheduler/driver timing. Không cưỡng chế hủy camera đã vào driver; outcome trường hợp hoàn tất sau deadline/Disarm vẫn cần O-007.

## 10. Các test bổ sung

Baseline P10 112 Native; P11 thêm 10 test thành **122**: storage +6, remote +3, event pipeline +1. Test cũ chứng minh DEF-01 được đổi assertion theo hành vi phục hồi; log Before Fix giữ nguyên. Tình huống đã phủ trong Native/Mock gồm partial ACK, stale temp sau reset, rename/readback/full card, dữ liệu gốc không đổi, same ID, provider conflict; intake/queue-boundary guard, exact expiry, trusted UTC mất/rollback, millis rollover, DISARMED/hardware gate qua code/build, duplicate/reboot/lost ACK, queue full và camera failure qua suite hiện hữu. Không tuyên bố đã fault inject mọi cutpoint của FAT/FreeRTOS trên board. Một số retest cấp hệ thống (quarantine exhaustion, SD mất kết nối giữa rename, reset vật lý từng bước, queue scheduling đồng thời, NTP drift đúng lúc driver bắt đầu) còn cần fixture/board và QC độc lập.

## 11. Retest Result

`pio test -e native -f test_native_sync`: **18 PASS, 0 FAIL, 0 SKIP**, log `artifacts/test_logs/def01_sync_final_prompt11.log`. `pio test -e native -f test_native_remote_control`: **16 PASS, 0 FAIL, 0 SKIP**, `def02_remote_final_prompt11.log`. Storage fault injection **17/17**, event pipeline **14/14**. Các log retest exit 0. Test P09 cũ PASS do tái hiện defect đã được thay bằng test mong đợi recovery; không đổi assertion chỉ để đạt PASS.

## 12. Regression Result

Full Native **122/122**, 0 FAIL/SKIP; Mock Server 27/27, Adapter 10/10, Sync 8/8, Remote 9/9, tổng Mock/Integration **54/54**, 0 FAIL/SKIP. Tất cả exit 0. Retest không dùng Cloud production. `git diff --check` exit 0; static review không thấy đường wait cycle mới giữa network và capture worker. Không có bằng chứng runtime heap/PSRAM/stack/race trên board.

## 13. Build Result

PowerShell (chạy trong workspace; không upload):

```powershell
& 'C:\Users\tayb1\.platformio\penv\Scripts\pio.exe' run -e esp32cam
& 'C:\Users\tayb1\.platformio\penv\Scripts\pio.exe' run -e esp32cam_hw_test
```

Cả hai SUCCESS, exit 0. Log `artifacts/build_logs/build_15_prompt11.log`, `build_15_hw_test_profile.log`; `firmware.bin` sinh thật trong `.pio/build/<environment>/`. Package vẫn `platformio/espressif32@7.1.3`, Arduino ESP32 `4.20017.260907`, Xtensa `8.4.0+2021r2-patch5`.

## 14. Native Test Result

Chỉ phiên Terminal Native đặt WinLibs POSIX UCRT `mingw64\bin` lên PATH: `$env:PATH='C:\Users\tayb1\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin;'+$env:PATH`. Sau đó chạy `& 'C:\Users\tayb1\.platformio\penv\Scripts\pio.exe' test -e native` và hai lệnh `-f` mục 11. **122 PASS, 0 FAIL/SKIP**, 12 suite, exit 0; `artifacts/test_logs/native_prompt11.log`. Không thay môi trường PATH vĩnh viễn hoặc chép DLL.

## 15. Mock/Integration Test Result

Các lệnh chính xác `python -I -m unittest discover -s tools/mock_cloud/tests -v`, `python -I tools/cloud_adapter_integration/test_adapter_mock.py`, `python -I tools/sync_integration/test_sync_mock.py`, `python -I tools/remote_control_integration/test_remote_mock.py`. Kết quả lần lượt **27/27, 10/10, 8/8, 9/9**, exit 0. Log `artifacts/test_logs/{mock_cloud,cloud_adapter_mock,sync_mock,remote_mock}_prompt11.log`. Bốn bộ chạy trên localhost, không kiểm TLS ESP32/Cloud thật.

## 16. RAM, Flash và firmware size

| Profile | P10 RAM/Flash/bin (byte) | P11 RAM/Flash/bin (byte) | Chênh |
|---|---|---|---|
| `esp32cam` | 54.880 / 1.131.177 / 1.137.760 | 54.888 / 1.133.577 / 1.140.160 | +8 / +2.400 / +2.400 |
| `esp32cam_hw_test` | 55.144 / 1.131.557 / 1.138.128 | 55.152 / 1.133.997 / 1.140.576 | +8 / +2.440 / +2.448 |

Đây là RAM tĩnh/build, không phải heap/PSRAM/stack/sockets lúc chạy. Queue item `ControlRequest`/`RemoteRequest` tăng do `CommandDeadline`; kích thước, high-water và thời gian scheduling thực còn NOT VERIFIED. `CameraFrame` vẫn RAII, không thêm JPEG vào queue; không thấy đường double-free mới qua source/Native, nhưng chưa có sanitizer/board profiling.

## 17. Tài liệu đã cập nhật

`README.md` nêu module/command/giới hạn hiện tại; `docs/architecture/ARCHITECTURE.md` thay mô tả 5 task cũ bằng Arduino control loop + capture/network task và queue thực; `docs/API_CONTRACT.md` bỏ mâu thuẫn server_time/NTP và mô tả marker/deadline PROVISIONAL; `docs/CLOUD_INTEGRATION_REQUEST.md` làm rõ câu hỏi expiry/error_code cho nhóm Cloud/App; `docs/DECISIONS.md` thêm P-030, giữ D-018/D-019/O-007 chưa duyệt. Hồ sơ defect, status, risk, traceability và backlog được cập nhật, không sửa tài liệu tham chiếu gốc.

## 18. Kết quả Traceability Generator

`python -I scripts/gen_traceability.py` chạy **hai lần**, đều exit 0 và tạo cùng SHA-256 `f0115cb23cc29b22c5c5862bea9ec35f1f722e65d857114e5c1a1a4258ff5361` của output; `docs/testing/TRACEABILITY_APPENDICES.md` là nguồn phụ lục P09/P10/P11 nên không mất/nhân đôi. `python -I scripts/gen_prompt09_evidence.py` exit 0: 49 Excel TC và 49 trace rows. Workbook gốc SHA-256 trước/sau `8c41e154b902788993ce3ada8045f5ba2b8dcccdf310e0a682c99691eef21b96`, không sửa TC-ID/Precondition/Steps/Expected. Mapping 15 FR, 9 NFR, 49 TC; FR14 vẫn phủ mỏng một TC. Log `artifacts/test_logs/{traceability,traceability_repeat,evidence}_prompt11.log`.

## 19. Trạng thái từng defect

| ID | Severity/Priority | Mức xác minh | Status P11 | Lý do chưa CLOSED |
|---|---|---|---|---|
| P09-DEF-01 | Medium/P2 | BUILD/NATIVE/MOCK | **RESOLVED** ở mức phát triển | Chưa QC độc lập, SD/FAT/power-loss thật, D-018/P-030 retention |
| P09-DEF-02 | Medium/P2 | BUILD/NATIVE/MOCK | **RESOLVED** ở mức phát triển | Chưa QC độc lập, GPIO/camera/FreeRTOS/Cloud/App thật; O-007 outcome in-flight |

Không có bằng chứng thay Severity/Priority. RESOLVED chỉ nói code và retest trong phạm vi cho phép; không phải nghiệm thu sản phẩm.

## 20. Rủi ro còn tồn tại

R-44 vẫn OPEN về FAT rename/power loss, marker `.blocked` chưa phục hồi tự động, 16 slot `.badN`/retention; R-49/R-52 về queue timing và camera đã vào driver; R-48 ledger 16 slot, no eviction/NVS wear/reboot; R-20 cửa sổ mất dữ liệu Cloud-first; R-01/02/03 GPIO12/13; R-37/38/42/45 heap/PSRAM/stack/SD scan/TLS. Raw pointer `CloudEndpoint` chưa có caller production nhưng phải xử lý lifetime khi provisioning. Không tự kết luận deadlock hoặc leak chỉ từ static review.

## 21. Danh sách blocker

HW: chưa có xác minh board/COM, GPIO12 active level/strap, GPIO13/SD D3, camera OV2640, PSRAM, SD_MMC 1-bit, nguồn/UPS, NVS và FreeRTOS runtime. Cloud/App: chưa có Firebase/Supabase ingress staging, CA PEM, per-device token, Cloud device_id và ánh xạ local ID, caller production `configureCloud()`, schema/ACK/upsert/dedup, command permission/retention, bucket ảnh private, FCM và DoorGuard. `docs/CLOUD_INTEGRATION_REQUEST.md` có 28 mục chưa bàn giao. Không phân loại các blocker này thành product defect mới.

## 22. Quyết định OPEN/PROVISIONAL

D-008 thứ tự nguồn; D-018 marker/cleanup; D-019 control/ACK; P-004 Disarmed capture; P-014 config authority; P-029 ledger 16 slot; P-030 quarantine 16 slot; O-001 BOOT_OPEN, O-003 Durable Outbox (vẫn tắt), O-006 cross-cloud dedup, O-007 quyền lệnh/expiry và outcome khi camera đã bắt đầu. Error_code mới và `server_time`/NTP cần nhóm Cloud/App xác nhận. Không tự chuyển trạng thái thành APPROVED.

## 23. Trạng thái 49 Test Case nghiệm thu

**49/49 NOT RUN, 0 PASS/FAIL nghiệm thu.** Native/Mock bổ sung là bằng chứng thành phần cho TC_SYNC_001/002/004, TC_SD_004, TC_CMD_001/002; không đáp ứng đầy đủ precondition/Steps của workbook gốc. 22 kịch bản HW/E2E ở `docs/testing/PROMPT09_HW_E2E_CHECKLIST.md` vẫn chờ board, staging Cloud và App. Excel gốc giữ nguyên 7 cột/Expected.

## 24. Release Readiness Matrix

| Mức | Trạng thái | Bằng chứng | Điều kiện còn thiếu |
|---|---|---|---|
| SOURCE READY | PARTIAL | Hai defect có fix và retest, tài liệu/generator đồng bộ | Quyết định PROVISIONAL/OPEN, Cloud provisioning/ID, release snapshot |
| BUILD READY | YES (build only) | Hai profile SUCCESS, bin thật | Boot/driver trên board chưa kiểm |
| NATIVE READY | YES (host logic) | 122/122 | FreeRTOS/SD/NVS/driver thật chưa đo |
| MOCK READY | YES (localhost draft) | 54/54 | Contract production chưa duyệt |
| HARDWARE READY | NO | Checklist còn NOT RUN | GPIO12/13, camera/SD/NVS/UPS và board |
| CLOUD READY | NO | Chỉ Mock | Endpoint/CA/token/ID/schema/ACK và staging thật |
| APP READY | NO | Không có kết quả App/FCM | DoorGuard, quyền ảnh, push/dedup |
| END-TO-END READY | NO | 49 TC NOT RUN | Board→Cloud→App, t0–t4 và power-loss |
| PRODUCTION READY | **NO** | Build/Native/Mock mức thành phần | HW/Cloud/App/E2E và QC độc lập |

## 25. Điều kiện chuyển sang Prompt 12

Gate phát triển P11 đạt trong **phạm vi BUILD/NATIVE/MOCK**, với hai defect RESOLVED ở mức này; dừng trước Prompt 12 để người dùng xem xét. QC độc lập cần đọc log Before/After, chạy lại fault injection và kiểm tra các cutpoint chưa phủ, xác nhận error_code/quyền command với Cloud/App, rồi thử SD/FAT/NVS/camera/GPIO/FreeRTOS trên board khi đủ điều kiện. Prompt 12 mới được bắt đầu theo chỉ đạo riêng; CLOSED và production release phải chờ QC và 49 TC nghiệm thu có bằng chứng.
