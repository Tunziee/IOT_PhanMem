# Prompt 15.3 — Bug fix và retest

Ngày 05/12/2026. Mọi log giữ riêng tại `artifacts/live_camera/prompt15_3/`; defect được ghi vào `LIVE_CAMERA_DEFECT_LIST.md` trước khi sửa. Không chạy firmware trên board.

| Defect | Trước sửa | Thay đổi | Sau sửa / mức bằng chứng | Còn thiếu |
|---|---|---|---|---|
| LIVE-DEF-001 | `duplicate_claim_before.log`: 1 FAILED, 10 succeeded; `test_duplicate_capability_claim_rejected` ghi `Expected FALSE Was TRUE` | Quét JSON phẳng trước ArduinoJson, từ chối khóa trùng, escaped duplicate và ngoài schema; tách parse body/path/Bearer vào `LiveRequestCodec` | `duplicate_claim_after_01.log`: 17/17 Native PASS; hồi quy Native 152/152 và build 3 profile PASS | Parser Cloud/App và HTTPD thực NOT RUN |
| LIVE-DEF-002 | Source 15.2A: destructor có thể rời khi handler còn giữ `this`; `sender_exited_` chỉ được xử lý trong `poll()` | Dispatch đếm handler, shutdown draining, destructor đợi stop, `stopServer()` dọn sender đã thoát mà không phụ thuộc control loop | Source review và `live_build_after_lifecycle_01.log` cùng `post_shutdown_checks/` build PASS. Không có test đồng thời trên ESP | HW destroy/Stop dưới tải TLS, thời gian chờ và FreeRTOS interleave NOT RUN |

`post_shutdown_checks/` là lượt hồi quy cuối sau sửa shutdown. Historical verifier `qc/prompt12_1/verify_handover.py` vẫn exit 1 do assertion cũ đòi Bug Report không tồn tại; workbook hợp lệ đã được thêm ở Prompt 13/14, nên không sửa bằng chứng lịch sử. `v1_release_integrity.log` là verifier hiện hành cho ZIP V1.0 và PASS.
