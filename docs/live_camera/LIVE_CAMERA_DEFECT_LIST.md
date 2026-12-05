# Defect Live Camera — Prompt 15.3

## LIVE-DEF-001 — Decoder chấp nhận khóa capability JSON trùng tên

| Trường | Giá trị |
|---|---|
| Module | `StreamCapabilityCodec`, kiểm tra schema JSON của Start body trong `CameraStreamingService` |
| Environment | Windows Native, PlatformIO pinned; không cần board/Cloud |
| Precondition | Token có đúng các claim bắt buộc nhưng lặp `camera_view` |
| Steps to reproduce | Chạy `pio test -e native -f test_native_live_transport` sau khi thêm `test_duplicate_capability_claim_rejected` vào baseline 15.2A |
| Expected Result | Decoder từ chối JSON có khóa trùng tên trước khi xác minh chữ ký |
| Actual Result | `StreamCapabilityCodec::decode()` trả true; Unity ghi `Expected FALSE Was TRUE` |
| Root Cause | `ArduinoJson` gộp khóa trùng tên; kiểm `obj.size()==10` sau parse không biết bản gốc có 11 khóa. Body Start cũng dùng `doc.size()==2`, cùng kiểu kiểm tra dễ nhập nhằng. |
| Severity / Priority | Medium / P1, sai khác parser có thể làm thành phần Cloud/App hiểu claim khác firmware; auth chữ ký vẫn kiểm ở bước sau |
| State | RESOLVED tại mức Native/Build; chưa CLOSED khi chưa kiểm ESP HTTPD/Cloud contract |
| Source location | `src/services/StreamCapabilityCodec.cpp` kiểm `obj.size()`; `src/network/CameraStreamingService.cpp` kiểm `doc.size()` |
| Before Fix evidence | `artifacts/live_camera/prompt15_3/duplicate_claim_before.log`, 1 FAILED / 10 succeeded, process exit 1 |
| Suggested Fix | Quét khóa top-level trước ArduinoJson, từ chối trùng/ngoài schema, dùng chung cho capability và body Start; thêm test escaped duplicate, body boundary và retest toàn bộ |
| After Fix / Retest | `src/services/StrictFlatJson.h` từ chối khóa trùng/escaped/ngoài schema trước ArduinoJson; `src/services/LiveRequestCodec.cpp` dùng chung cho Start. `duplicate_claim_after_01.log` 17/17 PASS; `post_shutdown_checks/native_all.log` xác nhận hồi quy Native 152/152 PASS. |
| Residual Risk | Wire contract LIVE-O02 chưa duyệt; HTTPD/TLS chưa chạy board |

Không ghi lỗi runtime board giả định thành defect đã xác nhận. Defect V1.0 P09-DEF-01/02 vẫn RESOLVED ở mức bằng chứng cũ, không tự CLOSED.

## LIVE-DEF-002 — Destructor có thể kết thúc khi HTTPS handler còn giữ con trỏ service

| Trường | Giá trị |
|---|---|
| Module | `CameraStreamingService` / HTTPD handler lifecycle |
| Environment | Source review trên ESP32 Arduino; chưa có board để tái hiện runtime |
| Precondition | Một MJPEG sender hoặc control handler còn active khi owner hủy service |
| Steps to reproduce | Theo đường mã `~CameraStreamingService()` → `stopServer()` trả false vì viewer/active_requests_ > 0 → destructor body kết thúc → member `core_`/mutex có thể bị hủy trong khi handler giữ `req->user_ctx=this` |
| Expected Result | Không giải phóng service/credential/core trước khi mọi handler rời và server stop đồng bộ |
| Actual Result | Source 15.2A chỉ release có điều kiện nhưng không ngăn C++ destructor hủy member sau `stopServer()==false` |
| Root Cause | `stopServer()` được thiết kế nonblocking, destructor lại không chờ drain handler; chưa có trạng thái từ chối request mới khi shutdown |
| Severity / Priority | High / P1, use-after-free tiềm tàng nếu tích hợp dùng lifetime động; đường `main.cpp` hiện là static nên chưa có runtime incident |
| State | RESOLVED tại mức source/build; HW concurrency NOT RUN, chưa CLOSED |
| Source location | `src/network/CameraStreamingService.cpp` destructor, `stopServer()`, năm static HTTPD handlers |
| Test evidence | Source path trên; `live_build_after_lifecycle_01.log` compile/link PASS; `post_shutdown_checks/` build/profile regression. Chưa có HW concurrency test, không ghi PASS runtime |
| Suggested Fix | Chuyển service sang draining state, từ chối request mới, đợi handler rời rồi stop HTTPS server trước khi destructor giải phóng member; giữ owner lifetime static ở test/production |
| Before/After Fix | Trước: destructor gọi `stopServer()` một lần, handler còn `req->user_ctx` và `sender_exited_` chỉ được xử lý bởi `poll()`. Sau: `stop_requested_`, `active_requests_`, dispatch từ chối request mới; destructor đợi drain; `stopServer()` xử lý `sender_exited_` ngay cả khi control loop đã dừng. |
| Retest Result | ESP compile/link và host regression PASS; destroy-during-active-handler trên board NOT RUN |
| Residual Risk | Thời gian đóng socket/TLS thực tế phải đo trên board; không suy từ timeout cấu hình |
