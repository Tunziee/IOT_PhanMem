# Prompt 12 — Kế hoạch QC độc lập

Ngày 05/12/2026 (Asia/Saigon). Đối tượng: working tree tại HEAD `c2e9b35300b376ad5626a937629b3b3bab9bc353` cộng thay đổi chưa commit đã được ghi trước khi chạy. Đây là QC firmware và tích hợp thiết bị–Cloud FR01–FR15; không kiểm thử backend/App thật.

## Mục tiêu và phương pháp

- Đối chiếu docx thiết kế, Excel 49 TC, nguồn bổ sung pptx, yêu cầu/kiến trúc/contract/quyết định, báo cáo PRE-00–P11 và mã hiện tại. D-008 vẫn PROVISIONAL; không tự chốt mâu thuẫn nguồn.
- Chạy độc lập hai build, 12 suite Native, bốn bộ Mock/Integration; thêm harness QC riêng gọi trực tiếp lớp sản phẩm cho fault injection marker ACK và biên CommandDeadline. Giữ nguyên Developer Test.
- Rà soát source về ISR, task/queue/buffer, failover, TLS/secret, quyền lệnh, timeout và dữ liệu Pending. Phân biệt code có, code được build/link, kết quả Native/Mock và hành vi HW/Cloud/App.
- 49 TC nghiệm thu giữ 7 cột gốc. Chỉ PASS khi đủ Precondition/Steps/môi trường của TC; bằng chứng thành phần ghi riêng.

## Môi trường và dữ liệu

Windows/PowerShell; PlatformIO Core 6.2.0 ở `C:\Users\tayb1\.platformio\penv\Scripts\pio.exe`, Python 3.12.10, WinLibs GCC 16.2.0. Native dùng PATH WinLibs chỉ trong phiên script. Mock chạy localhost. Workbook SHA-256 ban đầu `8c41e154b902788993ce3ada8045f5ba2b8dcccdf310e0a682c99691eef21b96`. Danh sách hash source trước QC: `artifacts/qc/prompt12/source_before.csv`; log và exit code: `artifacts/qc/prompt12/`.

## Tiêu chí và giới hạn

BUILD/NATIVE/MOCK PASS khi exit 0, số case đúng và log không có fail/skip. Retest P09 chỉ PASS trong phạm vi fault injection đã chạy; bất kỳ điều kiện chưa tái hiện ghi NOT VERIFIED. Defect mới chỉ ghi khi có Expected/Actual và chứng cứ đủ rõ. Không nạp board, truy cập Cloud thật, phát còi, chụp ảnh hay dùng App. Không suy runtime heap/PSRAM/stack từ RAM build. Dừng ở gate Prompt 12, không làm Prompt 12.1.

## Đầu vào thiếu

`SnapDoor_IoT_Bao_Cao_Trien_Khai_Cloud_App.docx` và `Bug_Report(5).xlsx` không có trong workspace; Prompt Pack gốc chỉ có mốc 00–11, Prompt 12 là bản người dùng cung cấp. Thiếu board/SD/UPS, Cloud staging/token/CA/contract và App/FCM. Các báo cáo PRE-00, PRE-01, P02–P11 hiện có trong `docs/reports/` nhưng là nguồn tham khảo lịch sử, không phải kết quả QC.
