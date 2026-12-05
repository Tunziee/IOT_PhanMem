# Prompt 12.1 — Hồ sơ Bug Report tạm thời

**TEMPLATE MISSING:** Không tìm thấy `Bug_Report(5).xlsx` trong workspace hoặc `docs/reference/`. Vì vậy chưa tạo `SnapDoor_IoT_Bug_Report.xlsx`, chưa thể xác nhận tên sheet/cột, định dạng, Severity/State validation, ô gộp hay công thức của mẫu. Hồ sơ Markdown này giữ đủ dữ liệu để chuyển sang mẫu khi được cung cấp; không tuyên bố đúng giao diện Excel. `Created by` và `Assigned to` của mẫu: **chưa được cung cấp, không tự điền tên cá nhân**.

## P09-DEF-01 — Pending ACK Recovery

| Trường | Nội dung |
|---|---|
| Defect ID / Title | `P09-DEF-01` — marker ACK ghi dở làm Pending không hoàn tất xác nhận cục bộ. |
| Defect Description / Module | `PendingStore`, `SDStorage`, `SDPendingRepository`, `SyncManager`. `acknowledge()` trước Prompt 11 ghi thẳng `.ack`; file ghi dở hiện hữu làm lần retry gặp `Corrupt` và replay cùng `event_id`. |
| Requirement / TC-ID | FR10, FR15; TC_SYNC_001, TC_SYNC_002, TC_SYNC_004, TC_SD_004. |
| Environment / Verification Level | Trước sửa: Native fake SD/Cloud trên Windows, source review; sau sửa và QC: BUILD/NATIVE/MOCK. Không có SD/FAT, Cloud hoặc board thật. |
| Precondition / Test Data | Pending hợp lệ có JPEG, JSON, `.ready`; Cloud đã commit và trả ACK hợp lệ cùng `event_id`; tạo marker `.ack` ghi dở trong fake FS. |
| Steps to reproduce trước sửa | 1. Lưu Pending hợp lệ. 2. Inject partial write của `.ack` sau Cloud ACK. 3. Reboot giả lập hoặc retry sau backoff. 4. Cho Cloud ACK lại cùng ID. 5. Kiểm tra local ACK và số lần replay. |
| Expected Result | Sau ACK Cloud đúng ID/provider, local ACK phục hồi có kiểm chứng; không công nhận marker hỏng, không mất JPEG/JSON/`.ready`, không retry nóng hoặc replay tiếp sau ACK hợp lệ. |
| Actual Result trước sửa | Test `test_partial_local_ack_marker_stays_unrecoverable_after_retry` **PASS vì tái hiện lỗi**: `.ack` hỏng vẫn chiếm tên, `acknowledged()` false, lần `acknowledge()` sau trả `Corrupt`; cùng ID được gửi lại. Không suy ra đã xảy ra trên thẻ thật. |
| Root Cause | Ghi trực tiếp sidecar `.ack` không có bước ghi tạm, readback và rename; trạng thái file hỏng chặn hoàn tất local ACK. Đã xác minh bằng source trước sửa và Native fake FS trong hồ sơ P09/P10/P11. |
| Before Fix Evidence | `artifacts/test_logs/def01_before_prompt11.log` 18/18, test tái hiện như trên; `docs/testing/PROMPT09_DEFECTS.md`, `docs/testing/PROMPT11_FIX_BACKLOG.md`. Log PASS nghĩa test tái hiện defect thành công, không nghĩa sản phẩm PASS. |
| Developer Fix / Suggested Fix | Đã triển khai `.ack.tmp` → kiểm nội dung → rename mới thành `.ack` → readback; marker hỏng/stale temp được quarantine không phá hủy sau ACK Cloud mới; provider xung đột fail closed. Giữ payload và failover. Source hiện tại: `src/storage/PendingStore.cpp:185–214`, `src/services/SyncManager.cpp:203`. Không đề xuất đổi logic trong phiên này; tiếp tục kiểm SD/FAT thật. |
| After Fix Evidence | `artifacts/test_logs/def01_storage_final_prompt11.log` 17/17 và `def01_sync_final_prompt11.log` 18/18; test `test_partial_local_ack_marker_recovers_after_valid_cloud_retry` PASS. |
| QC Retest Result | `artifacts/qc/prompt12/native_storage.log` 17/17, `native_sync.log` 18/18 và harness QC `qc_faults.log` 19/19 tổng harness: 16 slot quarantine đầy → `NoSpace`, marker hỏng không được công nhận, JPEG/JSON/`.ready` giữ nguyên; lỗi readback sau rename trả `ReadFailed` lần đầu nhưng marker hợp lệ được nhận sau reboot giả lập. PASS ở mức NATIVE cho cutpoint đã chạy. |
| Severity / Priority / State | **Medium / P2 / RESOLVED** trong phạm vi BUILD/NATIVE/MOCK; **chưa CLOSED** tổng thể. |
| Residual Risk | FAT rename/power loss, reset ở mọi cutpoint, thẻ đầy/lỗi lâu dài, retention/quarantine 16 slot và dedup backend chưa kiểm thực; D-018/P-030 còn PROVISIONAL. |
| Created by / Assigned to | Chưa có tên cá nhân hoặc phân công được cung cấp; để trống khi chuyển mẫu. |

## P09-DEF-02 — Expired Command Execution

| Trường | Nội dung |
|---|---|
| Defect ID / Title | `P09-DEF-02` — lệnh có thể hết hạn trong queue trước side effect. |
| Defect Description / Module | `CommandManager`/`RemoteControl`, `NetworkRuntime`, `main.cpp`, `EventRuntime`, `CaptureWorker`, `TimeService`. Trước sửa chỉ kiểm expiry lúc nhận; deadline không theo `ControlRequest`/`RemoteRequest` đến còi/camera. |
| Requirement / TC-ID | FR12; TC_CMD_001, TC_CMD_002. |
| Environment / Verification Level | Trước sửa: source path review và Native test intake trên Windows, không có tái hiện side effect board. Sau sửa/QC: BUILD/NATIVE/MOCK và fake clock. |
| Precondition / Test Data | NTP tin cậy; `TEST_BUZZER` hoặc `TEST_CAPTURE` hợp lệ, nhận sát `expires_at`; control hoặc capture queue bị trễ qua deadline. |
| Steps to reproduce trước sửa | 1. Gửi lệnh còn hạn để `accept()` ghi IN_PROGRESS. 2. Giữ request trong control/remote queue đến sau expiry. 3. Cho consumer chạy. 4. Theo đường mã cũ đến `buzzer.start()`/`camera.capture()` mà không có guard thời hạn. Đây là kịch bản đường mã; không có đo GPIO/camera trước sửa. |
| Expected Result | Kiểm trusted UTC, monotonic deadline, device ID và applied permission ngay trước side effect; lệnh hết hạn bị từ chối, không gọi còi/camera, không handoff giả; outcome bền trước ACK. |
| Actual Result trước sửa | `def02_before_prompt11.log` 13/13 chỉ xác minh expiry **lúc nhận**. P09/P10 source review cho thấy không mang deadline qua queue; do đó có đường thực thi quá hạn. Không ghi là lỗi đã tái hiện trên board. |
| Root Cause | `CommandManager::accept` kiểm thời hạn một lần; `ControlRequest`/`RemoteRequest` cũ không mang deadline và consumer không kiểm lại. |
| Before Fix Evidence | `docs/testing/PROMPT09_DEFECTS.md`, `docs/reports/PROMPT10_FINAL_AUDIT_REPORT.md`, `artifacts/test_logs/def02_before_prompt11.log`. Source trước sửa không còn là working tree hiện tại; bằng chứng trước sửa là hồ sơ đường mã, không phải log GPIO. |
| Developer Fix / Suggested Fix | `CommandDeadline` trivially copyable mang ID/fingerprint, UTC expiry, accepted `millis()` và thời gian còn lại; `checkExecution()` trước enqueue, sau dequeue, trước buzzer và camera begin/capture; chặn clock invalid/rollback, sai ID, policy. Source: `src/services/RemoteControl.cpp:146–198`, `src/network/NetworkRuntime.cpp:250–263`, `src/main.cpp:32,134`, `src/services/EventRuntime.cpp:59–86`. Không đổi mã trong phiên này. |
| After Fix Evidence | `artifacts/test_logs/def02_remote_final_prompt11.log` 16/16, `def02_pipeline_after_prompt11.log` 14/14; fake clock/side-effect counters trong Developer Test xác nhận không gọi driver/handoff với các lệnh bị từ chối. |
| QC Retest Result | `artifacts/qc/prompt12/native_remote.log` 16/16, `native_pipeline.log` 14/14; harness QC `qc_faults.log` kiểm ngay trước/đúng deadline monotonic, UTC đúng deadline, rollback, wrong device, policy block, duplicate và `millis()` rollover. PASS NATIVE cho decision/guard; harness QC không điều khiển GPIO/camera. |
| Severity / Priority / State | **Medium / P2 / RESOLVED** trong phạm vi BUILD/NATIVE/MOCK; **chưa CLOSED** tổng thể. |
| Residual Risk | Chưa kiểm FreeRTOS queue timing, NTP/NVS thật, GPIO12/camera thật. Camera đã vào driver không thể hủy ngay; outcome/permission O-007 còn OPEN. |
| Created by / Assigned to | Chưa có tên cá nhân hoặc phân công được cung cấp; để trống khi chuyển mẫu. |

## QC-DOC-01 — Outdated Workspace Path

| Trường | Nội dung |
|---|---|
| Defect ID / Title | `QC-DOC-01` — chỉ dẫn workspace hiện hành vẫn trỏ đến đường dẫn cũ. |
| Defect Description / Module | Documentation. **Vị trí đang dùng:** `CLAUDE.md:10` ghi “workspace chính thức `D:\DoAn_IoT`”; `docs/DECISIONS.md:15` vẫn giữ D-001 `ACCEPTED` với “Thư mục gốc dự án = `D:\DoAn_IoT`”. |
| Requirement / TC-ID | Quy tắc workspace trong `AGENTS.md:10` và xác nhận người dùng ngày 03/12/2026; không gán FR hoặc TC vì đây là lỗi tài liệu quy trình. |
| Environment / Precondition | Người dùng/agent đọc chỉ dẫn hiện hành để mở workspace trên Windows sau khi đã chuyển sang C:. |
| Steps to reproduce | 1. Đọc `AGENTS.md:10` và workspace hiện tại. 2. Đọc `CLAUDE.md:10` và `docs/DECISIONS.md:15`. 3. So sánh đường dẫn được gọi là chính thức/ACCEPTED. |
| Expected Result | Chỉ dẫn hiện hành nêu `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT` hoặc dùng đường dẫn tương đối; quyết định D-001 được ghi rõ đã được thay thế, không khiến người đọc chọn D:. |
| Actual Result | Hai chỉ dẫn đang dùng tiếp tục nêu D: là workspace chính thức/đã chấp nhận, trái với `AGENTS.md:10` và workspace thực tế. Có thể khiến người dùng/công cụ mở nhầm bản dự án hoặc không tìm thấy file. Chưa có bằng chứng ai đã thực sự mở nhầm. |
| Root Cause | Workspace chuyển sau khi D-001/`CLAUDE.md` được viết; chỉ dẫn hiện hành chưa đồng bộ. Đây là suy luận từ ngày ghi tài liệu và xác nhận người dùng, không phải điều tra quy trình biên tập. |
| Suggested Fix | Khi được phép, cập nhật chỉ dẫn hiện hành hoặc dùng đường dẫn tương đối, ghi superseded cho D-001 mà vẫn giữ lịch sử ngày 01/12. Không sửa trong Prompt 12.1. |
| Evidence / Retest | `AGENTS.md:10`, `CLAUDE.md:10`, `docs/DECISIONS.md:15`; so sánh văn bản trực tiếp. Chưa sửa nên retest NOT RUN. |
| Severity / Priority / State | **Low / P3 / OPEN**. |
| Residual Risk | Ảnh hưởng thao tác tìm workspace; không chứng minh lỗi firmware hoặc mất dữ liệu. |
| Created by / Assigned to | Chưa có tên cá nhân hoặc phân công được cung cấp; để trống khi chuyển mẫu. |

**Hiệu chỉnh phạm vi từ Prompt 12:** `docs/requirements/SOURCE_CONFLICTS.md` D16, `PREPARATION_REPORT.md`, `PRE01_RESOLUTION_REPORT.md`, `docs/reference/README.md` mô tả đường dẫn D: đúng với bối cảnh lịch sử 01–02/12; **không** tính các dòng này là vị trí defect. Số defect không đổi: QC-DOC-01 là một lỗi tài liệu ở hai chỉ dẫn đang dùng.
