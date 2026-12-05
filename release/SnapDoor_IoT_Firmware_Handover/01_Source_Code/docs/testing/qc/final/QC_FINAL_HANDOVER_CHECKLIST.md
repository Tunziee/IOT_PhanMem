# Prompt 12.1 — Checklist bàn giao QC

| Hạng mục | Trạng thái | Bằng chứng / ghi chú |
|---|---|---|
| Đọc quy tắc, hồ sơ P09–P12, source liên quan | DONE | `AGENTS.md`, `CLAUDE.md`, báo cáo và log; kiểm đường mã ACK/deadline. |
| Tìm mẫu `Bug_Report(5).xlsx` | TEMPLATE MISSING | Không thấy ở workspace/`docs/reference/`; không tạo Excel thay mẫu. |
| Hồ sơ đủ 3 Defect ID duy nhất | DONE | `QC_BUG_REPORT_DETAILS.md`: P09-DEF-01, P09-DEF-02, QC-DOC-01. |
| Severity/Priority/State đúng | DONE | Medium/P2/RESOLVED ×2; Low/P3/OPEN ×1; CLOSED/REOPENED 0. |
| Before/After/QC evidence | DONE với giới hạn | `QC_RETEST_SUMMARY.md`; trước sửa DEF-02 chỉ có source path, không có HW reproduction. |
| Risk và blocker tách defect | DONE | `QC_REMAINING_RISKS.md`, `QC_INTEGRATION_BLOCKERS.md`. |
| Baseline 195/195 đối chiếu log | DONE | 122+27+10+8+9+19, không cộng riêng suite Native lặp. |
| 49 Test Case và Excel gốc | DONE, nghiệm thu NOT RUN | 49 ID duy nhất, Status gốc 49 NOT RUN; SHA-256 `8c41e154b902788993ce3ada8045f5ba2b8dcccdf310e0a682c99691eef21b96`; bản QC 7 cột tại `../QC_49_TC_RESULTS.md`. |
| Không sửa sản phẩm, test Developer, mẫu gốc | DONE | `artifacts/qc/prompt12_1/verify_handover.log`: 85 hash snapshot không đổi; workbook SHA-256 giữ nguyên. Chỉ thêm hồ sơ Prompt 12.1, hiệu chỉnh phạm vi QC-DOC-01 trong hồ sơ QC và cập nhật IMPLEMENTATION_STATUS. |
| Excel Bug Report chính thức | BLOCKED | Cần mẫu `Bug_Report(5).xlsx`; chưa xác minh cấu trúc/style/data validation/công thức vì không có file. |
| HW/CLOUD/APP/E2E acceptance | BLOCKED | Không có board, staging Cloud, App; production NOT READY. |
| Dừng tại gate Prompt 12.1 | DONE | Không sửa QC-DOC-01, không tích hợp thiết bị/Cloud/App, không commit/push. |
