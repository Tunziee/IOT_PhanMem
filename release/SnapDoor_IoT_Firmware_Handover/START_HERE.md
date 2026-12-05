# SnapDoor IoT — Bắt đầu bàn giao firmware tích hợp

Gói ngày 2026-12-05 12:47:29 +07; HEAD `c2e9b35300b3` cộng working tree theo source manifest. Đây là **firmware phục vụ tích hợp**, chưa phải Production Release. 195 bài host PASS theo log Prompt 14; 49 TC nghiệm thu **NOT RUN**.

1. Giải nén toàn bộ ZIP, giữ nguyên cấu trúc thư mục.
2. Mở `01_Source_Code` bằng VS Code, cài PlatformIO IDE và đọc `01_Source_Code/README.md`.
3. Nhóm phần cứng đọc `03_Hardware_Guide/HARDWARE_FLASHING_GUIDE.md`, checklist, xác minh nguồn/GPIO12/13/SD/camera trước khi nạp.
4. Build `pio run -e esp32cam_hw_test`; nhóm HW có thể nạp profile này theo hướng dẫn sau khi kiểm tra phần cứng. Không dùng binary production chưa provisioned để nghiệm thu Cloud.
5. Mở Serial Monitor 115200; xem `DIAG HELP`, `DIAG STATUS`; chạy SD/CAMERA/CAM_SD chỉ khi điều kiện và người vận hành cho phép. `DIAG BUZZER_TIMER` không kích GPIO12; `DIAG BUZZER` khóa trong bản bàn giao. Lưu log và kết quả.
6. Nhóm Cloud & App đọc `04_Cloud_App_Guide/`; API **DRAFT**, 28 mục còn chờ thống nhất, chưa có caller production `NetworkRuntime::configureCloud()`.
7. Nhóm QC dùng `05_Test_Cases/TestCase_SnapDoor_IoT.xlsx` cho 49 TC nghiệm thu sau khi có HW/Cloud/App; đừng cộng với 195 bài host.

| Tìm gì | Vị trí |
|---|---|
| Source/build | `01_Source_Code/`, `02_Firmware/FIRMWARE_INFO.md` |
| Hướng dẫn HW | `03_Hardware_Guide/` |
| API và tích hợp | `04_Cloud_App_Guide/` |
| Kết quả 195 bài | `05_Test_Cases/SnapDoor_IoT_Software_Test_Results.xlsx` |
| 49 TC gốc | `05_Test_Cases/TestCase_SnapDoor_IoT.xlsx` |
| Bug Report | `06_QC_Bug_Report/SnapDoor_IoT_Bug_Report.xlsx` |
| Log/bằng chứng | `08_Test_Evidence/` |
| Giới hạn, hash, biên bản | `09_Handover/` |

Hai product defect `RESOLVED` ở mức BUILD/NATIVE/MOCK, QC-DOC-01 `OPEN` một phần. GPIO12 khóa, Cloud/App thật và DIAG trên board chưa xác minh. Xem `09_Handover/KNOWN_LIMITATIONS_AND_DECISIONS.md`.
