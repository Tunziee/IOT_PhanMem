# DECISIONS — SnapDoor IoT

Trạng thái: `ACCEPTED` (đã áp dụng, có căn cứ), `PROVISIONAL` (đề xuất từ tài liệu, chờ nhóm chốt), `OPEN` (chưa quyết).

| ID | Ngày | Quyết định | Trạng thái | Căn cứ / ghi chú |
|---|---|---|---|---|
| D-001 | 2026-12-01 | Thư mục gốc dự án = workspace hiện tại `D:\DoAn_IoT` (không tạo `D:\IoT\SnapDoor_IoT`) | ACCEPTED | VAI TRÒ mục 2 "ưu tiên workspace hiện tại"; tránh project trùng. Tài liệu gốc giữ nguyên ở gốc workspace; bản sao trong `docs/reference/`; bản gốc ở gốc bị loại khỏi git để không lưu trùng |
| D-002 | 2026-12-01 | Dùng PlatformIO Core trong penv `%USERPROFILE%\.platformio\penv\Scripts\pio.exe` (không cài thêm, không sửa PATH hệ thống) | ACCEPTED | `pio` không có trên PATH; penv đã cài cùng extension PlatformIO IDE 3.3.4 |
| D-003 | 2026-12-01 | Cố định `platformio/espressif32 @ 7.1.3` (Arduino-ESP32 2.0.17, toolchain 8.4.0+2021r2-patch5) và `bblanchon/ArduinoJson @ 7.4.3` | ACCEPTED | Build thật thành công: `artifacts/build_logs/build_01_unpinned.log`, `build_02_pinned.log`; probe tương thích `compat_probe.log` |
| D-004 | 2026-12-01 | Giữ `board_build.partitions = huge_app.csv` (app0 3 MB, không OTA) | ACCEPTED | docx 4.2; OTA ngoài phạm vi. Trade-off: không có phân vùng OTA thứ hai |
| D-005 | 2026-12-01 | `monitor_speed`/`upload_speed` = 115200 (ghi đè mặc định board 460800) | ACCEPTED | docx 4.2, VAI TRÒ mục 6 |
| D-006 | 2026-12-01 | Test case đặt tại `docs/testing/TEST_CASES.md`, sinh tự động từ Excel bằng `scripts/extract_reference.py` | ACCEPTED | Cấu trúc VAI TRÒ mục 4 có `docs/testing/`; docx 5.1 ghi `docs/TEST_CASES.md` — chọn một vị trí, tránh hai bản |
| D-007 | 2026-12-01 | Mâu thuẫn nguồn ghi tại `docs/requirements/SOURCE_CONFLICTS.md` | ACCEPTED | Prompt Pack, mục A.2 |
| D-008 | 2026-12-01 | Thứ tự ưu tiên nguồn khi mâu thuẫn: docx (thiết kế) > Excel (nghiệm thu) > Pics (phần cứng, do nhóm HW xác nhận) > pptx (**chỉ thông tin bổ sung**, không phải đặc tả). Prompt Pack là quy trình, không ghi đè yêu cầu | ACCEPTED | Người dùng xác nhận pptx chỉ để tham khảo; bổ sung cho Prompt Pack A.2 vốn chưa nói rõ vai trò pptx |
| D-009 | 2026-12-01 | Ghi kết quả test ở file riêng theo `docs/testing/TEST_RESULTS_TEMPLATE.md`: Status chỉ NOT RUN/PASS/FAIL/BLOCKED (theo data validation Excel); mức bằng chứng (BUILD/NATIVE/MOCK/HW/CLOUD/APP) ở cột riêng; PASS chỉ khi môi trường đúng Precondition | ACCEPTED | Excel G11:G59 chỉ cho 4 giá trị; Prompt Pack dùng nhãn BUILD_VERIFIED/MOCK PASS không có trong Excel |
| D-010 | 2026-12-01 | Kiểm thử native: WinLibs GCC 16.2.0 (POSIX, UCRT, winget scope user) + `platformio/native @ 1.2.1` + Unity; env `[env:native]` | ACCEPTED | Người dùng đồng ý cài (B1). `pio test -e native` 2/2 PASS: `artifacts/test_logs/native_sanity.log` |
| D-011 | 2026-12-01 | **Gate duyệt tham số:** mọi tham số PROVISIONAL/OPEN dùng trong code phải có dòng ở bảng này trước khi viết code; trước khi chuyển sang mốc kế tiếp, liệt kê tham số mới cho người dùng/nhóm duyệt. Không chạy liền nhiều mốc nếu còn tham số chưa duyệt ảnh hưởng mốc sau | ACCEPTED | Bù cho Prompt Pack chưa có tiêu chí duyệt tham số (A8) |
| P-001 | — | Debounce MC-38 = 50 ms | PROVISIONAL | docx 6.1; cần đo cảm biến thật |
| P-002 | — | Thời gian còi mặc định 30 s | PROVISIONAL | docx 7.2, mockup App; cần giới hạn min/max |
| P-003 | — | Backoff retry 5/10/20/40/60 s (tối đa 60 s) + jitter | PROVISIONAL | docx 11.3 |
| P-004 | — | Disarmed vẫn chụp ảnh/ghi log, không còi, không push | PROVISIONAL | docx 6.2 "Có (đề xuất)"; TC_ALM_002 yêu cầu chính sách đã chốt |
| P-005 | — | Giao tiếp HTTPS REST (không MQTT) | PROVISIONAL | docx 9.1, 14.2; slide 20 ghi MQTT (xem SOURCE_CONFLICTS C-01) |
| P-006 | — | Camera bắt đầu VGA JPEG | PROVISIONAL | docx 8.1 |
| O-001 | — | Chính sách BOOT_OPEN (cửa đang mở khi khởi động) | OPEN | docx 6.2 |
| O-002 | — | Giới hạn queue, timeout HTTP, chu kỳ heartbeat, ngưỡng offline, command expiry, buzzer min/max | OPEN | Chọn ở mốc 01+, ghi PROVISIONAL tại đây trước khi dùng |
| O-003 | — | Durable outbox (ghi SD trước Cloud) | OPEN — mặc định TẮT | docx 11.4; chưa duyệt, không được làm sai TC_CLOUD_001/002 |
| O-004 | — | Authority cấu hình khi có hai Cloud | OPEN | Cần nhóm Cloud & App |
