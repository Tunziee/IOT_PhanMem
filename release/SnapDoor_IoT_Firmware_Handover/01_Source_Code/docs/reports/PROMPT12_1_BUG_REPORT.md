# Prompt 12.1 — Final QC Bug Report

Ngày 05/12/2026 (Asia/Saigon). Workspace chính thức `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`; Git HEAD `c2e9b35300b376ad5626a937629b3b3bab9bc353` cộng working tree chưa commit. Phiên này hoàn thiện hồ sơ QC, không sửa mã sản phẩm/Developer Test, không upload hoặc dùng Cloud thật, không commit/push.

## 1. Tình trạng mẫu Excel

**TEMPLATE MISSING.** Tìm tên chính xác `Bug_Report(5).xlsx` tại workspace, `docs/` và `docs/reference/`; danh sách `.xlsx` chỉ có Test Case gốc (và bản sao trong artifact traceability QC). Prompt Pack gốc chỉ chứa mốc 00–11, nên Prompt 12.1 là nội dung người dùng cung cấp trong phiên này. Không thể kiểm sheet, cột, giao diện, severity/state validation, ô gộp, công thức của mẫu; không tạo workbook tự chế. `docs/testing/qc/final/SnapDoor_IoT_Bug_Report.xlsx` **BLOCKED**, chưa tồn tại. Cần người dùng đưa đúng `Bug_Report(5).xlsx` vào workspace để làm bản sao theo mẫu.

## 2. Baseline bằng chứng được kiểm lại

Đọc `artifacts/qc/prompt12/results.json` và từng log: Native 122/122; Mock Server 27/27; Cloud Adapter 10/10; Sync Integration 8/8; Remote Integration 9/9; harness QC riêng 19/19. Tổng **195/195** không trùng suite Native chạy riêng (storage 17/17, sync 18/18, remote 16/16, event pipeline 14/14). Hai build ESP32-CAM cũng SUCCESS nhưng không cộng vào số test. Tất cả 11 lệnh regression Prompt 12 có exit 0 ở lần chạy hợp lệ. Đây là BUILD/NATIVE/MOCK; không phải 49 TC nghiệm thu.

Workbook Test Case gốc: sheet `49_TestCase_SnapDoor`, bảy cột, 49 TC-ID duy nhất, Status 49 `NOT RUN`. SHA-256 `8c41e154b902788993ce3ada8045f5ba2b8dcccdf310e0a682c99691eef21b96`. Bản QC bảy cột `docs/testing/qc/QC_49_TC_RESULTS.md` giữ năm cột định nghĩa; Actual trống, không tạo kết quả giả.

Kiểm tra bàn giao `python -I qc/prompt12_1/verify_handover.py` exit 0: 3 ID defect duy nhất, 6 hồ sơ Markdown hiện hữu, 49/49 hàng TC khớp 5 cột nguồn, 195/195 đối chiếu log, 85 hash source/test/config không đổi. `git diff --check` exit 0. Log: `artifacts/qc/prompt12_1/verify_handover.log`, `git_diff_check.log`.

## 3. Defect và trạng thái

| ID | Loại | Severity / Priority | State | Kết luận bằng chứng |
|---|---|---|---|---|
| P09-DEF-01 | Product | Medium / P2 | RESOLVED | Before Fix Native tái hiện ACK marker kẹt; After Fix + QC Native pass tại cutpoint đã chạy. SD/FAT/power-loss thật chưa kiểm, chưa CLOSED. |
| P09-DEF-02 | Product | Medium / P2 | RESOLVED | Before Fix được xác định bằng đường source; log intake 13/13 không tái hiện board side effect. After Fix fake clock/counter + QC Native pass. GPIO/camera/FreeRTOS thật và O-007 còn mở, chưa CLOSED. |
| QC-DOC-01 | Documentation | Low / P3 | OPEN | `CLAUDE.md:10` và `docs/DECISIONS.md:15` vẫn gọi D: là workspace chính thức/ACCEPTED trong chỉ dẫn đang dùng; `AGENTS.md:10` xác nhận C:. Chưa sửa/retest. |

Tổng: **2 product RESOLVED, 0 product OPEN/REOPENED, 1 documentation OPEN, 0 CLOSED.** Hồ sơ đủ Expected/Actual/Steps, root cause, suggested fix, evidence, retest và residual risk ở `docs/testing/qc/final/QC_BUG_REPORT_DETAILS.md`. Prompt 12 từng liệt kê D16/SOURCE_CONFLICTS và báo cáo cũ trong QC-DOC-01; Prompt 12.1 hiệu chỉnh: đó là ghi chép lịch sử đúng tại 01–02/12, **không** phải vị trí lỗi. Chỉ hai chỉ dẫn hiện hành ở bảng trên được tính, số defect giữ nguyên.

## 4. Risk, blocker và release

Ledger/quarantine 16 slot, `.blocked` corruption, Cloud-first power-loss, raw pointer CloudEndpoint, cross-cloud duplicate, DNS/TLS blocking, queue overflow/heartbeat starvation và capture in-flight là **risk/giới hạn thiết kế** chưa đủ bằng chứng ghi bug. Board/GPIO/SD/NVS/UPS, Cloud provisioning và App/FCM là **integration blocker**. Xem `QC_REMAINING_RISKS.md`, `QC_INTEGRATION_BLOCKERS.md`. BUILD/NATIVE/MOCK có bằng chứng host; HARDWARE/CLOUD/APP/E2E/PRODUCTION vẫn BLOCKED.

## 5. File bàn giao và gate

| File yêu cầu | Kết quả |
|---|---|
| `docs/testing/qc/final/SnapDoor_IoT_Bug_Report.xlsx` | **BLOCKED — TEMPLATE MISSING**, chưa tạo. |
| `docs/testing/qc/final/QC_BUG_REPORT_DETAILS.md` | Đã tạo, 3 defect. |
| `docs/testing/qc/final/QC_DEFECT_SUMMARY.md` | Đã tạo. |
| `docs/testing/qc/final/QC_RETEST_SUMMARY.md` | Đã tạo. |
| `docs/testing/qc/final/QC_REMAINING_RISKS.md` | Đã tạo. |
| `docs/testing/qc/final/QC_INTEGRATION_BLOCKERS.md` | Đã tạo. |
| `docs/testing/qc/final/QC_FINAL_HANDOVER_CHECKLIST.md` | Đã tạo. |
| `docs/reports/PROMPT12_1_BUG_REPORT.md` | Báo cáo này. |

Đã dừng tại gate Prompt 12.1. Không sửa QC-DOC-01 hoặc tự chuyển hai defect sang CLOSED. Khi mẫu được cung cấp, bước còn lại là sao chép mẫu, điền ba defect đúng cột và kiểm lại style/formula/validation trên bản xuất.
