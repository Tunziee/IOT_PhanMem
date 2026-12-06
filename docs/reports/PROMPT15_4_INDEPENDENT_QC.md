# Prompt 15.4 — Independent QC SnapDoor IoT V1.1

Ngày 06/12/2026. Hồi quy hiện tại **242/242 PASS**, ba firmware profile build PASS, Flutter Analyze 0 issue và debug APK build PASS. QC độc lập mới **21 PASS / 2 FAIL / 23**; hai lỗi Backend `QC-V11-001` (High/P1, cross-device token) và `QC-V11-002` (Medium/P2, ngày ISO không tồn tại). 49 TC V1 và 32 TC Live vẫn **NOT RUN**.

Workbook: `docs/integration/testing/SnapDoor_IoT_V1.1_Independent_QC_Results.xlsx`. Hồ sơ chi tiết: `docs/integration/qc/prompt15_4/`; log: `artifacts/qc/prompt15_4/`. V1 ZIP hash giữ nguyên `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`.

**INDEPENDENT QC EXECUTION COMPLETE** trong giới hạn host. **SOFTWARE QUALITY GATE NOT MET** do lỗi P1 còn mở. **INTEGRATION HANDOVER READY: PARTIAL**; có thể đưa cho nhóm sửa/tích hợp, còn thiếu Firebase ingress sạch và Cloud/Live contract. **PRODUCTION READY: NOT MET** vì HW/Cloud/App/security và 81 TC nghiệm thu chưa hoàn thành. Dừng tại gate Prompt 15.4; không sửa product source.
