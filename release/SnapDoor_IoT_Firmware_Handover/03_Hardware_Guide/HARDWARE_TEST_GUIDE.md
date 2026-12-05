# Thực hành kiểm tra phần cứng — `esp32cam_hw_test`

Chỉ nhóm phần cứng thực hiện trên board, sau khi nạp theo [HARDWARE_FLASHING_GUIDE.md](../01_Source_Code/docs/handover/HARDWARE_FLASHING_GUIDE.md). Mỗi dòng `DIAG_*` bên dưới là **mẫu định dạng theo source**, chưa phải log đã quan sát. Mở Serial Monitor 115200, gửi từng lệnh có ký tự xuống dòng (`LF`). `DIAG HELP` liệt kê lệnh. Lưu log thô, ảnh test, sơ đồ đấu nối, nguồn và thời điểm vào kết quả riêng theo `docs/testing/TEST_RESULTS_TEMPLATE.md`; không sửa Excel 49 TC. Profile không cần Cloud provisioning. Không nhập lệnh CAMERA/CAM_SD cho tới khi người vận hành cho phép chụp cảnh thử.

Mã `DIAG_CAMERA_BEGIN/CAPTURE/END`: `0=Ok`, các số khác là lỗi enum `CameraResult` trong `src/hardware/Camera.h`. Mã `DIAG_SD`/`DIAG_CAMERA_SD`: `0=Ok`, `1=Unavailable`, `2=ExistingFile`, `3=DirectoryFailed`, `4=WriteFailed`, `5=ReadFailed`, `6=ContentMismatch`, `7=RemoveFailed`. `DIAG_QUEUED accepted=1` chỉ nói worker đã nhận yêu cầu, chưa chứng minh phần cứng đạt. Nếu `accepted=0`, đợi tác vụ trước xong; cấu hình Cloud đã ready cũng khóa lệnh test.

## 1. Nguồn và boot

- **Mục tiêu:** board khởi động ổn định và biết nguyên nhân reset.
- **Điều kiện:** nguồn 5V/GND chung, camera/SD/lắp dây đã được nhóm phần cứng kiểm tra theo checklist, không kích còi.
- **Thao tác/lệnh:** cấp nguồn, reset 3 lần; gửi `DIAG STATUS` sau mỗi lần; đo điện áp 5V khi boot và khi tải thay đổi.
- **Log dự kiến:** `SnapDoor P02...`, `DIAG_PROFILE_READY`, `DIAG_STATUS ms=... reset=...`, `DIAG_MEMORY free_heap=...`; không có chu kỳ brownout/reboot.
- **Đánh giá:** reset reason giải thích được, monitor không lặp boot, nguồn nằm trong giới hạn linh kiện. Mã reset là số từ `esp_reset_reason()`; đối chiếu header ESP-IDF của toolchain đang cài.
- **Lỗi thường gặp:** cáp chỉ sạc, cấp nguồn yếu, GPIO12 strap sai, baud/COM sai.
- **Minh chứng:** log boot đầy đủ, điện áp đo, ảnh đấu dây và loại adapter. **TC:** `TC_ENV_001`, `TC_ALM_006` (phần boot; chưa chứng minh còi).

## 2. MC-38 và GPIO13

- **Mục tiêu:** thấy mức raw và chuyển trạng thái sau debounce, không tạo nhiều cạnh khi giữ cửa.
- **Điều kiện:** MC-38 nối GPIO13↔GND, `INPUT_PULLUP`; SD 1-bit như thiết kế. Cảm biến active level vẫn chưa verified.
- **Thao tác/lệnh:** `DIAG STATUS`; đóng/mở nam châm chậm nhiều lần; giữ mỗi trạng thái > thời gian `DOOR_DEBOUNCE_MS` trong `include/config.h`; thử xung ngắn hơn ngưỡng bằng thiết bị đo phù hợp; chạy lại khi SD cắm.
- **Log dự kiến:** `DIAG_STATUS ... gpio13=<0|1> door=<enum> isr=<count>` và `DIAG_DOOR transition=1` (Opened) hoặc `2` (Closed). `transition=0` không phát ra log.
- **Đánh giá:** raw level đổi hợp lý, một chuyển trạng thái mỗi cạnh hợp lệ, xung ngắn không đổi FSM; ghi lại thực tế để chốt polarity/debounce. Không tự chỉnh pinout.
- **Lỗi thường gặp:** dây/GND hở, nam châm quá xa, nhiễu, GPIO13/SD DAT3 xung đột.
- **Minh chứng:** log có timestamp và mức raw, video/ảnh vị trí nam châm, sơ đồ dây. **TC:** `TC_SEN_001`–`TC_SEN_006`, `TC_SD_001`; `TC_SEN_007` cần tích hợp đang upload nên chưa đạt chỉ bằng bài này.

## 3. Timer còi và khóa GPIO12

- **Mục tiêu:** thử timer độc lập; kiểm tra mức điều khiển còi an toàn trước khi cho phép phát thực.
- **Điều kiện:** nguồn/GND chung; driver/module nhận logic 3,3V, không cấp 5V vào GPIO12; kiểm mức GPIO12 lúc reset và strap boot, xác định active level của module bằng phép đo; `BUZZER_LEVEL_VERIFIED=false` ban đầu.
- **Thao tác/lệnh:** `DIAG BUZZER_TIMER`, đợi thời gian tối thiểu ở `include/config.h`, xem `DIAG_BUZZER_TIMER expired=1`; `DIAG BUZZER` hiện phải báo khóa. Chỉ sau khi nhóm phần cứng xác minh và người phụ trách duyệt, cập nhật level/verified trong config, build và nạp lại profile, đưa cấu hình Armed+buzzer_enabled hợp lệ rồi gửi `DIAG BUZZER` dưới giám sát.
- **Log dự kiến:** `DIAG_BUZZER_TIMER started=1 gpio12_untouched=1`, sau đó `expired=1`; `DIAG_BUZZER allowed=0 started=0` ở bản bàn giao.
- **Đánh giá:** timer hết hạn không chạm GPIO12; thử còi thật chỉ PASS khi đo đúng mức, thời lượng và không cản boot. Trong Prompt 13, thử còi thật **NOT RUN**.
- **Lỗi thường gặp:** sai active level, chân strap bị kéo khi boot, thiếu driver, timer có kết quả nhưng còi vẫn khóa.
- **Minh chứng:** log timer, sơ đồ/điện áp/reset, video và thời lượng nếu sau này thử thực. **TC:** `TC_ALM_001`, `TC_ALM_004`–`TC_ALM_006`, `TC_CMD_001` (chỉ sau tích hợp).

## 4. Camera OV2640

- **Mục tiêu:** khởi tạo camera, chụp JPEG thật và giải phóng buffer.
- **Điều kiện:** người vận hành đồng ý chụp cảnh thử, cáp OV2640 đúng chiều, nguồn ổn định, PSRAM theo board AI-Thinker.
- **Thao tác/lệnh:** gửi `DIAG CAMERA` từng lần, chờ `DIAG_CAMERA_END`; lặp nhiều lần và `DIAG STATUS` giữa các lần. Không rút camera khi có điện.
- **Log dự kiến:** `DIAG_CAMERA_BEGIN result=0 psram=1`, `DIAG_CAMERA_CAPTURE result=0 jpeg_bytes=<n>`, `DIAG_CAMERA_END result=0`.
- **Đánh giá:** ba bước thành công, JPEG có độ dài hợp lệ; theo dõi free heap không giảm liên tục. Log độ dài chưa tự chứng minh nội dung ảnh; xem bài 10 để đọc file JPEG.
- **Lỗi thường gặp:** cáp ngược/lỏng, thiếu PSRAM, nguồn tụt, `result` khác 0.
- **Minh chứng:** log từng lần, ảnh chụp cảnh test và số byte. **TC:** `TC_CAM_001`–`TC_CAM_003`.

## 5. PSRAM, heap, stack

- **Mục tiêu:** xác nhận PSRAM và sức khỏe bộ nhớ khi camera/SD hoạt động.
- **Điều kiện:** board đã boot, không có test khác đang chạy.
- **Thao tác/lệnh:** `DIAG STATUS` trước/sau 10 lần `DIAG CAMERA` hoặc `DIAG CAM_SD` được phép; ghi free_heap, psram_size, free_psram, capture_stack_hwm, queue_hwm.
- **Log dự kiến:** `DIAG_MEMORY ... psram_found=1 psram_size=<n> free_psram=<n> capture_stack_hwm=<n>`.
- **Đánh giá:** PSRAM có mặt, heap/PSRAM hồi phục sau `DIAG_CAMERA_END`, stack high water còn biên an toàn do nhóm phần cứng đo; không kết luận từ RAM tĩnh build.
- **Lỗi thường gặp:** module không có PSRAM, camera init lỗi, fragment heap; cần log reset và chuỗi đo.
- **Minh chứng:** chuỗi log trước/sau mỗi lần, loại board/PSRAM thực tế. **TC:** `TC_CAM_001`, `TC_CAM_003`, `TC_PERF_002` (phần quan sát, không phải TC nghiệm thu hoàn chỉnh).

## 6. microSD 1-bit và đọc/ghi

- **Mục tiêu:** mount SD_MMC 1-bit và so byte file thử riêng, kể cả khi MC-38 trên GPIO13.
- **Điều kiện:** thẻ FAT32 8–16 GB theo checklist, đã sao lưu dữ liệu; tắt nguồn khi lắp thẻ.
- **Thao tác/lệnh:** boot xem `SD_RECOVERY`/`SD_INIT_ERROR`; gửi `DIAG SD`; mở/đóng MC-38 trong các lần thử; kiểm thư mục `/snapdoor_test` trên máy đọc thẻ khi tắt board.
- **Log dự kiến:** `DIAG_QUEUED accepted=1`, `DIAG_SD result=0 path=/snapdoor_test/probe.bin`. Probe thành công được xóa sau khi so byte; file cũ cùng tên khiến `result=2` để tránh ghi đè.
- **Đánh giá:** `result=0`, raw GPIO13 và chuyển trạng thái cửa vẫn đúng; ghi log lỗi nếu tháo thẻ hay thẻ đầy. Không xóa Pending cũ.
- **Lỗi thường gặp:** sai FAT32/nguồn, chân SD, thẻ đầy, probe cũ, SD init lỗi.
- **Minh chứng:** log mount/đọc ghi, dung lượng và ảnh thẻ, log GPIO13 đồng thời. **TC:** `TC_SD_001`–`TC_SD_003` (phần phần cứng); `TC_SD_004` cần bài riêng về Pending.

## 7. Wi-Fi 2,4 GHz

- **Mục tiêu:** kết nối có IP và tự phục hồi khi AP mất.
- **Điều kiện:** `include/secrets.h` cục bộ theo [WIFI_CONFIGURATION_GUIDE.md](../01_Source_Code/docs/handover/WIFI_CONFIGURATION_GUIDE.md); AP thử được phép tắt/bật.
- **Thao tác/lệnh:** boot, `DIAG STATUS`; tắt/bật AP, lặp lại status và theo dõi cửa khi mất mạng.
- **Log dự kiến:** `WIFI_PHASE=... attempts=... losses=... retries=... timeouts=...`, `DIAG_NETWORK wifi_status=3 ip=<IP>` khi connected.
- **Đánh giá:** có IP hợp lệ, reconnect sau AP phục hồi, vòng giám sát cửa không ngừng. Wi-Fi không chứng minh Cloud.
- **Lỗi thường gặp:** AP 5 GHz, sai mật khẩu, DHCP, nguồn yếu.
- **Minh chứng:** log có thời điểm AP tắt/bật, địa chỉ IP và cạnh cửa. **TC:** `TC_NET_001`–`TC_NET_004`.

## 8. NTP

- **Mục tiêu:** phân biệt thời gian UTC tin cậy với thời gian chưa đồng bộ.
- **Điều kiện:** Wi-Fi có IP và NTP được mạng cho phép.
- **Thao tác/lệnh:** boot và `DIAG STATUS` trước/sau khi đồng bộ; ngắt mạng và reset nếu cần thử trạng thái chưa đồng bộ.
- **Log dự kiến:** `TIME_VALID=1`, `DIAG_NETWORK ... time_valid=1 utc=<ISO UTC>`; trước đó `time_valid=0 utc=null`.
- **Đánh giá:** UTC hợp lý theo đồng hồ tham chiếu, sau mất sync không dùng giờ giả; báo kết quả thực đo. Không dùng server_time Cloud thay NTP.
- **Lỗi thường gặp:** UDP/NTP bị chặn, DNS, AP không Internet, đồng hồ chưa ổn định.
- **Minh chứng:** log UTC và đồng hồ tham chiếu. **TC:** `TC_EVT_002`, `TC_EVT_003`.

## 9. UPS/nguồn dự phòng

- **Mục tiêu:** board tiếp tục hoạt động khi bỏ adapter theo mạch UPS đã được duyệt.
- **Điều kiện:** nhóm phần cứng kiểm tra pin, sạc, bảo vệ, cực tính và khả năng cấp tải; người giám sát có thiết bị đo. Không thử khi nguồn không an toàn.
- **Thao tác/lệnh:** `DIAG STATUS`, ngắt adapter theo thiết kế UPS, thử MC-38/`DIAG SD` và quan sát Wi-Fi, nối adapter lại. Không tháo dây pin sống.
- **Log dự kiến:** tiếp tục có `DIAG_STATUS`/`DIAG_DOOR`, không có boot banner lặp hoặc reset reason mới.
- **Đánh giá:** đo điện áp/dòng, thời gian duy trì và khả năng phục hồi; đánh giá TC theo điều kiện Excel gốc.
- **Lỗi thường gặp:** UPS không đủ dòng lúc camera/Wi-Fi, brownout, sạc/đầu nối sai.
- **Minh chứng:** điện áp/dòng/thời gian, log liên tục, ảnh mạch. **TC:** `TC_PWR_001`.

## 10. Camera + SD + cảm biến + Wi-Fi

- **Mục tiêu:** thử dùng camera và SD cùng lúc khi cửa/Wi-Fi vẫn được giám sát.
- **Điều kiện:** các bài 1, 2, 4, 6 đã an toàn; người vận hành cho phép chụp; đã sao lưu thẻ; không Cloud provisioning.
- **Thao tác/lệnh:** bảo đảm `/snapdoor_test/capture.jpg` chưa có (kiểm bằng đầu đọc thẻ khi board tắt); boot, gửi `DIAG CAM_SD`; khi worker chạy, thao tác MC-38 và quan sát Wi-Fi; sau tắt nguồn, mở JPEG bằng máy đọc thẻ. Lặp lại cần đổi/xóa **chỉ file test** theo quy trình nhóm phần cứng, không xóa Pending.
- **Log dự kiến:** `DIAG_CAMERA_BEGIN result=0`, `DIAG_CAMERA_CAPTURE result=0 jpeg_bytes=<n>`, `DIAG_CAMERA_SD result=0 path=/snapdoor_test/capture.jpg`, `DIAG_CAMERA_END result=0`, `DIAG_DOOR ...` khi cạnh hợp lệ.
- **Đánh giá:** JPEG đọc được, số byte khớp file, GPIO13/SD cùng hoạt động, cửa/Wi-Fi không bị treo. Bài này không kiểm ACK Cloud/failover.
- **Lỗi thường gặp:** trùng file test (`result=2`), nguồn sụt, PSRAM/SD lỗi, queue bận.
- **Minh chứng:** log đầy đủ, JPEG và hash, điện áp tải, ảnh đấu dây. **TC:** `TC_CAM_001`–`TC_CAM_003`, `TC_SD_001`, `TC_NET_003`, `TC_PERF_002` (mỗi TC cần điều kiện nghiệm thu đầy đủ riêng).

Sau mỗi bài, ghi **PASS/FAIL/NOT RUN** theo bằng chứng thực tế của bài kiểm tra nội bộ; 49 TC gốc vẫn NOT RUN cho đến khi chạy đúng tiền điều kiện và Expected Result của từng TC.
