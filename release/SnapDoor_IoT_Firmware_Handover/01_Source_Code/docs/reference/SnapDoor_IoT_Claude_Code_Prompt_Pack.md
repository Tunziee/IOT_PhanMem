# SNAPDOOR IoT — BỘ PROMPT TRIỂN KHAI PHẦN MỀM BẰNG CLAUDE CODE

Phiên bản 1.0 | Phạm vi: firmware ESP32-CAM và tích hợp thiết bị–Cloud | VS Code + PlatformIO + C/C++

## Cách sử dụng

1. Tạo/mở thư mục làm việc `SnapDoor_IoT` trong VS Code (ví dụ `D:\IoT\SnapDoor_IoT`). Không tạo project lồng trong project đã có.
2. Đặt bản gốc `iot.pptx`, `SnapDoor_IoT_Thiet_Ke_Phan_Mem.docx`, `TestCase_SnapDoor_IoT.xlsx`, các ảnh sơ đồ và bảng chân vào `docs/reference/`. Đặt file prompt này ở thư mục gốc. Không đưa tài liệu nội bộ lên mạng nếu chưa được phép.
3. Mở Claude Code tại thư mục gốc. Gửi Prompt 00 trước. Có thể yêu cầu thực hiện lần lượt Prompt 01–09 trong cùng phiên (ưu tiên) hoặc gửi từng prompt để review theo mốc. Prompt 10 là nghiệm thu độc lập, chạy sau các mốc trên. Prompt 11 dùng khi gặp lỗi hoặc cần kiểm tra lại. Không cần chạy Prompt 11 nếu không có lỗi.
4. Nếu chỉ muốn gửi một lần, gửi Prompt 00 và yêu cầu agent đọc file này, tự thực hiện 01–10 theo thứ tự, dừng thao tác có rủi ro/thiếu quyền nhưng tiếp tục phần độc lập. Không bật tự động cấp quyền cho thao tác nguy hiểm. Không cho phép agent nạp board, sử dụng Cloud thật hoặc phát còi/chụp ảnh khi chưa xác nhận môi trường, thiết bị và quyền.
5. Sau mỗi mốc, xem `docs/IMPLEMENTATION_STATUS.md`, build log và test log. Không xem bản build thành công hoặc mock thành công là nghiệm thu thiết bị thật.

---

## Prompt 00 — Master prompt: kiểm soát toàn bộ dự án

```text
Bạn là Senior Embedded Software Engineer, IoT Architect và QA Engineer. Hãy trực tiếp xây dựng phần mềm SnapDoor IoT trong workspace đang mở bằng VS Code + PlatformIO, C/C++, Arduino Framework cho AI-Thinker ESP32-CAM (OV2640). Không chỉ đưa hướng dẫn, mã giả hoặc đoạn code rời: hãy tạo/chỉnh sửa các file thật, chạy build và test trong phạm vi môi trường cho phép.

A. TÀI LIỆU VÀ PHẠM VI
1. Trước khi sửa code, kiểm tra thư mục hiện tại, git status, project, toolchain, file có sẵn. Đọc đầy đủ iot.pptx (đặc biệt slide 4–10, 17–22), SnapDoor_IoT_Thiet_Ke_Phan_Mem.docx (14 mục), TestCase_SnapDoor_IoT.xlsx (49 test case), các ảnh sơ đồ khối/pinout. Nếu cần, trích xuất nội dung OOXML cục bộ bằng công cụ phù hợp và đọc cả sơ đồ hình ảnh; không chỉ đọc tiêu đề. Không ghi đè tài liệu gốc. Nếu không đọc được nguồn, ghi rõ tên file/phần thiếu, không giả định đã đọc.
2. Nguồn gốc dự án và phần cứng giữ nguyên; Word chi tiết hóa thiết kế; Excel quy định kịch bản nghiệm thu. Nếu mâu thuẫn, lập bảng SOURCE_CONFLICTS.md, ghi nguồn, lựa chọn tạm và điều cần nhóm xác nhận; không tự thay đổi kiến trúc. Các đề xuất kỹ thuật trong Word không phải thông số đã kiểm chứng.
3. Phạm vi của bạn: firmware, xử lý cảm biến/camera/còi/SD, Wi-Fi, API client Firebase/Supabase, config, command, heartbeat, offline sync, kiểm thử và tài liệu bàn giao. Backend, Firebase/Supabase provisioning, FCM server và mobile app thuộc nhóm Cloud & App. Có thể tạo mock server cục bộ và đặc tả giao diện; không tự triển khai Cloud/App thật, tạo tài khoản, bật billing, sửa rules hay cấp quyền trên dịch vụ thật nếu chưa được phép. Không bổ sung AI/ML, MQTT, nhận diện khuôn mặt, stream 24/7, OTA hoặc chức năng ngoài phạm vi.
4. Giữ Firebase (Storage + Realtime DB, backend phát FCM) → Supabase (Storage + PostgreSQL) → microSD. Khi mất Wi-Fi bỏ qua Cloud; lớp thành công dừng ngay. Không thay bằng Supabase-first, không gửi cả hai mặc định. Durable outbox ghi SD trước Cloud là cải tiến tùy chọn CHƯA duyệt; không mặc định bật hoặc làm sai TC_CLOUD_001/002. Mô tả rủi ro mất event đang ở RAM nếu reset giữa chừng.

B. CHỨC NĂNG BẮT BUỘC
- FR01 đọc OPEN/CLOSED ban đầu và chuyển trạng thái; FR02 debounce và chống sự kiện trùng; FR03 JPEG hoặc lỗi rõ ràng; FR04 còi theo Armed/config và timer; FR05 Wi-Fi tự nối lại; FR06 desired/applied Arm/Disarm; FR07 Firebase; FR08 Supabase; FR09 SD Pending; FR10 đồng bộ lại; FR11 ID/thời gian/log; FR12 TEST_BUZZER/TEST_CAPTURE + ACK; FR13 cấu hình còi/thời gian/thông báo; FR14 heartbeat; FR15 khôi phục NVS/Pending sau reboot.
- Mục tiêu phát hiện ≤2 giây, đo riêng capture/upload/FCM; không tuyên bố đạt nếu chưa đo. Đảm bảo không chặn đọc cảm biến bởi HTTP, timeout hữu hạn, tài nguyên hữu hạn, chạy được khi Cloud lỗi, TLS và phân quyền tối thiểu.

C. KIẾN TRÚC VÀ QUY TẮC
- Event-driven, GPIO interrupt + software debounce, finite state machine, non-blocking timer, producer–consumer/FreeRTOS, failover, store-and-forward, exponential backoff, idempotency và persistent configuration. Không overengineering; có thể dùng loop điều phối + worker tách riêng nếu chứng minh không chặn, bảo toàn tất cả yêu cầu.
- Project gồm platformio.ini, README.md, .gitignore; include/config.h, models.h, secrets.example.h; src/main.cpp; src/hardware/DoorSensor, Camera, Buzzer; src/network/WiFiManager; src/cloud/FirebaseService, SupabaseService; src/storage/SDStorage; src/services/EventManager, SyncManager, ConfigManager (.h/.cpp); test/; docs/API_CONTRACT.md, PINOUT.md, TEST_CASES.md. Module hỗ trợ như ICloudService, TimeService, CommandManager, Logger được phép nếu cần và có lý do. Không gom toàn bộ vào main.cpp.
- Dùng đúng pin map camera AI-Thinker; MC-38 GPIO13–GND INPUT_PULLUP (LOW đóng/HIGH mở là giả định phải đo); GPIO12 điều khiển driver/module còi 5V, không cấp 5V vào GPIO. SD_MMC 1-bit (CLK14, CMD15, D0=2 theo board dự kiến); xác minh pin thực tế, GPIO12 strapping/boot, điện trở kéo và mức active, GPIO13, camera và SD hoạt động đồng thời. Không tự đổi chân, tắt brownout, nối trực tiếp còi vào GPIO hoặc hướng dẫn thao tác điện không an toàn. Không tuyên bố software phát hiện mất điện nếu không có tín hiệu UPS; nguồn dự phòng không đảm bảo router còn mạng.
- Dùng cấu hình tập trung: debounce mặc định 50ms, buzzer 30s, thời gian retry 5/10/20/40/60s là giá trị đề xuất. Chọn các giới hạn còn thiếu (queue, timeout, heartbeat, command expiry, buzzer min/max, policy boot-open, ...), ghi rõ provisional trong DECISIONS.md và API contract. Không hardcode rải rác.
- Armed + mở hợp lệ: chụp ảnh, ghi log, còi nếu enabled, push nếu notification_enabled. Disarmed: vẫn chụp/ghi log nhưng không còi/push theo đề xuất trong Word và Excel; cho phép cấu hình/chốt riêng tư, không tự thay đổi hành vi. Disarm đang hú phải dừng khi applied; giữ cửa mở không tạo lặp. Arm khi cửa đã mở không tạo cạnh mới; BOOT_OPEN là chính sách chưa chốt, không tự hú khi boot.
- Không thực hiện camera/SD/HTTP/delay/log nặng trong ISR; ISR chỉ báo task/cờ an toàn. Dùng unsigned elapsed để xử lý millis() rollover. Tách công việc chặn sang worker, không giữ mutex khi gọi mạng; bảo đảm buffer có chủ sở hữu và giải phóng đúng một lần, queue hữu hạn, đo heap/PSRAM, không mất dữ liệu âm thầm.
- event_id duy nhất qua reboot (device_id + UUID hoặc counter bền vững); dùng cùng ID và object path cho retry. Chụp lỗi vẫn ghi event image_status=ERROR, không tạo JPEG giả. NTP UTC; khi chưa đồng bộ timestamp=null/time_valid=false + boot_id/uptime_ms; received_at riêng, không bịa giờ xảy ra.
- Cloud: xác minh TLS với trust anchor phù hợp; không setInsecure, HTTP plaintext hoặc disable certificate check trong firmware triển khai. Không bỏ TLS khi NTP chưa hợp lệ; giữ event và thử lại. Token riêng từng thiết bị, không đưa service_role/service account/FCM admin vào firmware. Không commit/in token, SSID/password nhạy cảm, ảnh thật; secrets.h và dữ liệu test riêng trong .gitignore; ví dụ chỉ chứa placeholder. Bucket riêng tư, object path không phải public URL mặc định.
- 2xx chỉ là thành công nếu contract xác nhận đúng event_id và lưu bền cả ảnh (nếu có) + metadata. Không dùng stub trả true. 401/403 là lỗi auth; 408/429/5xx/timeout có retry giới hạn, tôn trọng Retry-After hợp lệ; 4xx/schema sai không lặp nóng; giữ dữ liệu/ghi lỗi và fallback phù hợp. Nếu mất ACK/ảnh upload nhưng metadata lỗi, cùng ID cho retry/fallback, Cloud upsert và App hợp nhất ID; không cam kết exactly-once toàn hệ nếu backend chưa hỗ trợ. Trạng thái FCM riêng với lưu event.
- SD dùng /pending/<id>.jpg, .json, .ready; ghi .tmp, kiểm tra byte/đóng file, rename và tạo .ready cuối. Chỉ event image_status=OK mới bắt buộc JPEG hợp lệ; event ERROR phải có metadata rõ ràng. Không xóa Pending trước ACK đầy đủ, không xóa Pending cũ âm thầm khi thẻ đầy; xử lý file ghi dở, lỗi đọc, thẻ mất/hỏng, giới hạn log. Phục hồi queue qua reboot; ưu tiên event mới nhưng không bỏ đói pending. Nếu không lưu được, log/counter minh bạch, vẫn xử lý cảm biến/còi.
- Desired config có version; validate type/range/device id, từ chối phiên bản cũ và xung đột, persist chỉ khi đổi hợp lệ, applied config phản ánh thực tế. Offline dùng last-known-good; factory default ghi rõ và không hú ngoài ý muốn. Lệnh có command_id, expires_at, ACK; chống lặp qua reboot với ledger hữu hạn/bền vững; không thực thi lệnh khi chưa xác thực hoặc thời gian không đáng tin. Lệnh test có thời hạn và an toàn; không nhầm với DOOR_OPEN; ACK thất bại không kích hoạt lại tác vụ.

D. QUY TRÌNH LÀM VIỆC
- Tạo docs/REQUIREMENTS_TRACEABILITY.md liên kết FR01–FR15 → module → 49 TC-ID nguyên gốc → bằng chứng → trạng thái. Tạo DECISIONS.md, IMPLEMENTATION_STATUS.md, RISK_REGISTER.md; ghi cấu hình/test environment và các hạn chế.
- Tạo CLAUDE.md ngắn gọn ghi các quy tắc bất biến (đọc tài liệu gốc, phạm vi, pinout, failover, bảo mật, test trung thực). Không sao chép secret vào đây. Đọc lại quy tắc trước mỗi mốc.
- Thực hiện Prompt 01–10 tuần tự trong file SnapDoor_IoT_Claude_Code_Prompt_Pack.md. Nếu file không có, lập kế hoạch tương đương: setup → sensor/alarm/config → camera/SD → event/tasks → Wi-Fi/time → Cloud → sync → commands/heartbeat → integration/test → audit. Không chỉ lập kế hoạch rồi dừng. Có thể triển khai phần độc lập dù endpoint/board chưa có; dùng mock rõ ràng, không đánh đồng với firmware production đã chạy.
- Mỗi mốc: kiểm tra diff, code thật, build/test thích hợp, sửa lỗi theo nguyên nhân, cập nhật docs và ghi chính xác lệnh/kết quả exit code/log. Không làm mất code người dùng; không git reset --hard, clean -fd, xóa thư mục hoặc force push; không tự commit/push, nạp board hoặc triển khai dịch vụ nếu chưa được cho phép. Nếu thiếu toolchain hoặc quyền, nêu lệnh cần người dùng chạy, tiếp tục phần có thể làm.
- Build thật bằng PlatformIO (pio run -e esp32cam; nếu CLI không trên PATH, dùng executable PlatformIO cục bộ sau khi xác minh). Pin phiên bản đã kiểm chứng, không bịa số version. Tách native/mocks nếu phù hợp và ghi test nào chạy. Không vô hiệu test/đổi expected result để đạt PASS. Không tuyên bố có firmware.bin nếu chưa sinh file.
- Phân biệt BUILD_VERIFIED, MOCK/NATIVE PASS, HW/SERVICE PASS, FAIL, BLOCKED, NOT RUN trong báo cáo bằng chứng; Excel gốc giữ 7 cột và 49 mã, chỉ sử dụng trạng thái đã có, Actual nêu môi trường, không đánh PASS nghiệm thu thật từ mock. Không điền Actual giả. Tạo bản kết quả riêng khi cần, không sửa file nguồn.
- Bàn giao code, cấu hình, hướng dẫn nạp/Serial, firmware.bin nếu build thật, API contract, pinout xác minh, test suite, traceability, log, danh sách lỗi/blocker và bước nghiệm thu còn thiếu. Mọi thông báo 'hoàn thành' phải phân biệt code, build, mock, phần cứng và cloud thực.

Bắt đầu ngay bằng audit tài liệu/workspace. Báo ngắn các quyết định chưa chốt, lập kế hoạch cụ thể rồi thực hiện trong file thật, tiếp tục theo các mốc; không yêu cầu tôi xác nhận từng việc coding thông thường, chỉ yêu cầu khi có thao tác thật cần quyền hoặc thay đổi thiết kế/phần cứng.
```

## Prompt 01 — Khởi tạo project và đặc tả triển khai

```text
Tiếp tục SnapDoor IoT theo Master Prompt và CLAUDE.md. Thực hiện mốc 01 trong workspace thật.
1. Kiểm tra PlatformIO, môi trường Windows/VS Code, board esp32cam, C++ Arduino, công cụ build hiện có; kiểm tra project hiện hữu trước khi tạo. Không tạo nhiều dự án trùng.
2. Khởi tạo platformio.ini [env:esp32cam], framework=arduino, monitor_speed/upload_speed=115200, ArduinoJson tương thích. huge_app.csv theo Word chỉ khi phù hợp board/flash; kiểm tra partition và giới hạn firmware; ghi rõ trade-off không OTA. Pin phiên bản thực tế sau build.
3. Tạo cấu trúc module theo Master, config.h, models.h (kiểu enum/struct có quyền sở hữu dữ liệu rõ ràng), secrets.example.h, .gitignore, README. Cho phép build không có secrets thật bằng profile cấu hình thiếu rõ ràng, network không tự kết nối bằng placeholder. Không giả vờ endpoint đã hoạt động. Tách mock/test khỏi firmware release.
4. Tạo docs/PINOUT.md, API_CONTRACT.md, DECISIONS.md, RISK_REGISTER.md, REQUIREMENTS_TRACEABILITY.md, TEST_CASES.md, IMPLEMENTATION_STATUS.md. Trích đúng FR01–FR15 và toàn bộ 49 TC-ID/expected từ Excel. Ghi nguồn tài liệu và xung đột slide MQTT/REST, policy Disarmed, GPIO, Cloud billing/API, UPS. Không thay đổi file gốc.
5. Build minimal thật, log command/exit code, hướng dẫn pio device list / upload / monitor; chỉ nạp khi người dùng xác nhận COM và board. Kiểm tra lỗi thiếu driver, USB không có data, COM bận, BOOT/reset sai. Không chỉnh driver hay flash tự động.
Gate: project mở được, build minimal thành công nếu toolchain có sẵn, cấu trúc rõ, trace đủ 49 TC và 15 FR. TC_ENV_001 chỉ PASS phần build/nạp thật khi đủ minh chứng. Cập nhật status, chuyển mốc tiếp theo nếu đủ điều kiện coding.
```

## Prompt 02 — MC-38, FSM, Buzzer và ConfigManager

```text
Thực hiện mốc 02 theo Master. Hoàn thiện DoorSensor, Buzzer, ConfigManager; tạo unit test/native test cho logic thuần khiết và test harness thiết bị có opt-in.
- Sensor: GPIO13 INPUT_PULLUP, mức open/closed cấu hình được; khởi tạo trạng thái ban đầu, ISR CHANGE chỉ báo task bằng cơ chế ISR-safe; debounce 50ms, kiểm tra ổn định cả hai cạnh, không lặp khi giữ mở, chỉ tái kích hoạt sau CLOSED ổn định. Tránh lost wakeup/race, millis rollover, ISR spam; không cam kết bắt được xung ngắn hơn debounce. Kiểm tra cạnh mới ngay cả khi mạng bận.
- Buzzer: GPIO12 strapping, mặc định OFF và thiết kế driver an toàn theo nhóm phần cứng; firmware không thể sửa mức strap trước boot. Buzzer active level phải được xác nhận, default an toàn. Timer non-blocking, configurable duration 30s mặc định, stop ngay khi Disarm áp dụng hoặc disabled, không delay(30000). Chốt hành vi retrigger khi có event mới trong lúc hú và ghi decision. Giới hạn thời lượng test còi, không nạp/chạy còi khi chưa xác nhận driver.
- ConfigManager: validate toàn bộ JSON/schema trước khi áp dụng; config_version đơn điệu, reject cũ/sai kiểu/ngoài range, idempotent khi cùng version cùng nội dung, conflict khi khác nội dung. Preferences/NVS last-known-good, phát hiện dữ liệu lỗi, ghi khi đổi, fail-safe factory default documented; không thay đổi armed khi offline; xác nhận applied version chỉ sau áp dụng thật. Bảo vệ quyền truy cập shared state.
- FSM: CLOSED→OPEN tạo một sự kiện với config snapshot nhất quán; OPEN→CLOSED chỉ cập nhật trạng thái. Arm lúc cửa mở không phát sinh event mới; boot không hú ngoài ý muốn. Disarmed vẫn ảnh/log theo đề xuất, không alarm/push. Không lẫn logic test với DOOR_OPEN.
Gate: kiểm thử TC_SEN_001–007, TC_ALM_001–006, TC_CFG_001–003 theo mức có thể; ghi test gián đoạn ISR, boundary debounce, timer rollover và config lỗi. Build lại. Không đánh PASS GPIO/boot/driver thực nếu chưa chạy board.
```

## Prompt 03 — Camera OV2640 và microSD

```text
Thực hiện mốc 03. Hoàn thiện Camera, SDStorage theo Master, không thay đổi pinout.
- Dùng đúng camera_config_t theo phiên bản esp_camera đang build (pin map AI-Thinker, PIXFORMAT_JPEG); VGA ban đầu, kiểm tra PSRAM và tài nguyên, fallback độ phân giải/buffer phù hợp khi thiếu PSRAM; kiểm tra kết quả init/capture, null/len/format, kích thước hợp lệ. Camera chỉ chụp theo event/command; không stream. Dùng RAII hoặc owner rõ ràng cho framebuffer, release đúng một lần ở mọi nhánh, không truyền con trỏ dangling. Chụp lỗi vẫn tạo metadata lỗi và không làm tắt còi.
- SD_MMC.begin ở 1-bit, xác minh xung đột GPIO12/13 và boot, kiểm tra card type/dung lượng, mount/IO thất bại; retry mount có giới hạn, không tự format, không dùng SPI thay pinout. Ghi .tmp, kiểm tra write length/close, rename, tạo .ready cuối; validate ID/path để ngăn traversal, không overwrite event khác. Quản lý /pending, /synced, /logs; log có giới hạn, không tự xóa Pending chưa ACK. Với image_status=ERROR, chỉ metadata và ready theo schema, không yêu cầu ảnh giả. Kiểm tra thiếu file/JSON sai, .tmp/.ready ghi dở, SD đầy/tháo; cách ly/ghi lỗi không làm treo. Phục hồi thứ tự, không đọc toàn bộ SD vào RAM.
- Camera và SD mutex/owner rõ ràng; không giữ mutex qua HTTP. Mọi return/error path đóng file và giải phóng buffer đúng. Tránh heap fragmentation; đo memory và queue theo điều kiện thật nếu có.
Gate: build, test TC_CAM_001–003, TC_SD_001–004; minh chứng JPEG thật chỉ khi mở được ảnh chụp trên board. Native/mock test kiểm tra commit/recovery/error; không lấy ảnh stock làm minh chứng. Ghi điều kiện phần cứng cần xác nhận.
```

## Prompt 04 — EventManager và đa nhiệm

```text
Thực hiện mốc 04. Tích hợp sensor, buzzer, config, camera, SD thành pipeline hướng sự kiện.
- Mỗi cạnh mở hợp lệ tạo event_id duy nhất sau reboot, snapshot config, boot_id/uptime, timestamp nullable, event_type, door_status, image_status, armed, buzzer, image_path, storage_provider, sync_status; thêm trường hợp lệ nếu có lý do và thống nhất API. Trạng thái event và command tách riêng. Không dùng millis() một mình làm ID; dùng UUID ngẫu nhiên đủ entropy hoặc counter bền vững có chống trùng.
- Sensor/Alarm không chờ network hay camera; dùng queue/worker FreeRTOS hoặc cách tương đương chứng minh không chặn. Alarm nhận trigger ngay, Capture nhận công việc độc lập, Network/Sync nhận dữ liệu có owner. Không sử dụng một queue cạnh tranh giữa task cần nhận cùng event; dùng thông điệp/dispatch rõ. Không chặn task nhạy thời gian khi queue đầy; ưu tiên báo động, thử chuyển việc lưu SD sang worker hữu hạn, log overflow/drop/loss thực nếu hết tài nguyên. Tránh deadlock, starvation, queue vô hạn, stack overflow, watchdog, race config. Không lưu buffer quá lâu nếu Cloud lỗi; giới hạn số ảnh in-flight và kích thước.
- Tạo abstraction cho camera, clock, cloud, storage và alarm để test fault injection; fake chỉ nằm test/mock. Log theo event_id và lỗi, không in secret/JPEG. Đo t0 sensor edge quan sát được, t1 xác nhận, t2 ảnh sẵn sàng; không coi timestamp ISR là thời điểm vật lý nếu chưa đo. Ghi heap/PSRAM/queue high-water và reset reason nếu phù hợp.
Gate: TC_SEN_006/007, TC_EVT_001, TC_PERF_002 và regression các mốc trước. Test mất camera, queue đầy, HTTP chậm giả lập, cấu hình đổi giữa event. Build thật; cập nhật sơ đồ luồng và ownership trong docs.
```

## Prompt 05 — Wi-Fi, NTP và nền tảng HTTP an toàn

```text
Thực hiện mốc 05 theo Master. Hoàn thiện WiFiManager, TimeService (nếu cần), transport HTTPS dùng chung.
- Wi-Fi 2.4GHz, kết nối/reconnect không chặn khởi động giám sát. State machine mạng, backoff có giới hạn/jitter, timeout; phân biệt Wi-Fi có IP với Cloud thực sự truy cập được. Xử lý sai password, AP mất, DHCP/DNS lỗi, captive portal/Internet mất, mất kết nối khi upload, DHCP đổi IP. Không WiFi.begin liên tục, không while chờ vô hạn, không reboot vì một request lỗi. Đảm bảo mạng không làm cảm biến/còi ngừng.
- NTP UTC và kiểm tra thời gian hợp lệ; chưa đồng bộ thì timestamp=null/time_valid=false, boot_id/uptime_ms; khi online giữ received_at riêng, không tự viết lại thời điểm xảy ra. TLS cần đồng hồ phù hợp và CA hợp lệ; nếu không thiết lập được TLS, báo lỗi và lưu dự phòng, tuyệt đối không bypass. Không dùng millis như Unix timestamp.
- HTTPS transport cấu hình endpoint/trust anchor/token riêng, connection/read timeout và tổng budget có giới hạn trong khả năng thư viện, response size giới hạn, validate JSON và mã lỗi; không đọc body vô hạn, retry có kiểm soát, luôn đóng connection/giải phóng tài nguyên. Không gửi token qua host redirect không tin cậy. Log loại lỗi nhưng che token. Với endpoint local mock chỉ dùng profile test tách biệt; release không được silently fallback plaintext.
Gate: TC_NET_001–004, TC_EVT_002/003, TC_CLOUD_006, TC_SEC_001. Kiểm thử fake time, NTP mất, DNS/TLS lỗi, mạng chập chờn; ghi rõ môi trường. Build và regression.
```

## Prompt 06 — Firebase và Supabase adapter + hợp đồng API

```text
Thực hiện mốc 06. Hoàn thiện FirebaseService/SupabaseService và hợp đồng chung với Cloud & App. Không giả định endpoint đề xuất là API Firebase/Supabase có sẵn; không hardcode URL/key giả rồi báo đã tích hợp.
1. Cùng contract đề xuất cho hai ingress độc lập: GET /api/devices/{id}/config, POST /api/devices/{id}/heartbeat, PUT /api/events/{event_id}/image (image/jpeg), PUT /api/events/{event_id} (JSON upsert), GET /api/devices/{id}/commands, POST /api/commands/{id}/ack. Làm rõ auth, schema, size, timestamp, timeout, response và ACK có đúng event_id, object_path, commit status; 2xx mà sai schema hoặc ACK không đủ là lỗi. Nếu nhóm cung cấp API thật khác, viết adapter tương thích, ghi diff, không phá contract nội bộ. Không tạo backend production/App thay nhóm khác.
2. Firebase primary upload ảnh vào Storage + metadata RTDB (thông qua ingress đã xác thực); Supabase secondary Storage + PostgreSQL (ingress riêng không phụ thuộc Firebase). Dùng object key cố định theo event_id, upsert idempotent; ảnh lỗi chỉ metadata image_status=ERROR. Upload OK nhưng metadata fail không phải SYNCED. Không lưu public URL mặc định, không service_role/service account. FCM backend gửi theo armed/notification config snapshot, không coi push thất bại là mất event; yêu cầu nhóm Cloud chống duplicate, App đọc hợp nhất hai nguồn theo ID. Không cam kết FCM tức thời khi Google lỗi.
3. Phân loại lỗi: 401/403 auth; 408/429/5xx/network timeout transient; TLS reject; 4xx schema/permanent; 2xx sai ACK; parse invalid/oversize. Xử lý retry budget hữu hạn, không hot loop; ghi diagnostic, không lộ token. Dùng cùng event_id khi retry/fallback; nếu cả hai Cloud có thể đã lưu do lost ACK, ghi giới hạn cross-provider và yêu cầu dedup.
4. Tạo mock server/test doubles cục bộ tái hiện từng tình huống: thành công, 503, timeout, upload OK–metadata lỗi, 401/403, TLS không tin cậy, 429, ACK mất/sai, JSON hỏng. Tách test config và production; mock phải trả response kiểm chứng được, không hàm luôn true. Ghi thông tin còn thiếu để nhóm Cloud cung cấp URL/token/trust anchor/schema và cơ chế FCM. Không truy cập thật khi chưa được cấp quyền và staging.
Gate: TC_CLOUD_001–006, TC_SYNC_002, TC_SEC_001 (logic/mock trước; test Cloud thật BLOCKED nếu chưa có credentials/backend). Chạy build/test, lưu curl/mock sample không secret, cập nhật API_CONTRACT.md.
```

## Prompt 07 — Failover, Pending và phục hồi sau reboot

```text
Thực hiện mốc 07. Hoàn thiện SyncManager và điều phối end-to-end: Firebase → Supabase → microSD.
- New event: Wi-Fi offline bỏ qua Cloud; online thử Firebase trong budget, chỉ nếu fail mới thử Supabase; nếu cả hai fail thì ghi SD Pending đầy đủ; lớp thành công dừng, không ghi Pending thành công cloud-first. Nếu SD fail ghi FAILED/error/counter, vẫn giám sát. Không sửa thuật toán bằng durable outbox mặc định. Nêu rõ rủi ro power cut khi event chưa lưu bền.
- Pending: tìm .ready hợp lệ, xử lý đúng thứ tự/giới hạn, cùng ID, retry 5/10/20/40/60s max + jitter theo config; tránh retry bận, giới hạn batch, cân bằng event mới và backlog. Chỉ markSynced/xóa/move sau ACK bền hợp lệ, xử lý mất ACK, reboot giữa commit và cleanup, rename/xóa lỗi, file ghi dở, mất thẻ, SD đầy, malformed JSON, camera lỗi (metadata-only). Không xóa cũ âm thầm, không nhân đôi sự kiện mới với bản pending. Không cần giữ ảnh trong RAM suốt nhiều chu kỳ retry; giải phóng đúng quyền sở hữu.
- Không chặn Sensor/Alarm/Capture bởi retry; khóa SD ngắn, không HTTP dưới lock. Trạng thái provider/sync phản ánh xác nhận thật, không báo SYNCED khi chưa đủ. Kiểm tra cả Firebase timeout trước khi fallback để đảm bảo latency hợp lý; không hứa tốc độ Cloud cố định. Lưu counter/diagnostic hữu hạn và báo pending_count đáng tin cậy hoặc unknown nếu SD lỗi.
Gate: TC_CLOUD_001–006, TC_SYNC_001–004, TC_SD_001–004, TC_NET_003/004, TC_PERF_002. Fault injection theo từng bước (ảnh, metadata, ACK, SD write, ready, reboot, retry); kiểm tra không xóa Pending trước ACK và không gọi lớp sau khi lớp trước thành công. Build, test và ghi minh chứng.
```

## Prompt 08 — Arm/Disarm từ xa, lệnh test và heartbeat

```text
Thực hiện mốc 08. Hoàn thiện control plane giữa firmware và Cloud/App theo API_CONTRACT.md.
- Lấy desired config qua kênh chính theo version, xác thực device_id/schema/range; áp dụng atomically theo ConfigManager, persist NVS; trả applied config/version/door_status thực qua heartbeat. Nếu hai nguồn cùng có config, không tự đồng bộ hai chiều hoặc áp dụng version xung đột; yêu cầu nhóm Cloud chọn authority và chính sách fallback, mặc định giữ last-known-good khi nguồn không tin cậy. Khi offline, App không được hiểu desired là applied. Không dùng FCM để thay xác nhận thiết bị.
- Heartbeat có last_seen tại backend, applied version/armed, door status, health camera/SD/network, pending_count và lỗi; gửi định kỳ cấu hình được, không block; App tính offline theo ngưỡng đã chốt. Không suy đoán UPS/mains từ mất mạng. Mô tả cách cập nhật đóng/mở và đồng bộ sau reconnect; heartbeat bị lỗi không cản event.
- TEST_BUZZER và TEST_CAPTURE có command_id/device_id/type/expires_at, auth và quyền phù hợp, validate giới hạn; từ chối lệnh không hợp lệ, cũ, trùng, chưa có đồng hồ đáng tin. Chống replay qua reboot bằng ledger hữu hạn/bền vững; ghi IN_PROGRESS trước side effect, hoàn tất status, xử lý reboot khi IN_PROGRESS bằng trạng thái không chắc chắn/FAILED rõ ràng thay vì tự chạy lại; retry ACK không chạy lại lệnh. Test còi giới hạn thời gian và không giả làm cảnh báo mở cửa; test ảnh có event_type riêng, không push như intrusion. Khi Disarm đang hú thì tắt theo policy ngay khi firmware áp dụng.
- Push: firmware ghi event và notification intent; backend tin cậy chịu trách nhiệm FCM, không chứa admin key. App hiển thị ảnh bằng quyền hợp lệ, hợp nhất hai Cloud. Ghi rõ phụ thuộc chưa có, không tự tạo App thật.
Gate: TC_CFG_001–003, TC_CMD_001–002, TC_APP_001–002, TC_ALM_005; thêm malformed command, reboot giữa thực thi/ACK, version race, mất mạng. Build/test, cập nhật contract, trạng thái và hướng dẫn tích hợp cho nhóm Cloud & App.
```

## Prompt 09 — Kiểm thử toàn hệ thống, hiệu năng, xử lý lỗi

```text
Thực hiện mốc 09. Đọc lại TestCase_SnapDoor_IoT.xlsx và Word; không đổi TC-ID, expected result hoặc 7 cột. Tạo test suite thực thi được, mapping 49 case theo từng môi trường. Chạy build và unit/native/integration mock có thật; ghi lệnh, exit code, số test thật, bằng chứng. Không ghi PASS nếu không chạy hoặc chỉ kiểm tra code bằng mắt.
- Bao phủ đủ: TC_ENV_001; TC_SEN_001–007; TC_ALM_001–006; TC_CAM_001–003; TC_SD_001–004; TC_NET_001–004; TC_CLOUD_001–006; TC_SYNC_001–004; TC_EVT_001–003; TC_CFG_001–003; TC_CMD_001–002; TC_APP_001–002; TC_PWR_001; TC_PERF_001–002; TC_SEC_001. Đọc Steps/Expected cụ thể từ Excel để tạo test đúng. Giữ nguồn nguyên vẹn; tạo bản kết quả riêng nếu có đủ dữ liệu; mock/native PASS ghi riêng, không đánh PASS nghiệm thu hardware/cloud thật. Actual để trống hoặc ghi rõ bằng chứng thực nếu đã chạy; chưa chạy là NOT RUN, thiếu board/Cloud là BLOCKED.
- Thêm regression/fault injection ngoài 49 case nếu cần: boot GPIO12, SD 4-bit xung đột, thiếu PSRAM/camera null, memory leak, invalid JPEG, lỗi SD full/write/rename/ready, crash sau upload/mất ACK, queue đầy, watchdog, timer wrap, DNS/TLS/NTP lỗi, HTTP 4xx/429/5xx/invalid body, config version/command replay, stale heartbeat, mất nguồn/mất mạng, log lộ secret. Không ép hardware test nếu chưa an toàn/được phép.
- Tạo hướng dẫn test thực tế theo thứ tự: build/upload/Serial → MC-38 → còi → camera → SD 1-bit đồng thời GPIO → Wi-Fi → Cloud chính → dự phòng → offline/reconnect → App → UPS. Nêu cách thu ảnh JPEG thật, log và event_id trên từng lớp; tháo/lắp card/camera khi tắt nguồn, thử ngắt adapter chỉ khi nhóm phần cứng đã xác nhận UPS/pin an toàn. Không dùng mạng/ảnh người thật ngoài phạm vi cho phép.
- TC_PERF_001: 20 lần mở cửa hợp lệ theo Excel; t0 tín hiệu/cạnh, t1 xác nhận, t2 JPEG, t3 ACK Cloud, t4 App nhận; đo trung vị và max theo từng giai đoạn, ghi điều kiện mạng, độ phân giải, đồng hồ đồng bộ; mục tiêu phát hiện ≤2s, không bịa latency hoặc kết quả. TC_CAM_003 chụp 50 lần theo Excel, kiểm tra bộ nhớ/ảnh. TC_PWR_001 đo nếu UPS thật và an toàn, không tự điền 4–7 giờ. Đo độ trễ và tỷ lệ thành công riêng; nêu hạn chế.
Gate: traceability đủ 49 case và 15 FR, kết quả phân loại rõ môi trường và blocker. Sửa lỗi nguyên nhân gốc, rerun regression liên quan. Không disable test, timeout hay security để qua build.
```

## Prompt 10 — Audit độc lập và bàn giao

```text
Đóng vai QA Lead và Embedded Code Reviewer độc lập. Audit toàn bộ workspace SnapDoor IoT sau mốc 01–09, đọc lại nguồn gốc và 49 test case, không tin các tuyên bố hoàn thành trước đó nếu chưa có bằng chứng. Thực hiện kiểm tra, sửa trong phạm vi và chạy lại build/test.
1. Kiểm tra FR01–FR15 từng dòng: code path thật, module, test case, log/bằng chứng, mức hoàn thiện và blocker. Kiểm tra không còn TODO/stub trả success, placeholder endpoint/secret ở production, dead code, compile guard làm mất chức năng. Placeholder cấu hình bắt buộc phải ghi rõ, không giả hoạt động Cloud. Phân biệt mock vs thật.
2. Audit pinout và an toàn: GPIO12 strap/driver/active-level, GPIO13/SD 1-bit, camera pin, nguồn 5V và common GND; không disable brownout, không cấp 5V GPIO, không coi firmware sửa được hardware. Ghi các điều kiện xác minh chưa làm. Kiểm tra ISR, debounce, FSM, non-blocking, mutex/queue/ownership, millis rollover, NVS, memory, watchdog, SD commit/recovery, retry/backoff, timestamp, auth/TLS, privacy, secrets.
3. Audit failover đúng thứ tự, dừng sau commit đủ, xử lý ảnh thành công/metadata lỗi và mất ACK, không xóa pending trước ACK, không ghi Pending thành công cloud-first, camera error metadata-only. Đảm bảo backend/app contract hỗ trợ idempotency/dedup hoặc ghi giới hạn thật; không báo FCM đã gửi từ firmware. Kiểm tra lệnh trùng/expiry/reboot/ACK, config version và status thực, heartbeat offline.
4. Build từ môi trường sạch trong phạm vi an toàn (không xóa file nguồn). Lưu log pio run -e esp32cam, size Flash/RAM, phiên bản package; chạy test native/embedded/mock thích hợp và giữ output. Nếu build không chạy được, ghi BLOCKED, log/lý do và lệnh khắc phục; không tạo firmware giả. Xác minh đường dẫn firmware.bin nếu tồn tại, không tự nạp board.
5. Hoàn thiện README tiếng Việt: cài PlatformIO, secrets.example→secrets cục bộ, chọn COM/nạp/monitor, wiring và điều kiện an toàn, staging contract, thao tác kiểm thử, xem log, lỗi thường gặp, giới hạn. Bàn giao .h/.cpp, platformio.ini, docs/API_CONTRACT.md, PINOUT.md, DECISIONS.md, SOURCE_CONFLICTS.md nếu có, RISK_REGISTER.md, REQUIREMENTS_TRACEABILITY.md, TEST_CASES.md, IMPLEMENTATION_STATUS.md, kết quả build/test và firmware.bin thật nếu có. Không đóng gói secrets/ảnh riêng tư.
6. Báo cáo cuối trong docs/FINAL_AUDIT.md: tổng quan, bảng 15 FR, tổng hợp đủ 49 test case theo PASS/FAIL/BLOCKED/NOT RUN và môi trường, lỗi nghiêm trọng còn lại, quyết định chưa duyệt, build/test commands thực, danh sách file thay đổi, hướng dẫn kiểm thử tiếp. Chỉ ghi 'hoàn tất code' nếu code đầy đủ; 'build thành công' nếu build thành công; 'đã nghiệm thu' chỉ khi có bằng chứng hardware/Cloud/App tương ứng. Không tự tạo số liệu, log, ảnh, trạng thái PASS. Nếu chưa có thiết bị hoặc API thật, ghi rõ điều kiện bàn giao là chưa nghiệm thu tích hợp thật.

Kết thúc bằng danh sách bước tôi cần làm trên VS Code/ESP32-CAM và những thông tin cần nhóm Cloud & App cung cấp. Không tự push hoặc deploy.
```

## Prompt 11 — Khắc phục lỗi đúng nguyên nhân (dùng lặp lại khi cần)

```text
Hãy xử lý lỗi hiện tại của SnapDoor IoT theo phương pháp root-cause analysis, không sửa mò, không mở rộng phạm vi. Đọc CLAUDE.md, tài liệu thiết kế, test case liên quan, git diff và log lỗi thật. Tái hiện lỗi bằng lệnh/test tối thiểu, xác định module và điều kiện gây lỗi, phân loại hardware/toolchain/firmware/API/config. Nếu thiếu log hoặc thiết bị, nêu chính xác thứ cần đo, không khẳng định nguyên nhân chưa xác minh.
Ưu tiên sửa nguyên nhân gốc nhỏ nhất; giữ nguyên Firebase→Supabase→microSD, pinout và 15 FR, không đổi expected để PASS. Không dùng setInsecure, disable brownout/watchdog, retry vô hạn, delay dài, trả true giả, bỏ lỗi, xóa pending, reset toàn bộ repo, đưa khóa quản trị vào code. Không tự nạp board hoặc thay mạch nếu chưa được phép.
Sau sửa: chạy lại test tái hiện, các regression liên quan, pio run -e esp32cam; ghi kết quả thật, thay đổi file, lý do, rủi ro và TC-ID liên quan trong IMPLEMENTATION_STATUS.md. Nếu build hoặc hardware/cloud chưa kiểm tra được, ghi rõ BLOCKED/NOT RUN; không cam kết đã sửa triệt để nếu chưa xác minh. Tiếp tục phần có thể thực hiện độc lập.
```

---

## Ma trận kiểm soát lỗi nhanh (cho người dùng review agent)

| Rủi ro | Hành vi phải có | Test gốc liên quan |
|---|---|---|
| COM/driver/boot/upload lỗi | Kiểm tra toolchain, cổng, dây data, boot/reset; không xóa repo | TC_ENV_001 |
| Cửa rung, giữ mở, mở lúc upload | Debounce, FSM, worker độc lập, không tạo lặp | TC_SEN_001–007 |
| Còi hú lúc reset, GPIO12 strap | Driver/mức active được xác nhận, boot an toàn, timer | TC_ALM_001–006 |
| Camera fail/PSRAM thiếu/buffer leak | Metadata lỗi, giải phóng buffer, không ảnh giả | TC_CAM_001–003 |
| SD thiếu/đầy/ghi dở/xung đột pin | SD 1-bit, .ready cuối, không xóa Pending chưa ACK | TC_SD_001–004 |
| Wi-Fi/DNS/NTP gián đoạn | Reconnect, backoff, timestamp nullable | TC_NET_001–004, TC_EVT_002–003 |
| Cloud 401/403/429/5xx/TLS/timeout | Phân loại lỗi, fallback, không bypass TLS | TC_CLOUD_001–006 |
| Ảnh OK nhưng log/ACK lỗi, event trùng | Cùng ID, upsert, ACK bền, cross-cloud dedup | TC_CLOUD_003, TC_SYNC_001–004 |
| Reboot, config cũ hoặc lệnh trùng | ID duy nhất, NVS, version, ledger, expiry | TC_EVT_001, TC_CFG_001–003, TC_CMD_001–002 |
| FCM/App chưa tích hợp | Backend/App riêng, heartbeat và ACK thật | TC_APP_001–002 |
| UPS không đủ tải/router mất điện | Không cam kết sai, test an toàn, lưu ngoại tuyến | TC_PWR_001 |
| Tải cao, queue đầy, latency | Queue hữu hạn, ưu tiên local alarm, đo thực tế | TC_PERF_001–002 |
| Secret/ảnh bị lộ | TLS, token thiết bị, bucket private, redaction | TC_SEC_001 |

## Tiêu chí kiểm soát nghiệm thu

- 15/15 yêu cầu có traceability (không có nghĩa 15/15 đã PASS); 49/49 TC-ID có mapping, không tự tạo kết quả.
- Build thật và kiểm tra log; source hoàn chỉnh theo module; không stub success hoặc workaround phá bảo mật.
- Chỉ dùng bản mock để xác minh logic trước tích hợp; kiểm thử phần cứng, Firebase/Supabase, FCM/App, UPS, hiệu năng thực phải có môi trường và bằng chứng riêng.
- Các quyết định chưa chốt: chính sách chụp khi Disarmed/boot-open, giới hạn thông số, driver/GPIO thật, Cloud auth/URL/contract/billing, authority config hai Cloud, chính sách lưu/xóa, heartbeat, command expiry, UPS telemetry. Những lựa chọn trong prompt là đề xuất triển khai, cần nhóm xác nhận; không phải kết quả thực nghiệm.
