# Prompt 09 — Defect có bằng chứng

Môi trường: Windows, PlatformIO Native 1.2.1, WinLibs GCC 16.2.0, fake SD/Cloud; mã nguồn tại HEAD `c2e9b35300b376ad5626a937629b3b3bab9bc353` cộng thay đổi chưa commit. Mẫu `Bug_Report(5).xlsx` không có trong workspace nên dùng Markdown tạm. Hai mục dưới là lỗi mã/đường thực thi; chưa kết luận hành vi điện/Cloud thật.

## P09-DEF-01 — Marker ACK ghi dở làm replay không thể hoàn tất cục bộ

| Trường | Nội dung |
|---|---|
| Module | `PendingStore`, `SyncManager`, `SDStorage` |
| Liên quan | FR10, FR15; TC_SYNC_001/002/004, TC_SD_004 |
| Severity / Priority | Medium / P2 |
| Precondition | Pending `.ready` hợp lệ, Firebase trả ACK commit đầy đủ, thao tác ghi `.ack` bị gián đoạn sau khi tạo một phần file. |
| Steps | Native fixture `Repo::Fs` đặt `failWrite = writes + 1`; gọi `replayOne`, sau đó cho Cloud ACK lần hai và gọi lại sau backoff/scan. Lệnh: `pio test -e native -f test_native_sync`. |
| Expected | Không đánh dấu SYNCED khi marker hỏng; sau khi storage phục hồi có đường ghi ACK bền hoặc trạng thái phục hồi rõ ràng, không lặp gửi vô hạn. |
| Actual | Lượt đầu `LocalAckFailed/WriteFailed`; lượt sau cùng `event_id` được gửi lại Cloud nhưng `PendingStore::acknowledge` trả `Corrupt` vì file `.ack` đã tồn tại. Pending hợp lệ vẫn giữ, nhưng không có đường tự hoàn tất marker; replay lặp sau các chu kỳ. |
| Bằng chứng | `test_partial_local_ack_marker_stays_unrecoverable_after_retry` PASS trong `artifacts/test_logs/native_sync_fault_prompt09.log`; `src/storage/PendingStore.cpp` tại `acknowledge()` ghi thẳng `.ack`, rồi từ chối khi file tồn tại nhưng nội dung sai; `src/services/SyncManager.cpp` tại `replayOne()` lên lịch thử lại. |
| Root cause | Sidecar ACK thiếu commit nguyên tử và thiếu quy trình phục hồi marker hỏng. |
| Suggested fix | Thiết kế `.ack.tmp` → rename sau ghi/verify; định nghĩa cách xử lý marker hỏng, giữ nguyên `.ready`/JPEG/JSON, kiểm thử mất điện SD thật trước khi áp dụng. |
| Status | OPEN; chưa sửa vì cleanup/retention và khôi phục marker thuộc D-018 PROVISIONAL. R-44 đã nêu rủi ro, Prompt 09 thêm tái hiện lặp replay. |

## P09-DEF-02 — Lệnh có thể hết hạn trong queue trước khi có side effect

| Trường | Nội dung |
|---|---|
| Module | `CommandManager`, `NetworkRuntime`, control loop `main.cpp` |
| Liên quan | FR12; TC_CMD_001/002 |
| Severity / Priority | Medium / P2 |
| Precondition | NTP hợp lệ; lệnh được nhận sát `expires_at`; control task chưa tiêu thụ `control_requests_` trước thời điểm hết hạn. |
| Steps | Theo đường mã: `CommandManager::accept()` kiểm expiry và ghi IN_PROGRESS; `NetworkRuntime::controlTick()` xếp `ControlRequest` vào queue; hoãn control loop qua `expires_at`; control loop xử lý TEST_BUZZER hoặc TEST_CAPTURE. |
| Expected | Theo API Contract, lệnh chỉ thực thi khi chưa hết hạn; nếu quá hạn lúc thực thi, side effect bị từ chối. |
| Actual | `ControlRequest` chỉ chứa type/command_id/config_json, không mang deadline; `main.cpp` không kiểm lại UTC/expiry trước `buzzer.start()` hoặc `requestRemoteCapture()`. Có đường thực thi quá hạn khi scheduler/queue bị trễ. Chưa tái hiện trên board vì chưa được phép. |
| Bằng chứng | `src/services/RemoteControl.cpp` tại `CommandManager::accept`; `src/network/NetworkRuntime.cpp` tại `controlTick` nhánh Accepted; `src/main.cpp` tại xử lý ControlRequest; `docs/API_CONTRACT.md` mục Commands. Đây là xác nhận từ đường mã, không phải kết quả đo thời gian. |
| Root cause | Thời hạn chỉ được xét ở bước nhận, không được chuyển sang ranh giới thực thi. |
| Suggested fix | Sau khi chính sách expired-during-queue được nhóm chốt, mang deadline/timestamp tin cậy qua queue và kiểm trước side effect; xử lý ACK REJECTED/EXPIRED nhất quán, thêm test có clock giả và trễ queue. |
| Status | OPEN; chưa sửa vì thay đổi giao thức queue và chính sách lệnh cần được duyệt cùng O-007. |

## Phân biệt với rủi ro và blocker

- `R-52` (camera đã vào driver khi Disarm) là rủi ro quyền riêng tư cần thử HW, chưa gắn defect mới.
- Chưa provisioning Cloud, GPIO12 chưa xác minh và chưa có board là blocker nghiệm thu, không phải defect sản phẩm được kết luận bởi Prompt 09.
- Không sửa Expected Result/Actual/Status trong Excel gốc; 49 TC vẫn NOT RUN ở mức nghiệm thu.

## Cập nhật Prompt 11 — Developer retest (05/12/2026)

Hai mục P09 ở trên được giữ nguyên như **bằng chứng Before Fix**, không thay Actual lịch sử. Phạm vi sửa được người dùng cho phép ở Prompt 11; không có kết quả trên microSD/GPIO/Cloud/App thật.

| Defect | File changed / fix | After Fix evidence | Retest, residual risk và status |
|---|---|---|---|
| P09-DEF-01 | `src/storage/PendingStore.h/.cpp`, `include/config.h`, Native storage/sync test: `.ack.tmp` write/readback/rename/readback; marker hỏng/stale temp được quarantine không phá hủy sau Cloud ACK mới; marker provider xung đột fail-closed. | `artifacts/test_logs/def01_before_prompt11.log` tái hiện lỗi cũ; `def01_storage_final_prompt11.log`, `def01_sync_final_prompt11.log`, full Native/Mock/build trong báo cáo P11. | **RESOLVED ở mức BUILD/NATIVE/MOCK**, chưa CLOSED/QC; FAT rename khi mất điện, SD thật và chính sách retention/quarantine P-030/D-018 còn PROVISIONAL. |
| P09-DEF-02 | `RemoteControl.h/.cpp`, `NetworkRuntime.h/.cpp`, `EventRuntime.h/.cpp`, `CaptureWorker.h/.cpp`, `main.cpp`, Native remote/event test: deadline UTC + monotonic qua queue, guard ở điểm bắt đầu side effect, abort trước camera không handoff. | `artifacts/test_logs/def02_before_prompt11.log` xác nhận chỉ intake guard trước sửa; `def02_remote_final_prompt11.log`, Native event/full regression và build trong báo cáo P11. | **RESOLVED ở mức BUILD/NATIVE/MOCK**, chưa CLOSED/QC; chưa đo timing FreeRTOS/driver thật, thao tác camera đã vào driver trước khi hết hạn/Disarm thuộc O-007 OPEN. |

Severity/Priority vẫn Medium/P2; không có bằng chứng mới để thay mức. Các test Native mới kiểm tra bộ đếm side effect = 0 cho deadline/clock/policy bị từ chối, nhưng không thay 49 TC nghiệm thu gốc.
