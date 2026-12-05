# Prompt 11 — Backlog sửa lỗi sau Final Audit Prompt 10

Ngày audit: 04/12/2026. Đây là phương án để nhóm duyệt, **chưa sửa mã sản phẩm**. Giữ thứ tự Firebase → Supabase → microSD, Cloud-first và 49 TC nghiệm thu NOT RUN. `P09-DEF-01`/`02` vẫn OPEN; Native test tái hiện lỗi trả PASS không phải RESOLVED.

## P09-DEF-01 — ACK sidecar ghi dở làm Pending không tự hoàn tất

| Trường | Nội dung |
|---|---|
| Module / liên kết | PendingStore, SDStorage, SDPendingRepository, SyncManager; FR10/FR15, TC_SYNC_001/002/004, TC_SD_004; R-44 |
| Severity / Priority | Medium / P2 (giữ mức P09: Pending gốc còn, nhưng có thể lặp upload/FCM nếu backend không idempotent và tốn quota) |
| Root cause | `PendingStore::acknowledge()` ghi trực tiếp `.ack`; sau partial write `acknowledged()` false nhưng `exists(.ack)` true → `Corrupt` ở mọi retry. |
| Evidence | `artifacts/test_logs/def01_native_prompt10.log`: 18/18, test `test_partial_local_ack_marker_stays_unrecoverable_after_retry`; `src/storage/PendingStore.cpp` tại `acknowledge`; `src/services/SyncManager.cpp` tại `replayOne`. Test thấy Cloud gọi lại cùng `event_id`, `LocalAckFailed` lần hai và `PendingStore::inspect()` vẫn OK. Chỉ fake SD; chưa thử reset/thẻ thật. |
| File cần sửa sau duyệt | `src/storage/PendingStore.cpp/.h`, `src/storage/SDStorage.cpp/.h` nếu cần thao tác rename/quarantine an toàn, `src/services/SyncManager.cpp` nếu cần phân loại recovery; test Native storage/sync và Mock sync. |
| Phương án tối thiểu | Trước mọi đánh dấu local ACK, xác minh Cloud ACK đủ ảnh (nếu có), metadata, `event_id` và provider như hiện tại. Ghi marker mới vào `.ack.tmp`, flush/đóng/đọc kiểm tra, rồi rename thành `.ack` khi đích chưa có. Nếu `.ack` hỏng, không tự nhận hợp lệ; đưa marker hỏng sang tên chẩn đoán không phá hủy rồi thử ghi marker mới sau ACK Cloud mới hợp lệ, hoặc dừng ở trạng thái cần xử lý thủ công theo quyết định nhóm. Mọi bước phải chịu được reset; `.ready`/JPEG/JSON luôn giữ nguyên. Không xóa Pending, không đảo failover. |
| Quyết định cần xác nhận | D-018 PROVISIONAL: có cho phép quarantine/move **chỉ marker hỏng** hay không; định dạng/tên và giới hạn số bản chẩn đoán; quyền thao tác khi thẻ đầy hoặc rename thất bại; chính sách backend upsert/FCM dedup khi cùng ID gửi lại. Không thay đổi cleanup dữ liệu gốc khi chưa duyệt. |
| Retest | Fault inject tại: tạo `.ack.tmp`, partial write/flush, readback, rename, giữa rename và reset, `.ack` hỏng có sẵn, không còn dung lượng, SD mất kết nối. Sau reboot chỉ marker hợp lệ mới được `acknowledged`; cùng `event_id` được dùng lại; `.ready`/JPEG/JSON byte-for-byte không đổi; record sau vẫn replay được. |
| Regression | Native storage/sync toàn bộ, Mock Sync/Adapter, build production/HW profile; TC_SYNC_001/002/004, TC_SD_004 vẫn chờ HW/Cloud. |
| Acceptance Criteria | Có đường local ACK bền sau lỗi ghi dở khi Cloud ACK đúng; không tự công nhận marker hỏng; không xóa/mất Pending; không lặp Cloud vô hạn sau phục hồi; lỗi không thể phục hồi được báo rõ. Test Native và kiểm thử SD/power-loss thật khi được phép. |
| Trạng thái | OPEN — chờ duyệt D-018 và triển khai Prompt 11. |

## P09-DEF-02 — Command có thể hết hạn giữa queue và side effect

| Trường | Nội dung |
|---|---|
| Module / liên kết | CommandManager, NetworkRuntime, EventRuntime, `main.cpp`, TimeService; FR12, TC_CMD_001/002; O-007, R-49/R-52 |
| Severity / Priority | Medium / P2 (giữ mức P09: control plane production chưa provision; khi bật có thể thực thi lệnh quá hạn sau trễ task/queue) |
| Root cause | `accept()` kiểm `expires_at` chỉ khi nhận và ghi IN_PROGRESS. `ControlRequest` chỉ chứa type/ID/config JSON, `RemoteRequest` chỉ có event/ID. Không truyền deadline đến điểm `buzzer.start()` hoặc `camera.capture()`. |
| Evidence | `src/services/RemoteControl.cpp` tại `accept`; `src/services/RemoteControl.h` tại `ControlRequest`; `src/network/NetworkRuntime.cpp` nhánh Accepted; `src/main.cpp` xử lý request; `src/services/EventRuntime.cpp` ưu tiên remote queue rồi gọi pipeline. `artifacts/test_logs/def02_validation_prompt10.log` 13/13 xác minh parser/expiry **lúc nhận**, không tái hiện sau queue. Đây là defect đường mã, chưa đo board. |
| File cần sửa sau duyệt | `src/services/RemoteControl.h/.cpp` (hàm so deadline tái sử dụng), `src/network/NetworkRuntime.cpp`, `src/main.cpp`, `src/services/EventRuntime.cpp/.h`; test Native remote/control queue và integration Mock. |
| Phương án tối thiểu | Mang `expires_at` đã parse/kiểm định và ID/fingerprint qua `ControlRequest`; kiểm UTC tin cậy **ngay trước** TEST_BUZZER side effect; với TEST_CAPTURE mang deadline tiếp sang remote queue và kiểm lại ngay trước camera driver. Nếu UTC invalid/rollback/holdover hết hạn hoặc deadline qua: không có side effect, lưu REJECTED/EXPIRED hoặc CLOCK_INVALID vào ledger trước ACK. Kiểm lại applied config/quyền tại điểm thực thi như hiện tại; không tự mở quyền DISARMED. Không tái chạy side effect do ACK mất/reboot. |
| Quyết định cần xác nhận | O-007 và D-019: `expires_at` áp dụng đến lúc bắt đầu side effect hay đến khi hoàn tất; nếu camera **đã vào driver** rồi hết hạn/Disarm thì báo outcome nào, không hứa hủy tức thời; ACK code cho clock mất tin cậy; ngưỡng tin cậy khi NTP rollback. |
| Retest | Fake clock: nhận còn hạn nhưng hết hạn trong control queue; còn hạn lúc dequeue nhưng hết trong remote capture queue; clock rollback, mất NTP, holdover hết hạn; config chuyển DISARMED khi chờ; lệnh còn hạn cho còi/ảnh; camera đã bắt đầu; queue đầy; reboot ở IN_PROGRESS/FINISHED; lost ACK và duplicate không side effect lần hai. |
| Regression | Native remote/config/event/policy/network, Mock Remote, build production/HW profile; TC_CMD_001/002 vẫn chờ HW/Cloud/App. |
| Acceptance Criteria | Side effect chỉ bắt đầu khi UTC tin cậy, lệnh còn hạn và applied permission cho phép; outcome durable trước ACK, duplicate/reboot/lost ACK không chạy lại; không đổi BOOT_OPEN/P-004; có test quyết định thời điểm expiry với fake clock. |
| Trạng thái | OPEN — chờ quyết định lệnh và triển khai Prompt 11. |

## Giới hạn thiết kế cần quyết định, chưa phân loại defect mới

- Ledger NVS 16 slot không evict: sau 16 `command_id` duy nhất, lệnh mới bị từ chối có kiểm soát (Native `test_full_ledger_blocks_new_id_without_eviction`). Để vận hành lâu dài, nhóm Cloud/App cần chốt TTL, thời gian backend còn phát lại ID, chống tái dùng ID, ACK retention và điều kiện thiết bị có UTC tin cậy trước khi thiết kế eviction. Không xóa/evict trong Prompt 10. Đo wear và reset giữa side effect/outcome trên NVS thật.
- `CloudEndpoint` giữ raw pointer; caller provisioning tương lai phải cấp bộ nhớ ổn định hoặc module phải tự sở hữu dữ liệu sau khi hợp đồng Cloud ID/token/CA được duyệt. Hiện không có caller production, nên chưa có dangling pointer ở đường runtime hiện tại.
- `README.md` và `ARCHITECTURE.md` còn mô tả PRE-01/chưa triển khai; `API_CONTRACT.md` mục 5 dùng `server_time` khi thiếu NTP nhưng mục 9 và mã hiện tại từ chối. Đây là lỗi thời/mâu thuẫn tài liệu cần đồng bộ ở mốc được phép chỉnh tài liệu, không phải lý do sửa mã sản phẩm trong Prompt 10.

## Kết quả thực hiện Prompt 11

Các dòng OPEN ở trên là trạng thái **trước khi sửa**. Hai defect được chuyển **RESOLVED ở mức BUILD/NATIVE/MOCK** sau retest P11; chưa CLOSED vì chưa có QC độc lập, board, Cloud và App thật. File, log, giới hạn retest và quyết định còn OPEN/PROVISIONAL được ghi trong `docs/testing/PROMPT09_DEFECTS.md` và `docs/reports/PROMPT11_BUG_FIX_REPORT.md`. Ledger 16 slot và retention vẫn là backlog cần quyết định, không tự evict/xóa.
