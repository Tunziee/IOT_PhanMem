# SOURCE CONFLICTS — mâu thuẫn giữa các tài liệu

Thứ tự tham chiếu (Prompt Pack A.2): nguồn gốc dự án và phần cứng giữ nguyên; Word chi tiết hóa thiết kế; Excel quy định kịch bản nghiệm thu; pptx chỉ là thông tin bổ sung. Cột "Đề xuất" là phương án tạm, **không** tự áp dụng thay đổi yêu cầu — chờ nhóm xác nhận.

| ID | Nguồn A (vị trí) | Nguồn B (vị trí) | Nội dung mâu thuẫn | Đề xuất tạm | Cần ai chốt |
|---|---|---|---|---|---|
| C-01 | iot.pptx slide 20 (Cài đặt: "Online (MQTT)") | docx 9.1, 14.2 (HTTPS REST) | Giao thức thiết bị–Cloud | Theo docx: HTTPS REST. Không thêm MQTT broker | Cloud & App + SW |
| C-02 | slide 21 (Lớp 2: "Supabase / ImgBB") | docx 3.1, 9.1; slide 17–18 (chỉ Supabase) | Thành phần lớp dự phòng | Chỉ Supabase; ImgBB ngoài phạm vi | Cả nhóm |
| C-03 | slide 18 (Firebase Storage "Trả về public URL") | docx 9.3 (bucket riêng tư); TC_SEC_001 | Quyền truy cập ảnh | Bucket riêng tư, `object_path`, App truy cập có quyền | Cloud & App |
| C-04 | slide 7 ("loại bỏ hoàn toàn báo động giả") | docx 6.3 ("Không tuyên bố loại bỏ hoàn toàn báo động giả") | Cam kết chất lượng | Theo docx; không tuyên bố tuyệt đối | Báo cáo |
| C-05 | slide 7 (ngắt GPIO13 "không bỏ sót sự kiện") | docx 6.3 (sự kiện ngắn hơn ngưỡng debounce có thể bị bỏ qua); TC_SEN_004/005 | Cam kết phát hiện | Theo docx/Excel | Báo cáo |
| C-06 | slide 5 (Telegram Bot/email; cấu hình người nhận; khung giờ cảnh báo; thông báo mất điện) | docx FR01–FR15 (chỉ FCM qua backend); docx 3.3 (firmware không xác định được mất điện nếu không có tín hiệu UPS) | Phạm vi thông báo | Ngoài phạm vi firmware hiện tại; không triển khai khi chưa duyệt | Cả nhóm |
| C-07 | slide 7 ("Chỉ bật Camera và WiFi khi cửa mở") | docx FR05, FR06, FR12, FR14 (nhận cấu hình/lệnh từ xa, heartbeat → cần Wi-Fi thường trực) | Chế độ Wi-Fi | Wi-Fi thường trực để đáp ứng FR06/FR12/FR14 | SW + Cloud & App |
| C-08 | slide 4 ("Có thể cấu hình độ nhạy theo loại cửa") | docx FR13 (chỉ thời gian hú, bật/tắt còi, thông báo) | Cấu hình debounce từ xa | Debounce là hằng số cấu hình tại firmware (P-001); không đưa vào config từ xa khi chưa duyệt | SW |
| C-09 | slide 18 ("ảnh chụp 2MP") | docx 8.1 (bắt đầu VGA, nâng nếu PSRAM/mạng cho phép) | Độ phân giải | VGA trước, đo rồi quyết định | SW |
| C-10 | slide 22 (pin "4 – 7 giờ (ước tính)") | docx 2.2 (không cam kết thời lượng pin); TC_PWR_001 | Thời lượng UPS | Chỉ ghi số đo thực tế | HW |
| C-11 | slide 9–11 (ESP32 ghi trực tiếp Firebase Storage/RTDB; App ghi cờ → ESP32 đọc cờ) | docx 9.2 (API ingress tự thiết kế qua backend, token thiết bị) | Kiến trúc truy cập Cloud | Theo docx: ingress đã xác thực; nhóm Cloud cung cấp endpoint thật | Cloud & App |
| C-12 | Pics/1.jpg, Pics/2.jpg (chỉ có Firebase) | docx 1.3, 3.1 (có Supabase dự phòng) | Sơ đồ kiến trúc thiếu Supabase | Theo docx (bìa docx đã ghi chú sơ đồ chưa thể hiện Supabase) | Báo cáo |
| C-13 | Pics/1.jpg (dây 5V còi vẽ gần chân ESP32-CAM) | Pics/3.jpg, 2.jpg (còi lấy 5V trực tiếp từ UPS, đường riêng) | Đi dây nguồn còi | Theo bảng pinout 3.jpg; xác nhận thực tế (R-16) | HW |
| C-14 | docx 5.1 (`docs/TEST_CASES.md`) | VAI TRÒ mục 4 (thư mục `docs/testing/`) | Vị trí file test case | `docs/testing/TEST_CASES.md` (D-006) | — |
| C-15 | docx 6.2 (Disarmed: ảnh/log "Có (đề xuất)") | TC_ALM_002 precondition ("đã chốt chính sách vẫn chụp ảnh khi Disarmed") | Chính sách Disarmed đã chốt hay chưa | Coi là PROVISIONAL (P-004) đến khi nhóm xác nhận bằng văn bản | Cả nhóm |
