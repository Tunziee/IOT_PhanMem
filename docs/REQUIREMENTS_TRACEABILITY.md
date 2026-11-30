# REQUIREMENTS TRACEABILITY — SnapDoor IoT

Liên kết FR01–FR15 → module → TC-ID gốc (Excel) → bằng chứng → trạng thái. Mapping FR↔TC do agent lập từ nội dung Title/Expected (Excel không có cột FR) — **cần nhóm review**.
Trạng thái hợp lệ: NOT RUN, BUILD_VERIFIED, MOCK/NATIVE PASS, HW/SERVICE PASS, FAIL, BLOCKED. Tại PRE-00 chưa có module nghiệp vụ → mọi TC = NOT RUN.

Phủ: 15/15 FR có TC; 49/49 TC có ít nhất một FR/NFR (kiểm tra tự động khi sinh file).

## 1. FR → module → TC

| FR | Yêu cầu | Module | TC-ID | Bằng chứng | Trạng thái |
|---|---|---|---|---|---|
| FR01 | Đọc cảm biến | DoorSensor | TC_SEN_001, TC_SEN_002 | — | NOT RUN |
| FR02 | Chống nhiễu | DoorSensor, EventManager | TC_SEN_002, TC_SEN_003, TC_SEN_004, TC_SEN_005, TC_SEN_006, TC_SEN_007 | — | NOT RUN |
| FR03 | Chụp ảnh | Camera | TC_CAM_001, TC_CAM_002, TC_CAM_003 | — | NOT RUN |
| FR04 | Điều khiển còi | Buzzer, EventManager | TC_ALM_001, TC_ALM_002, TC_ALM_003, TC_ALM_004, TC_ALM_005, TC_ALM_006 | — | NOT RUN |
| FR05 | Wi-Fi | WiFiManager | TC_NET_001, TC_NET_002, TC_NET_003, TC_NET_004 | — | NOT RUN |
| FR06 | Arm/Disarm | ConfigManager, Buzzer | TC_CFG_001, TC_ALM_002, TC_ALM_005 | — | NOT RUN |
| FR07 | Firebase | FirebaseService, SyncManager | TC_CLOUD_001, TC_CLOUD_003, TC_CLOUD_005, TC_CLOUD_006 | — | NOT RUN |
| FR08 | Supabase | SupabaseService, SyncManager | TC_CLOUD_002, TC_CLOUD_003, TC_CLOUD_004 | — | NOT RUN |
| FR09 | microSD | SDStorage, SyncManager | TC_SD_001, TC_SD_002, TC_SD_003, TC_SD_004, TC_NET_003, TC_CLOUD_004 | — | NOT RUN |
| FR10 | Đồng bộ lại | SyncManager, SDStorage | TC_SYNC_001, TC_SYNC_002, TC_SYNC_003, TC_NET_004 | — | NOT RUN |
| FR11 | Nhật ký | EventManager, TimeService, Logger | TC_EVT_001, TC_EVT_002, TC_EVT_003 | — | NOT RUN |
| FR12 | Test từ xa | CommandManager, Buzzer, Camera | TC_CMD_001, TC_CMD_002 | — | NOT RUN |
| FR13 | Cấu hình | ConfigManager | TC_CFG_002, TC_ALM_003, TC_ALM_004, TC_APP_002 | — | NOT RUN |
| FR14 | Heartbeat | WiFiManager, cloud services | TC_APP_001 | — | NOT RUN |
| FR15 | Khôi phục | ConfigManager, SDStorage, SyncManager | TC_CFG_003, TC_SYNC_004, TC_SD_004 | — | NOT RUN |

## 2. TC → FR/NFR (49 test case, Title nguyên văn Excel)

| TC-ID | Title | FR / NFR | Status Excel gốc | Trạng thái dự án | Bằng chứng |
|---|---|---|---|---|---|
| TC_ENV_001 | Build và nạp firmware | Môi trường build/nạp (NFR, TC_ENV) | NOT RUN | NOT RUN | — |
| TC_SEN_001 | Đọc trạng thái cửa ban đầu | FR01 | NOT RUN | NOT RUN | — |
| TC_SEN_002 | Phát hiện mở và đóng cửa | FR01, FR02 | NOT RUN | NOT RUN | — |
| TC_SEN_003 | Giữ cửa mở lâu | FR02 | NOT RUN | NOT RUN | — |
| TC_SEN_004 | Chống nhiễu ngắn | FR02 | NOT RUN | NOT RUN | — |
| TC_SEN_005 | Kiểm tra ngưỡng debounce | FR02 | NOT RUN | NOT RUN | — |
| TC_SEN_006 | Mở cửa nhiều lần liên tiếp | FR02 | NOT RUN | NOT RUN | — |
| TC_SEN_007 | Cạnh mở khi đang upload | FR02, NFR02 | NOT RUN | NOT RUN | — |
| TC_ALM_001 | Armed và bật còi | FR04 | NOT RUN | NOT RUN | — |
| TC_ALM_002 | Disarmed và mở cửa | FR04, FR06 | NOT RUN | NOT RUN | — |
| TC_ALM_003 | Armed nhưng tắt chức năng còi | FR04, FR13 | NOT RUN | NOT RUN | — |
| TC_ALM_004 | Còi tự tắt theo timer | FR04, FR13, NFR02 | NOT RUN | NOT RUN | — |
| TC_ALM_005 | Disarm khi đang hú | FR04, FR06 | NOT RUN | NOT RUN | — |
| TC_ALM_006 | Khởi động không hú còi ngoài ý muốn | FR04 | NOT RUN | NOT RUN | — |
| TC_CAM_001 | Chụp JPEG thành công | FR03 | NOT RUN | NOT RUN | — |
| TC_CAM_002 | Camera khởi tạo hoặc chụp lỗi | FR03 | NOT RUN | NOT RUN | — |
| TC_CAM_003 | Chụp nhiều ảnh và giải phóng buffer | FR03 | NOT RUN | NOT RUN | — |
| TC_SD_001 | SD 1-bit hoạt động cùng GPIO | FR09 | NOT RUN | NOT RUN | — |
| TC_SD_002 | Thẻ nhớ không có hoặc init thất bại | FR09 | NOT RUN | NOT RUN | — |
| TC_SD_003 | Thẻ nhớ đầy hoặc ghi thất bại | FR09 | NOT RUN | NOT RUN | — |
| TC_SD_004 | Phục hồi file Pending ghi dở | FR09, FR15 | NOT RUN | NOT RUN | — |
| TC_NET_001 | Kết nối Wi-Fi thành công | FR05 | NOT RUN | NOT RUN | — |
| TC_NET_002 | Wi-Fi sai mật khẩu hoặc không có AP | FR05, NFR02, NFR04 | NOT RUN | NOT RUN | — |
| TC_NET_003 | Mất Wi-Fi khi đang giám sát | FR05, FR09, NFR04 | NOT RUN | NOT RUN | — |
| TC_NET_004 | Tự kết nối lại Wi-Fi | FR05, FR10 | NOT RUN | NOT RUN | — |
| TC_CLOUD_001 | Firebase lưu ảnh và metadata thành công | FR07 | NOT RUN | NOT RUN | — |
| TC_CLOUD_002 | Firebase lỗi tạm thời, Supabase thành công | FR08 | NOT RUN | NOT RUN | — |
| TC_CLOUD_003 | Firebase upload ảnh OK nhưng metadata lỗi | FR07, FR08 | NOT RUN | NOT RUN | — |
| TC_CLOUD_004 | Cả Firebase và Supabase đều lỗi | FR08, FR09 | NOT RUN | NOT RUN | — |
| TC_CLOUD_005 | Xác thực bị từ chối | FR07, NFR06 | NOT RUN | NOT RUN | — |
| TC_CLOUD_006 | TLS không hợp lệ | FR07, NFR06 | NOT RUN | NOT RUN | — |
| TC_SYNC_001 | Đồng bộ Pending khi mạng trở lại | FR10 | NOT RUN | NOT RUN | — |
| TC_SYNC_002 | Mất ACK sau khi Cloud đã lưu | FR10 | NOT RUN | NOT RUN | — |
| TC_SYNC_003 | Backoff khi Cloud tiếp tục lỗi | FR10 | NOT RUN | NOT RUN | — |
| TC_SYNC_004 | Khôi phục hàng đợi sau reboot | FR15 | NOT RUN | NOT RUN | — |
| TC_EVT_001 | Event ID duy nhất sau reboot | FR11 | NOT RUN | NOT RUN | — |
| TC_EVT_002 | Đồng bộ NTP và thời gian sự kiện | FR11 | NOT RUN | NOT RUN | — |
| TC_EVT_003 | Chưa đồng bộ NTP sau khởi động | FR11 | NOT RUN | NOT RUN | — |
| TC_CFG_001 | Đổi Arm/Disarm từ xa | FR06 | NOT RUN | NOT RUN | — |
| TC_CFG_002 | Cấu hình không hợp lệ hoặc phiên bản cũ | FR13 | NOT RUN | NOT RUN | — |
| TC_CFG_003 | Khôi phục cấu hình khi offline sau reboot | FR15 | NOT RUN | NOT RUN | — |
| TC_CMD_001 | Lệnh test còi và test ảnh hợp lệ | FR12 | NOT RUN | NOT RUN | — |
| TC_CMD_002 | Lệnh trùng hoặc hết hạn | FR12 | NOT RUN | NOT RUN | — |
| TC_APP_001 | Heartbeat và trạng thái thiết bị | FR14 | NOT RUN | NOT RUN | — |
| TC_APP_002 | Push cảnh báo đúng cấu hình | FR13 | NOT RUN | NOT RUN | — |
| TC_PWR_001 | Ngắt adapter, UPS duy trì thiết bị | NFR07 nguồn/UPS | NOT RUN | NOT RUN | — |
| TC_PERF_001 | Đo độ trễ phát hiện và cảnh báo | NFR01, NFR08 độ trễ | NOT RUN | NOT RUN | — |
| TC_PERF_002 | Hàng đợi đầy khi nhiều sự kiện | NFR03 tài nguyên/queue | NOT RUN | NOT RUN | — |
| TC_SEC_001 | Bảo vệ bí mật và dữ liệu ảnh | NFR06, NFR09 bảo mật | NOT RUN | NOT RUN | — |

## 3. Đối chiếu test case rút gọn trong docx 13.1 (TC01–TC20) → TC-ID Excel

| docx | TC-ID Excel |
|---|---|
| TC01 | TC_SEN_001, TC_SEN_002 |
| TC02 | TC_SEN_003 |
| TC03 | TC_SEN_004, TC_SEN_005 |
| TC04 | TC_ALM_001 |
| TC05 | TC_ALM_002 |
| TC06 | TC_ALM_004, TC_ALM_005 |
| TC07 | TC_CAM_001, TC_SD_001 |
| TC08 | TC_CLOUD_001 |
| TC09 | TC_CLOUD_002 |
| TC10 | TC_CLOUD_004 |
| TC11 | TC_NET_003 |
| TC12 | TC_SYNC_001, TC_NET_004 |
| TC13 | TC_SYNC_002 |
| TC14 | TC_SD_003 |
| TC15 | TC_CFG_003, TC_SYNC_004 |
| TC16 | TC_PWR_001 |
| TC17 | TC_CFG_001 |
| TC18 | TC_CMD_001, TC_CMD_002 |
| TC19 | TC_CAM_002 |
| TC20 | TC_SEN_006, TC_PERF_002 |

Ghi chú: TC_ENV_001 chỉ được coi là đạt phần build khi có log build thật; phần nạp/chạy board cần thiết bị (hiện chưa có cổng COM).
