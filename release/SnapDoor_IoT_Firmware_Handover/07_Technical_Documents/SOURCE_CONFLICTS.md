# SOURCE CONFLICTS — mâu thuẫn giữa các tài liệu (PRE-01)

Đối chiếu toàn bộ D1–D18 trong `docs/reports/VanDe_Mo.txt`. Mã C-xx giữ nguyên từ PRE-00 để truy vết.

**Nguyên tắc (PRE-01 mục 13):** docx là **baseline phát triển tạm thời**; mọi nguồn gốc được giữ nguyên để đối chiếu. Thứ tự ưu tiên docx > Excel > Pics > pptx là **PROVISIONAL** (D-008), **chưa** được nhóm phê duyệt. Phần duy nhất có xác nhận của người dùng: pptx chỉ là thông tin bổ sung. Cột "Phương án đề xuất" là đề xuất, không phải quyết định.

Trạng thái: `OPEN` (chờ nhóm), `PROVISIONAL` (đang dùng tạm cho phát triển), `RESOLVED` (đã có quyết định nội bộ, ghi rõ căn cứ). Không mục nào là `APPROVED`.

| ID | Nguồn 1 | Nguồn 2 | Nội dung khác biệt | Phương án đề xuất | Lý do | Ảnh hưởng yêu cầu | TC liên quan | Cần xác nhận | Trạng thái |
|---|---|---|---|---|---|---|---|---|---|
| D1 (C-01) | pptx slide 20 (Cài đặt: "Online (MQTT)") | docx 9.1, 14.2 (HTTPS REST) | Giao thức thiết bị–Cloud | HTTPS REST; không thêm MQTT broker | docx chi tiết hơn, có API contract; docx 14.2 đã nêu đề xuất REST | FR05, FR07–FR08, FR12, FR14 | TC_CLOUD_*, TC_CMD_*, TC_APP_001 | Cloud & App, SW | PROVISIONAL (P-005) |
| D2 (C-02) | pptx slide 21 (Lớp 2 "Supabase / ImgBB") | docx 3.1, 9.1; slide 17–18 (chỉ Supabase) | Thành phần lớp dự phòng | Chỉ Supabase; ImgBB → Scope Pending Approval (SP-07) | 3/4 nguồn chỉ có Supabase; FR08 ghi Supabase | FR08 | TC_CLOUD_002/004 | Cả nhóm | PROVISIONAL |
| D3 (C-03) | pptx slide 18 (Storage "trả về public URL") | docx 9.3 (bucket riêng tư); TC_SEC_001 | Quyền truy cập ảnh | Bucket riêng tư; `object_path`; App truy cập có quyền | Excel TC_SEC_001 yêu cầu từ chối tài khoản không có quyền; quyền riêng tư ảnh | FR07, FR08; NFR06 | TC_SEC_001, TC_CLOUD_001 | Cloud & App | PROVISIONAL (P-013) |
| D4 (C-04) | pptx slide 7 ("loại bỏ hoàn toàn báo động giả") | docx 6.3 (không tuyên bố tuyệt đối) | Cam kết chất lượng | Không tuyên bố tuyệt đối trong báo cáo/thuyết trình | Không thể chứng minh bằng thử nghiệm hữu hạn | Không đổi FR | TC_SEN_004/005 | Nhóm báo cáo | PROVISIONAL |
| D5 (C-05) | pptx slide 7 (ngắt GPIO13 "không bỏ sót sự kiện") | docx 6.3; TC_SEN_004/005 (xung < debounce bị lọc) | Cam kết phát hiện | Theo docx/Excel; ghi giới hạn vật lý | Excel định nghĩa hành vi nghiệm thu: xung < ngưỡng bị lọc | FR01, FR02 | TC_SEN_004, TC_SEN_005 | Nhóm báo cáo | PROVISIONAL |
| D6 (C-06) | pptx slide 5 (Telegram/email; cấu hình người nhận; khung giờ cảnh báo; thông báo mất điện/mất mạng) | docx FR01–FR15 (chỉ FCM qua backend); docx 3.3 | Phạm vi thông báo | **Không loại bỏ**; đưa vào `SCOPE_PENDING_APPROVAL.md` (SP-01…SP-04) | PRE-01 mục 4 yêu cầu không tự loại bỏ | Có thể thêm FR mới nếu duyệt | — (chưa có TC) | Cả nhóm | OPEN |
| D7 (C-07) | pptx slide 7 ("chỉ bật Camera và WiFi khi cửa mở") | docx FR05, FR06, FR12, FR14 (cần nhận cấu hình/lệnh, heartbeat) | Chế độ Wi-Fi | Wi-Fi duy trì khi khả dụng; camera chỉ chụp theo sự kiện/lệnh | FR06/FR12/FR14 không thực hiện được nếu Wi-Fi tắt | FR05, FR06, FR12, FR14 | TC_NET_*, TC_APP_001, TC_CMD_001 | SW, Cloud & App | PROVISIONAL (P-012) |
| D8 (C-08) | pptx slide 4 ("cấu hình độ nhạy theo loại cửa") | docx FR13 (chỉ thời gian hú, bật/tắt còi, thông báo) | Cấu hình độ nhạy từ xa | Debounce là hằng số firmware (P-001); cấu hình từ xa → SP-05 | FR13 không liệt kê | FR13 | TC_SEN_005 | Cả nhóm | OPEN |
| D9 (C-09) | pptx slide 18 ("ảnh chụp 2MP") | docx 8.1 (bắt đầu VGA) | Độ phân giải | VGA; nâng sau khi đo PSRAM/thời gian/mạng | Giảm rủi ro bộ nhớ và độ trễ | FR03; NFR01 | TC_CAM_001/003, TC_PERF_001 | SW | PROVISIONAL (P-006) |
| D10 (C-10) | pptx slide 22 (pin "4–7 giờ (ước tính)") | docx 2.2 (không cam kết pin); TC_PWR_001 | Thời lượng UPS | Chỉ ghi số đo thực tế | Chưa đo | NFR07 | TC_PWR_001 | HW | OPEN (chờ đo) |
| D11 (C-11) | pptx slide 9–11 (ESP32 ghi trực tiếp Storage/RTDB; App ghi cờ → ESP32 đọc) | docx 9.2 (ingress tự thiết kế qua backend, token thiết bị) | Kiến trúc truy cập Cloud | Ingress đã xác thực theo API_CONTRACT; nhóm Cloud cung cấp endpoint thật | Không đưa khóa quản trị vào firmware (TC_SEC_001) | FR07, FR08, FR06 | TC_CLOUD_*, TC_SEC_001 | Cloud & App | OPEN |
| D12 (C-12) | Pics/1.jpg, 2.jpg (chỉ Firebase) | docx 1.3, 3.1 (có Supabase) | Sơ đồ thiếu Supabase | Theo docx; cập nhật sơ đồ khi làm báo cáo | Bìa docx ghi sơ đồ chưa thể hiện Supabase | Không đổi FR | — | Nhóm báo cáo | PROVISIONAL |
| D13 (C-13) | Pics/1.jpg (dây 5V còi vẽ gần ESP32-CAM) | Pics/2.jpg, 3.jpg (5V còi từ UPS, đường riêng) | Đi dây nguồn còi | Theo bảng pinout 3.jpg; xác nhận thực tế (HW-08) | Bảng chân là tài liệu đấu nối chi tiết nhất | FR04 | TC_ALM_001, TC_ALM_006 | HW | OPEN |
| D14 (C-14) | docx 5.1 (`docs/TEST_CASES.md`) | VAI TRÒ mục 4 (`docs/testing/`) | Vị trí file test case | `docs/testing/TEST_CASES.md` | Theo cấu trúc dự án đã dựng | Không | — | — | RESOLVED (D-006, nội bộ) |
| D15 (C-15) | docx 6.2 (Disarmed: ảnh/log "Có (đề xuất)") | TC_ALM_002 precondition ("đã chốt chính sách vẫn chụp ảnh khi Disarmed") | Chính sách Disarmed đã chốt hay chưa | Coi là PROVISIONAL; tách cấu hình `DISARMED_CAPTURE_ENABLED` (AlarmPolicy) | Chưa có văn bản chấp thuận; liên quan quyền riêng tư | FR04, FR06 | TC_ALM_002 | Cả nhóm (quyền riêng tư) | OPEN (P-004) |
| D16 | Prompt Pack "Cách sử dụng" (`D:\IoT\SnapDoor_IoT`) | Workspace thực tế `D:\DoAn_IoT`; PRE-01 mục 1 | Thư mục dự án | `D:\DoAn_IoT` | PRE-01 nêu workspace chính thức | Không | — | — | RESOLVED (D-001; PRE-01 xác nhận) |
| D17 | Prompt Pack (BUILD_VERIFIED, MOCK/NATIVE PASS…) | Excel cột Status (data validation: NOT RUN/PASS/FAIL/BLOCKED) | Nhãn trạng thái | Status giữ 4 giá trị Excel; mức bằng chứng ở cột riêng | Không phá cấu trúc Excel gốc | Không | Toàn bộ 49 TC | QA nhóm | PROVISIONAL (D-009) |
| D18 | Prompt Pack (không nêu GPIO13/SD D3; không có tiêu chí duyệt tham số) | Phân tích pinout (R-03); PRE-01 mục 5 | Thiếu sót quy trình | Thêm HW-05/HW-06 vào checklist phần cứng; gate duyệt tham số D-011 | Rủi ro thật cần kiểm chứng; tham số cần duyệt trước khi chốt | FR01, FR09 | TC_SD_001, TC_SEN_001 | HW, cả nhóm | PROVISIONAL |

## Mâu thuẫn mới phát hiện khi rà soát PRE-01

| ID | Nguồn 1 | Nguồn 2 | Nội dung khác biệt | Phương án đề xuất | Ảnh hưởng | TC | Cần xác nhận | Trạng thái |
|---|---|---|---|---|---|---|---|---|
| D19 | TC_CLOUD_001 Expected ("không … tạo Pending cho event đã thành công theo cloud-first") | docx 11.4 (Durable Outbox tùy chọn: ghi SD trước upload) | Nếu bật Durable Outbox, mọi event đều có bản SD trước khi lên Cloud | Giữ cloud-first (mặc định); Durable Outbox chỉ bật khi được duyệt, khi đó cần bổ sung TC riêng, **không** sửa TC_CLOUD_001 | FR07, FR09 | TC_CLOUD_001, TC_CLOUD_002 | Cả nhóm | OPEN (O-003) |
| D20 | TC_APP_001 ("App xác định offline/online theo lần liên lạc cuối"; "ngưỡng offline đã thống nhất") | Chưa có văn bản thống nhất ngưỡng | Ngưỡng offline | 90 s (3 × heartbeat 30 s) | FR14 | TC_APP_001 | Cloud & App | PROVISIONAL (P-010) |
| D21 | TC_ALM_004 ("dung sai đã chốt") | Chưa có dung sai | Dung sai thời gian còi | Đề xuất ±1 s; đo thực tế | FR04 | TC_ALM_004 | Cả nhóm | OPEN |
| D22 | TC_SEN_005 (49/50/51 ms "theo độ phân giải lấy mẫu thực tế") | docx 7.1 (polling 1 ms) | Độ phân giải đo debounce phụ thuộc cách lấy mẫu | Ghi rõ độ phân giải khi đo; không đổi Expected | FR02 | TC_SEN_005 | SW | PROVISIONAL |
