# TEST RESULTS — mẫu ghi kết quả (không sửa Excel gốc)

Quy tắc (D-009):
- `Status` chỉ dùng 4 giá trị Excel cho phép (data validation G11:G59): **NOT RUN, PASS, FAIL, BLOCKED**.
- `Môi trường` ghi mức bằng chứng: `BUILD` (chỉ biên dịch), `NATIVE` (unit test máy tính), `MOCK` (mock server/fake), `HW` (board thật), `CLOUD` (Firebase/Supabase staging thật), `APP` (App thật).
- **PASS chỉ được ghi khi Môi trường đúng với điều kiện Precondition của TC** (đa số cần `HW`, `CLOUD` hoặc `APP`). Kết quả NATIVE/MOCK đạt → giữ `NOT RUN` ở Status nghiệm thu và ghi ở cột `Kết quả tiền nghiệm thu`.
- `Actual` chỉ ghi điều quan sát thật; kèm đường dẫn bằng chứng (log, ảnh, commit). Không có bằng chứng → để trống.
- Thiếu board/Cloud/quyền → `BLOCKED` + lý do.

Tạo bản kết quả: sao chép file này thành `docs/testing/TEST_RESULTS_<YYYY-MM-DD>.md`.

| TC-ID | Môi trường | Kết quả tiền nghiệm thu (NATIVE/MOCK/BUILD) | Actual (quan sát thật) | Status | Bằng chứng | Ngày | Người chạy |
|---|---|---|---|---|---|---|---|
| TC_ENV_001 | BUILD | Build esp32cam exit 0 | — (chưa nạp board) | BLOCKED | artifacts/build_logs/build_03_with_native_env.log | 2026-12-01 | agent |
| TC_SEN_001 | | | | NOT RUN | | | |
| … | | | | | | | |
