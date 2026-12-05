# SCOPE PENDING APPROVAL — chức năng chưa nằm trong FR01–FR15

Các chức năng được nhắc trong `iot.pptx` (hoặc nguồn khác) nhưng **chưa** có trong FR01–FR15 (docx 2.1). Theo PRE-01 mục 4: **không tự loại bỏ**, cũng **không tự triển khai**. Chờ nhóm quyết định đưa vào phạm vi (thêm FR + TC) hay loại bỏ.

| ID | Chức năng | Nguồn | Phụ thuộc / ghi chú kỹ thuật | Ảnh hưởng nếu được duyệt | Trạng thái |
|---|---|---|---|---|---|
| SP-01 | Gửi ảnh + tin nhắn qua Telegram Bot hoặc email | pptx slide 5 | Nên do backend gửi (không đặt bot token/SMTP trong firmware) | FR mới; TC mới; API backend | PENDING |
| SP-02 | Cấu hình người nhận cảnh báo | pptx slide 5 | Thuộc App/backend | FR13 mở rộng | PENDING |
| SP-03 | Khung giờ cảnh báo (lịch Arm/Disarm theo giờ) | pptx slide 5 | Cần thời gian hợp lệ (NTP); xử lý khi `time_valid=false` | FR06/FR13 mở rộng | PENDING |
| SP-04 | Thông báo trạng thái mất điện / mất mạng cho người dùng | pptx slide 5 | Mất điện: cần tín hiệu UPS (HW-11) — firmware không tự suy ra; mất mạng: backend suy ra từ heartbeat (FR14) | FR14 mở rộng; phần cứng | PENDING |
| SP-05 | Cấu hình độ nhạy (debounce) theo loại cửa, từ xa | pptx slide 4 | Cần giới hạn an toàn; ảnh hưởng TC_SEN_004/005 | FR13 mở rộng | PENDING |
| SP-06 | Chụp chuỗi ảnh khi phát hiện sự kiện | pptx slide 4 | Bộ nhớ PSRAM, `MAX_JPEG_IN_FLIGHT`, độ trễ upload | FR03 mở rộng | PENDING |
| SP-07 | Lưu dự phòng lên ImgBB | pptx slide 21 | Dịch vụ thứ ba, ảnh public — xung đột bucket riêng tư (D3) | FR08 mở rộng | PENDING |
| SP-08 | Lưu ảnh lên Google Drive | pptx slide 4 ("Firebase, Google Drive…") | Cần OAuth phía backend | FR mới | PENDING |
| SP-09 | Ảnh độ phân giải 2MP | pptx slide 18 | Thử sau khi đo VGA (D9) | FR03 | PENDING |
| SP-10 | Module SIM 4G/LTE dự phòng mạng | pptx slide 22 ("Hướng phát triển") | Phần cứng mới | Ngoài phạm vi hiện tại | PENDING |
| SP-11 | Mini-UPS 12V cho router Wi-Fi | pptx slide 22 ("Hướng phát triển") | Phần cứng, không thuộc firmware | Ngoài phạm vi firmware | PENDING |

Không thuộc danh sách này (đã bị loại theo hướng dẫn rõ ràng, không cần duyệt lại trừ khi có yêu cầu mới): MQTT broker, AI/ML, nhận diện khuôn mặt, stream 24/7, OTA (Prompt Pack A.3; PRE-01 mục 4).
