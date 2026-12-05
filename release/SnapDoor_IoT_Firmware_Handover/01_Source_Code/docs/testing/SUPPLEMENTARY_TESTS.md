# SUPPLEMENTARY TESTS — test case bổ sung (không thuộc Excel gốc)

Không sửa 49 TC gốc. Các test dưới đây bổ sung cho rủi ro/khoảng trống phát hiện ở PRE-00/PRE-01. Trạng thái dùng cùng quy ước D-009. Cần nhóm duyệt trước khi đưa vào bộ nghiệm thu chính thức.

| ID | Mục tiêu | Môi trường | Liên quan | Trạng thái |
|---|---|---|---|---|
| SUP-HW-01 | Board khởi động 10/10 khi module còi đã nối GPIO12; đo mức GPIO12 lúc reset | HW | R-01, HW-01, TC_ALM_006 | NOT RUN |
| SUP-HW-02 | SD_MMC 1-bit mount 10/10 khi cửa **đóng** (GPIO13 = GND) | HW | R-03, HW-05, TC_SD_001 | NOT RUN |
| SUP-HW-03 | SD_MMC 1-bit mount 10/10 khi cửa **mở**; ghi file trong lúc đổi trạng thái cửa | HW | R-03, HW-06 | NOT RUN |
| SUP-HW-04 | PSRAM có mặt; chụp VGA với `fb_count = 1` | HW | R-09, HW-10 | NOT RUN |
| SUP-NAT-01 | AlarmPolicy: Armed/Disarmed/BOOT_OPEN/TestCapture; biên thời lượng còi 0/1/60/61 | NATIVE | D-013, P-004, O-001 | NATIVE: 11/11 đạt (`artifacts/test_logs/native_pre01.log`) — Status nghiệm thu: NOT RUN |
| SUP-NAT-02 | Cấu hình tập trung khớp DECISIONS; chuỗi backoff 5/10/20/40/60 s | NATIVE | P-001…P-011 | NATIVE: 5/5 đạt — Status: NOT RUN |
| SUP-NAT-03 | Timer còi xử lý `millis()` rollover (0xFFFFFFF0 → 0x10) | NATIVE | TC_ALM_004 | NOT RUN (chưa có module Buzzer) |
| SUP-NAT-04 | Debounce đúng khi `millis()` rollover | NATIVE | TC_SEN_004/005 | NOT RUN |
| SUP-NAT-05 | BOOT_OPEN: khởi động khi cửa mở không sinh DOOR_OPEN; đóng rồi mở mới sinh 1 event | NATIVE | O-001, TC_SEN_001 | NOT RUN (chưa có DoorSensor/FSM) |
| SUP-NAT-06 | Config: version cũ, cùng version khác nội dung (conflict), sai kiểu, `armed` không phải bool | NATIVE | P-017, TC_CFG_002 | NOT RUN |
| SUP-NAT-07 | Cấu hình từ nguồn không phải Firebase (Supabase) không ghi đè cấu hình | NATIVE | P-014 | NOT RUN |
| SUP-MOCK-01 | HTTP 400/404/409/413 (S04, S07, S08, S09): không retry nóng, ghi lỗi | MOCK | API_CONTRACT 3 | Mock sẵn sàng; firmware NOT RUN |
| SUP-MOCK-02 | Phản hồi JSON hỏng (S15) không được coi là thành công | MOCK | TC_CLOUD_003 | Mock sẵn sàng; firmware NOT RUN |
| SUP-MOCK-03 | Cùng `event_id`, ảnh khác nội dung → 409; firmware không ghi đè | MOCK | TC_SYNC_002 | Mock sẵn sàng; firmware NOT RUN |
| SUP-SEC-01 | Build production với `SNAPDOOR_ALLOW_INSECURE_MOCK` (không có `SNAPDOOR_TEST_PROFILE`) phải **lỗi biên dịch** | BUILD | D-014, R-30 | BUILD: đạt — lỗi `#error` như mong đợi; kèm `SNAPDOOR_TEST_PROFILE` biên dịch OK (`artifacts/test_logs/quality_pre01.log`) |
