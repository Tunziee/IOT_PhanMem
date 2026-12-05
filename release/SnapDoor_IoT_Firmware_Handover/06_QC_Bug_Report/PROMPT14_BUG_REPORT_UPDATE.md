# Prompt 14 — cập nhật Bug Report Excel

Ngày 05/12/2026, mẫu trống `C:\Users\tayb1\Downloads\Bug_Report.xlsx` được tìm thấy. Mẫu này có sheet `Bug report` và bảy cột `Defect ID`, `Defect Description`, `Steps to reproduce`, `Severity`, `State`, `Created by`, `Assigned to`. Đã tạo bản điền cho SnapDoor tại `SnapDoor_IoT_Bug_Report.xlsx` bằng chính cấu trúc mẫu. Mẫu gốc không bị sửa. Tên cá nhân và phân công chưa được cung cấp nên hai cột cuối để trống.

Mẫu đích danh `Bug_Report(5).xlsx` vẫn không có. Bản trống nói trên có cùng bảy cột và được dùng theo yêu cầu bàn giao; không khẳng định cùng layout/validation với file `(5)` chưa được cung cấp. Hồ sơ Markdown Prompt 12.1 ghi `TEMPLATE MISSING` đúng tại thời điểm đó; báo cáo này là cập nhật sau.

Ba dòng defect: `P09-DEF-01` và `P09-DEF-02` Medium/P2/RESOLVED ở mức BUILD/NATIVE/MOCK; `QC-DOC-01` Low/P3/OPEN một phần. Không dòng nào được chuyển CLOSED. Bằng chứng chi tiết, trước/sau sửa và giới hạn xem `QC_BUG_REPORT_DETAILS.md`, `QC_RETEST_SUMMARY.md` và log trong `artifacts/handover/prompt14/`.
