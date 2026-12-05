# TEST CASES — SnapDoor IoT

> Sinh tự động bởi `scripts/extract_reference.py` từ `docs/reference/TestCase_SnapDoor_IoT.xlsx`
> (sheet `49_TestCase_SnapDoor`). **Nguyên văn** 7 cột gốc; không sửa TC-ID / Expected Result. Không chỉnh tay file này —
> sửa nguồn Excel (do nhóm duyệt) rồi chạy lại script. Kết quả thực thi ghi ở file kết quả riêng, không ở đây.

Tổng số test case: **49**

| Nhóm | Số TC | TC-ID |
|---|---|---|
| ENV | 1 | TC_ENV_001 |
| SEN | 7 | TC_SEN_001, TC_SEN_002, TC_SEN_003, TC_SEN_004, TC_SEN_005, TC_SEN_006, TC_SEN_007 |
| ALM | 6 | TC_ALM_001, TC_ALM_002, TC_ALM_003, TC_ALM_004, TC_ALM_005, TC_ALM_006 |
| CAM | 3 | TC_CAM_001, TC_CAM_002, TC_CAM_003 |
| SD | 4 | TC_SD_001, TC_SD_002, TC_SD_003, TC_SD_004 |
| NET | 4 | TC_NET_001, TC_NET_002, TC_NET_003, TC_NET_004 |
| CLOUD | 6 | TC_CLOUD_001, TC_CLOUD_002, TC_CLOUD_003, TC_CLOUD_004, TC_CLOUD_005, TC_CLOUD_006 |
| SYNC | 4 | TC_SYNC_001, TC_SYNC_002, TC_SYNC_003, TC_SYNC_004 |
| EVT | 3 | TC_EVT_001, TC_EVT_002, TC_EVT_003 |
| CFG | 3 | TC_CFG_001, TC_CFG_002, TC_CFG_003 |
| CMD | 2 | TC_CMD_001, TC_CMD_002 |
| APP | 2 | TC_APP_001, TC_APP_002 |
| PWR | 1 | TC_PWR_001 |
| PERF | 2 | TC_PERF_001, TC_PERF_002 |
| SEC | 1 | TC_SEC_001 |

## Thông tin sheet

- Project Name: SnapDoor IoT
- Module Name: Firmware ESP32-CAM / Tích hợp Cloud & App
- Version 1.0
- Reference Document: SnapDoor_IoT_Thiet_Ke_Phan_Mem.docx (mục 2–13); iot.pptx (slide 17–22)
- Created by:
- Date of creation: 01/12/2026
- Date of review:
- 49 TEST CASE CHO PHẦN MỀM SNAPDOOR IoT – ESP32-CAM

## Danh sách

| TC-ID | Title | Precondition | Steps | Expected Result | Actual | Status |
|---|---|---|---|---|---|---|
| TC_ENV_001 | Build và nạp firmware | VS Code, PlatformIO; board ESP32-CAM AI-Thinker kết nối USB-UART. | 1. Chạy pio run.<br>2. Chạy pio run -t upload.<br>3. Reset board và mở Serial Monitor 115200. | Build và upload thành công; board chạy bình thường, log khởi tạo hiển thị, không reset liên tục. |  | NOT RUN |
| TC_SEN_001 | Đọc trạng thái cửa ban đầu | MC-38 nối GPIO13/GND; đã xác minh mức logic. | 1. Khởi động khi cửa đóng, đọc log.<br>2. Tắt/bật nguồn khi cửa mở, đọc log. | Trạng thái CLOSED/OPEN khớp thực tế ở mỗi lần khởi động; không nhầm cạnh mở mới. |  | NOT RUN |
| TC_SEN_002 | Phát hiện mở và đóng cửa | Board đã khởi động; cửa đóng ổn định. | 1. Mở cửa, chờ ổn định.<br>2. Đóng cửa, chờ ổn định.<br>3. Đối chiếu log. | Có đúng một DOOR_OPEN cho lần mở; trạng thái chuyển OPEN rồi CLOSED chính xác. |  | NOT RUN |
| TC_SEN_003 | Giữ cửa mở lâu | Cửa đóng; camera và log hoạt động. | 1. Mở cửa.<br>2. Giữ mở 60 giây.<br>3. Kiểm tra số event mới. | Chỉ một event mở cửa; không phát sinh ảnh/log lặp do giữ HIGH. |  | NOT RUN |
| TC_SEN_004 | Chống nhiễu ngắn | Ngưỡng debounce cấu hình 50 ms; có công cụ mô phỏng tín hiệu an toàn 3,3V. | 1. Tạo xung mở 20 ms rồi trả trạng thái đóng.<br>2. Lặp 10 lần.<br>3. Kiểm tra log và còi. | Không xác nhận DOOR_OPEN và không kích hoạt còi từ các xung ngắn hơn ngưỡng. |  | NOT RUN |
| TC_SEN_005 | Kiểm tra ngưỡng debounce | Đã xác nhận ngưỡng 50 ms; có bộ tạo xung hoặc mô phỏng. | 1. Thử tín hiệu ổn định 49, 50 và 51 ms, trở về đóng giữa các lần.<br>2. Lặp và ghi thời điểm xác nhận. | 49 ms bị lọc; từ 50 ms được xác nhận theo độ phân giải lấy mẫu thực tế; ghi sai lệch nếu có. |  | NOT RUN |
| TC_SEN_006 | Mở cửa nhiều lần liên tiếp | Cửa đóng; các module sẵn sàng. | 1. Mở/đóng 10 lần, mỗi trạng thái ổn định trên ngưỡng.<br>2. Đối chiếu event_id và số lần mở. | 10 sự kiện mở hợp lệ, ID riêng; trạng thái cuối đúng; không treo. |  | NOT RUN |
| TC_SEN_007 | Cạnh mở khi đang upload | Cloud staging có thể trì hoãn phản hồi; thiết bị online. | 1. Mở cửa để bắt đầu upload.<br>2. Đóng rồi mở lại trong thời gian upload.<br>3. Kiểm tra log cảm biến và hàng đợi. | Cạnh mở thứ hai vẫn được nhận; không bị chặn bởi HTTP; nếu quá tải phải ghi nhận lỗi rõ ràng. |  | NOT RUN |
| TC_ALM_001 | Armed và bật còi | armed=true, buzzer_enabled=true; cửa đóng; module còi tương thích 3,3V. | 1. Mở cửa.<br>2. Quan sát còi, ảnh và metadata. | Còi bật; tạo ảnh/log với armed=true và buzzer=true; cảnh báo theo cấu hình. |  | NOT RUN |
| TC_ALM_002 | Disarmed và mở cửa | armed=false; đã chốt chính sách vẫn chụp ảnh khi Disarmed. | 1. Mở cửa.<br>2. Quan sát còi, log, ảnh và push. | Không hú còi, không gửi cảnh báo an ninh; ảnh/log được ghi theo chính sách đã chốt. |  | NOT RUN |
| TC_ALM_003 | Armed nhưng tắt chức năng còi | armed=true, buzzer_enabled=false; cửa đóng. | 1. Mở cửa.<br>2. Theo dõi còi và bản ghi sự kiện. | Không hú; vẫn chụp ảnh và ghi event, cảnh báo theo notification_enabled. |  | NOT RUN |
| TC_ALM_004 | Còi tự tắt theo timer | armed=true; buzzer_duration=30 giây. | 1. Mở cửa.<br>2. Đo thời gian còi bật.<br>3. Mở/đóng cửa hoặc quan sát log trong lúc còi hoạt động. | Còi tự tắt sau khoảng 30 giây theo dung sai đã chốt; xử lý thiết bị không bị chặn. |  | NOT RUN |
| TC_ALM_005 | Disarm khi đang hú | Còi đang bật do sự kiện mở cửa; mạng hoạt động. | 1. Gửi lệnh Disarm từ App hoặc API staging.<br>2. Kiểm tra applied config và còi. | Còi tắt ngay khi firmware áp dụng cấu hình; phản hồi trạng thái DISARMED. |  | NOT RUN |
| TC_ALM_006 | Khởi động không hú còi ngoài ý muốn | Còi và SD đã đấu nối theo pinout; cửa đóng. | 1. Khởi động lại 5 lần.<br>2. Quan sát chân điều khiển và tiếng còi. | Còi mặc định tắt; không hú do boot; board khởi động ổn định. |  | NOT RUN |
| TC_CAM_001 | Chụp JPEG thành công | OV2640 gắn đúng; camera đã init; có đủ bộ nhớ. | 1. Mở cửa hoặc gửi lệnh test ảnh hợp lệ.<br>2. Lấy ảnh từ nơi lưu.<br>3. Mở ảnh bằng trình xem. | JPEG mở được, dung lượng lớn hơn 0, hình ảnh phản ánh cảnh thực tế. |  | NOT RUN |
| TC_CAM_002 | Camera khởi tạo hoặc chụp lỗi | Môi trường test có cơ chế giả lập lỗi camera hoặc tháo camera khi tắt nguồn. | 1. Khởi động hoặc kích hoạt lỗi capture.<br>2. Mở cửa khi Armed.<br>3. Kiểm tra log và còi. | Ghi image_status=ERROR; không khai báo ảnh thành công; vẫn nhận sự kiện và điều khiển còi. |  | NOT RUN |
| TC_CAM_003 | Chụp nhiều ảnh và giải phóng buffer | Camera hoạt động; có log heap/PSRAM. | 1. Chụp 50 lần cách nhau đủ thời gian xử lý.<br>2. Theo dõi heap và lỗi camera.<br>3. Kiểm tra các JPEG. | Không treo, không rò rỉ bộ nhớ tăng liên tục; ảnh hợp lệ hoặc lỗi được ghi rõ. |  | NOT RUN |
| TC_SD_001 | SD 1-bit hoạt động cùng GPIO | microSD hợp lệ; camera, MC-38, còi đã nối. | 1. Khởi tạo SD 1-bit.<br>2. Ngắt Wi-Fi, mở cửa khi Armed.<br>3. Đọc JPEG/JSON trên thẻ và kiểm tra còi. | Ảnh và metadata đọc được; cảm biến/còi vẫn đúng, không xung đột GPIO12/13. |  | NOT RUN |
| TC_SD_002 | Thẻ nhớ không có hoặc init thất bại | Cloud không khả dụng; tháo SD khi tắt nguồn. | 1. Khởi động không có thẻ.<br>2. Mở cửa khi Armed.<br>3. Kiểm tra log. | Báo lỗi SD; vẫn phát hiện và hú còi; không đánh dấu lưu Pending thành công. |  | NOT RUN |
| TC_SD_003 | Thẻ nhớ đầy hoặc ghi thất bại | SD test gần đầy; Cloud không khả dụng. | 1. Mở cửa để tạo ảnh vượt dung lượng còn lại.<br>2. Kiểm tra log, dữ liệu Pending trước đó.<br>3. Tiếp tục mở cửa. | Báo lỗi ghi; không tạo dấu ready cho bản ghi chưa hoàn chỉnh; không xóa Pending cũ âm thầm; giám sát vẫn chạy. |  | NOT RUN |
| TC_SD_004 | Phục hồi file Pending ghi dở | Có thẻ SD staging chứa JPG/JSON thiếu hoặc file tạm, chưa có dấu ready. | 1. Khởi động board.<br>2. Kiểm tra danh sách Pending.<br>3. Khôi phục mạng. | Không gửi bản ghi chưa hoàn chỉnh như event hợp lệ; log lỗi hoặc phục hồi theo quy tắc đã chốt. |  | NOT RUN |
| TC_NET_001 | Kết nối Wi-Fi thành công | Wi-Fi 2,4 GHz và thông tin xác thực hợp lệ. | 1. Khởi động firmware.<br>2. Kiểm tra log IP và trạng thái.<br>3. Gọi API staging. | Thiết bị kết nối, có IP; truy cập Cloud khi endpoint hoạt động. |  | NOT RUN |
| TC_NET_002 | Wi-Fi sai mật khẩu hoặc không có AP | Cấu hình Wi-Fi không hợp lệ; SD hoạt động. | 1. Khởi động.<br>2. Mở cửa trong lúc chờ kết nối.<br>3. Quan sát retry. | Không treo hoặc chờ vô hạn; chức năng cục bộ tiếp tục, retry có giới hạn/backoff. |  | NOT RUN |
| TC_NET_003 | Mất Wi-Fi khi đang giám sát | Thiết bị đang online; SD hoạt động. | 1. Tắt AP test.<br>2. Mở cửa khi Armed.<br>3. Kiểm tra còi, ảnh và thư mục Pending. | Chuyển offline; vẫn chụp và hú theo cấu hình; lưu ảnh/JSON trên SD, không báo đã gửi. |  | NOT RUN |
| TC_NET_004 | Tự kết nối lại Wi-Fi | Thiết bị offline do AP tắt; thông tin Wi-Fi vẫn đúng. | 1. Bật lại AP.<br>2. Theo dõi Serial Monitor.<br>3. Kiểm tra trạng thái online. | Kết nối tự động không cần reset; bắt đầu đồng bộ Pending theo quy tắc. |  | NOT RUN |
| TC_CLOUD_001 | Firebase lưu ảnh và metadata thành công | Firebase staging, token thiết bị hợp lệ; Supabase và SD sẵn sàng. | 1. Mở cửa.<br>2. Kiểm tra ảnh Storage và log RTDB cùng ID.<br>3. Kiểm tra log fallback. | Cả ảnh và metadata được xác nhận; không gọi Supabase hoặc tạo Pending cho event đã thành công theo cloud-first. |  | NOT RUN |
| TC_CLOUD_002 | Firebase lỗi tạm thời, Supabase thành công | Firebase staging giả lập 503/timeout; Supabase hoạt động. | 1. Mở cửa.<br>2. Theo dõi thứ tự request.<br>3. Kiểm tra ảnh và log Supabase. | Thử Firebase trước, chuyển Supabase, dùng cùng event_id; không tạo Pending khi đã lưu đầy đủ. |  | NOT RUN |
| TC_CLOUD_003 | Firebase upload ảnh OK nhưng metadata lỗi | Firebase staging cho upload nhưng từ chối ghi metadata; Supabase hoạt động. | 1. Mở cửa.<br>2. Kiểm tra phản hồi hai bước.<br>3. Đối chiếu ID và nơi lưu cuối. | Không coi Firebase đã SYNCED chỉ vì ảnh upload thành công; fallback/retry cùng ID, App loại trùng nếu cần. |  | NOT RUN |
| TC_CLOUD_004 | Cả Firebase và Supabase đều lỗi | Hai endpoint staging trả lỗi; Wi-Fi và SD hoạt động. | 1. Mở cửa.<br>2. Kiểm tra thứ tự API và file SD. | Firebase rồi Supabase thất bại; tạo Pending đủ JPEG, JSON và dấu ready; không báo SYNCED. |  | NOT RUN |
| TC_CLOUD_005 | Xác thực bị từ chối | Token test hết hạn/sai quyền; endpoint trả 401/403. | 1. Mở cửa.<br>2. Theo dõi log và retry.<br>3. Kiểm tra dữ liệu dự phòng. | Không retry vô hạn; ghi lỗi quyền; fallback hoặc lưu SD; không in token. |  | NOT RUN |
| TC_CLOUD_006 | TLS không hợp lệ | Endpoint test có chứng chỉ không tin cậy; SD hoạt động. | 1. Gửi event tới endpoint test.<br>2. Theo dõi lỗi TLS và luồng dự phòng. | Không bỏ qua xác minh TLS; từ chối kết nối; dùng đường dự phòng hợp lệ. |  | NOT RUN |
| TC_SYNC_001 | Đồng bộ Pending khi mạng trở lại | Có ít nhất 3 event Pending hợp lệ; Cloud đã sẵn sàng. | 1. Khôi phục mạng.<br>2. Theo dõi lần lượt event_id.<br>3. Kiểm tra Cloud và thư mục Pending. | Mỗi event được lưu đầy đủ; chỉ xóa/chuyển Pending sau ACK thành công. |  | NOT RUN |
| TC_SYNC_002 | Mất ACK sau khi Cloud đã lưu | API staging lưu event nhưng mô phỏng mất phản hồi. | 1. Gửi event.<br>2. Cho firmware thử lại cùng ID.<br>3. Kiểm tra database và lịch sử/FCM. | Upsert không tạo bản ghi trùng trong cùng Cloud; App hợp nhất ID giữa hai Cloud; không phát lại FCM cho cùng event nếu backend hỗ trợ. |  | NOT RUN |
| TC_SYNC_003 | Backoff khi Cloud tiếp tục lỗi | Pending hợp lệ; mạng có nhưng API trả 503/429. | 1. Bắt đầu retry.<br>2. Ghi thời gian các lần thử.<br>3. Mở cửa trong lúc chờ. | Khoảng chờ tăng theo cấu hình đề xuất 5/10/20/40/60 giây (có thể jitter); giám sát cửa tiếp tục. |  | NOT RUN |
| TC_SYNC_004 | Khôi phục hàng đợi sau reboot | Có Pending hoàn chỉnh trên SD; Cloud chưa khả dụng. | 1. Reset ESP32.<br>2. Kiểm tra hàng đợi phục hồi.<br>3. Bật Cloud và theo dõi đồng bộ. | Pending giữ nguyên qua reboot; gửi lại đúng ID, không mất dữ liệu đã ghi hoàn tất. |  | NOT RUN |
| TC_EVT_001 | Event ID duy nhất sau reboot | Firmware có cơ chế UUID hoặc bộ đếm bền vững. | 1. Tạo 5 sự kiện.<br>2. Reset board, tạo thêm 5.<br>3. So sánh ID. | 10 ID khác nhau; metadata gắn đúng ảnh. |  | NOT RUN |
| TC_EVT_002 | Đồng bộ NTP và thời gian sự kiện | Wi-Fi/ NTP sẵn sàng; có đồng hồ tham chiếu. | 1. Chờ NTP đồng bộ.<br>2. Mở cửa.<br>3. So sánh timestamp và thời điểm thực tế. | time_valid=true; thời gian UTC hợp lệ, App hiển thị đúng múi giờ; sai lệch được đo. |  | NOT RUN |
| TC_EVT_003 | Chưa đồng bộ NTP sau khởi động | Khởi động offline, chưa có thời gian hợp lệ. | 1. Mở cửa.<br>2. Đọc metadata Pending.<br>3. Khôi phục mạng và kiểm tra timestamp. | timestamp=null, time_valid=false, có boot_id/uptime_ms; received_at nếu có là trường riêng, không giả thời gian xảy ra. |  | NOT RUN |
| TC_CFG_001 | Đổi Arm/Disarm từ xa | App/API staging hoạt động; thiết bị online. | 1. Gửi cấu hình Armed phiên bản mới.<br>2. Kiểm tra applied config/version.<br>3. Gửi Disarmed và mở cửa. | Thiết bị áp dụng đúng phiên bản, phản hồi trạng thái thực tế; còi theo chế độ mới. |  | NOT RUN |
| TC_CFG_002 | Cấu hình không hợp lệ hoặc phiên bản cũ | Có cấu hình hợp lệ lưu trên board; API test. | 1. Gửi buzzer_duration âm, sai kiểu hoặc version cũ.<br>2. Kiểm tra trạng thái đang áp dụng. | Từ chối cấu hình sai/cũ, giữ cấu hình hợp lệ gần nhất; có log lỗi. |  | NOT RUN |
| TC_CFG_003 | Khôi phục cấu hình khi offline sau reboot | Đã lưu cấu hình hợp lệ vào NVS; Wi-Fi tắt. | 1. Reset board.<br>2. Mở cửa.<br>3. Kiểm tra config và còi. | Khôi phục cấu hình hợp lệ gần nhất; không tự đổi Armed/Disarmed do mất mạng. |  | NOT RUN |
| TC_CMD_001 | Lệnh test còi và test ảnh hợp lệ | API staging; command_id mới, chưa hết hạn; thiết bị online. | 1. Gửi TEST_BUZZER và TEST_CAPTURE lần lượt.<br>2. Kiểm tra còi, JPEG và ACK từng lệnh. | Mỗi lệnh hợp lệ thực hiện một lần, ACK đúng kết quả; không nhầm event mở cửa. |  | NOT RUN |
| TC_CMD_002 | Lệnh trùng hoặc hết hạn | Đã chạy một command_id; có đồng hồ hợp lệ. | 1. Gửi lại cùng ID.<br>2. Gửi lệnh mới đã hết hạn.<br>3. Kiểm tra log và ACK. | Không thực hiện lại lệnh trùng; lệnh hết hạn bị từ chối; không tạo ảnh/còi ngoài ý muốn. |  | NOT RUN |
| TC_APP_001 | Heartbeat và trạng thái thiết bị | API/App staging đã tích hợp; firmware online. | 1. Quan sát heartbeat và trạng thái cửa.<br>2. Ngắt Wi-Fi, chờ ngưỡng offline đã thống nhất.<br>3. Khôi phục Wi-Fi. | Heartbeat có trạng thái, applied config và pending_count; App xác định offline/online theo lần liên lạc cuối. |  | NOT RUN |
| TC_APP_002 | Push cảnh báo đúng cấu hình | Firebase/FCM backend và App test hoạt động; Armed; bật thông báo. | 1. Mở cửa.<br>2. Kiểm tra thông báo và ID sự kiện.<br>3. Tắt notification_enabled rồi thử lại. | Lần đầu nhận push liên kết đúng event; lần sau không push, ảnh/log vẫn ghi; không dùng khóa quản trị trên thiết bị. |  | NOT RUN |
| TC_PWR_001 | Ngắt adapter, UPS duy trì thiết bị | UPS, pin bảo vệ và nguồn đã được nhóm phần cứng xác nhận an toàn. | 1. Ngắt nguồn adapter (không tháo dây pin).<br>2. Mở cửa khi đang dùng UPS.<br>3. Cấp nguồn lại, kiểm tra log/reset. | Nếu UPS đủ tải, thiết bị tiếp tục giám sát, không reset ngoài ý muốn; ghi thời gian thực tế và trạng thái mạng. |  | NOT RUN |
| TC_PERF_001 | Đo độ trễ phát hiện và cảnh báo | Có đồng hồ tham chiếu, Serial log, Cloud/App test; mạng ổn định. | 1. Mở cửa 20 lần hợp lệ.<br>2. Ghi t0–t4 theo mục 13.2 tài liệu.<br>3. Tính trung vị và lớn nhất. | Có số liệu thực đo; phát hiện hướng tới ≤2 giây theo mục tiêu; báo cáo độ trễ chụp/upload/push riêng, không tự đánh giá PASS nếu SLA chưa chốt. |  | NOT RUN |
| TC_PERF_002 | Hàng đợi đầy khi nhiều sự kiện | Queue hữu hạn; Cloud staging chậm; SD hoạt động. | 1. Tạo nhiều cạnh mở hợp lệ đến khi queue đầy.<br>2. Theo dõi còi, log, heap và Pending.<br>3. Cho mạng bình thường trở lại. | Không treo; ưu tiên cảnh báo tại chỗ; thử lưu SD và ghi bộ đếm lỗi nếu không lưu được; xử lý backlog có giới hạn. |  | NOT RUN |
| TC_SEC_001 | Bảo vệ bí mật và dữ liệu ảnh | Có mã nguồn firmware, repository test và bucket private staging. | 1. Kiểm tra .gitignore và source.<br>2. Kiểm tra Serial log khi lỗi auth.<br>3. Thử truy cập ảnh bằng tài khoản test không có quyền. | Không commit/in mật khẩu, token hay service_role/service account; ảnh bị từ chối với tài khoản không có quyền. |  | NOT RUN |
