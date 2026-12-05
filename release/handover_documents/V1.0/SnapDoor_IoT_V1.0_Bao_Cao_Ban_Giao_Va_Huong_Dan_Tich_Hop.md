# BÁO CÁO BÀN GIAO PHẦN MỀM VÀ HƯỚNG DẪN TÍCH HỢP SNAPDOOR IoT V1.0

**Phiên bản tài liệu:** 05/12/2026. **Phạm vi:** đúng snapshot Prompt 14 tại `release/SnapDoor_IoT_Firmware_Handover/`. **Kết luận:** SOFTWARE HANDOVER READY cho tích hợp; Production Release NOT READY. Các lệnh và log mẫu trong tài liệu này là hướng dẫn để người tiếp nhận chạy, không phải chứng cứ đã chạy trên board. Không có Live Camera trong firmware V1.0.

**Đọc trước:** giải nén ZIP, kiểm hash, đọc `START_HERE.md`, rồi chọn chương phần cứng, Cloud hoặc App theo trách nhiệm. Mọi kết quả thử trên board, Cloud staging và DoorGuard cần ghi vào hồ sơ riêng; Excel 49 TC gốc giữ nguyên.

# CHƯƠNG 1. TỔNG QUAN VÀ PHẠM VI BÀN GIAO

## 1.1. Hệ thống và mục tiêu

SnapDoor IoT giám sát cửa bằng MC-38 trên GPIO13 của ESP32-CAM AI-Thinker. Firmware nhận cạnh cửa, chống nhiễu và áp dụng Arm/Disarm; khi đủ điều kiện, còi trên GPIO12 cảnh báo, OV2640 chụp JPEG, sự kiện được gửi qua Wi-Fi tới Firebase, dự phòng Supabase rồi microSD. DoorGuard là ứng dụng của nhóm Mobile App để xem trạng thái, lịch sử/ảnh và gửi yêu cầu cấu hình hoặc lệnh test thông qua Cloud Backend. Firmware không làm backend FCM hoặc giao diện App. Sơ đồ ở mục 2.1 phân biệt rõ phần đã có mã và phần chưa tích hợp thật. Nguồn: snapshot `01_Source_Code/docs/requirements/REQUIREMENTS.md`, `src/main.cpp`, `07_Technical_Documents/ARCHITECTURE.md`.

## 1.2. Chức năng đã có mã và điều kiện sử dụng

| Chức năng | Mã V1.0 và mức bằng chứng | Điều kiện thực tế, giới hạn |
|---|---|---|
| Cửa, chống nhiễu, FSM | `DoorSensor`, `DoorSensorCore`, `EventPipeline`; Native và build | GPIO13/MC-38, active level và SD 1-bit đồng thời chưa đo; BOOT_OPEN không tạo event. |
| Arm/Disarm, cấu hình | `AlarmPolicy`, `ConfigManager`, `NvsConfigStore`; Native/Mock | Applied config cần đúng `device_id` và NVS thật; P-004 ảnh khi Disarmed chưa duyệt. |
| Còi | `Buzzer`, `BuzzerTimer`; Native/build | GPIO12 **khóa** bởi `BUZZER_LEVEL_VERIFIED=false`; chỉ đo/duyệt driver, strap, active level mới xét mở. |
| Camera JPEG | `Camera`, `CameraFrame`, `CaptureWorker`; Native ownership/build | OV2640/PSRAM/nguồn, ảnh và buffer thật chưa kiểm trên board; không chụp khi boot. |
| Wi-Fi, NTP, HTTPS | `WiFiManager`, `TimeService`, `HttpsTransport`; Native/Mock/build | Wi-Fi 2,4 GHz, trusted UTC, CA/host/token thật chưa thử; không dùng `setInsecure()`. |
| Firebase và Supabase | Hai Cloud adapter qua HTTPS ingress; Native/localhost Mock | Endpoint là **DRAFT**, không phải Firebase/Supabase API trực tiếp; thiếu production provisioning/caller. |
| microSD và replay | `SDStorage`, `PendingStore`, `SyncManager`; Native/Mock | Cloud identity/provisioning hợp lệ là tiền điều kiện nhận event vào consumer; FAT/power loss/SD thật chưa kiểm. |
| Remote command | `RemoteControl`, command ledger, queues; Native/Mock | Trusted NTP, device ID/quyền, Cloud contract; `TEST_BUZZER` vẫn khóa, O-007 còn OPEN. |
| Heartbeat | `NetworkRuntime`; Mock | Backend phải xác nhận `received_at`, App áp ngưỡng Offline; chưa có Cloud thật. |
| Khôi phục reboot | NVS config/ledger, Pending scan và ACK marker; Native/Mock | NVS/SD thật và mất điện ở từng cutpoint chưa kiểm. |

Các mô-đun đã được kiểm ở mức host trong bộ 195 bài; bảng không có nghĩa toàn bộ luồng đã chạy trên ESP32-CAM. 49 TC nghiệm thu vẫn NOT RUN. Nguồn chi tiết: `09_Handover/SOFTWARE_HANDOVER_RECORD.md`, `06_QC_Bug_Report/QC_DEFECT_SUMMARY.md`.

## 1.3. Việc chưa hoàn tất

Chưa nạp firmware hoặc chạy DIAG trên board; chưa xác minh nguồn/UPS, GPIO12 strap và còi, GPIO13/SD_MMC 1-bit, camera/PSRAM/NVS. `NetworkRuntime::configureCloud()` **không có caller production**; thêm `secrets.h` không tự bật Cloud. Chưa có ingress Firebase/Supabase, CA/token/device ID chính thức, FCM backend hay DoorGuard E2E. Không có Live Camera V1.0. 49 TC gốc chưa nghiệm thu. Durable Outbox chưa bật; API và nhiều tham số vẫn DRAFT/PROVISIONAL/OPEN.

## 1.4. Trách nhiệm sau bàn giao

| Nhóm | Đã nhận được | Việc tiếp theo và điểm phối hợp |
|---|---|---|
| Phần mềm | Source, hai profile, 195 bài host và hồ sơ lỗi | Duy trì source; cùng Cloud chốt contract/identity, thêm provisioning/caller được duyệt, sửa lỗi theo bằng chứng và hồi quy. |
| Phần cứng | Binary test, hướng dẫn nạp, 10 bài thực hành, checklist | Kiểm nguồn/pin/driver, nạp HW profile khi an toàn, đo và lưu log/ảnh; trả kết quả GPIO12/13/SD cho SW. |
| Cloud Backend | API DRAFT, 28 mục yêu cầu | Tạo staging, ingress độc lập, auth/CA, ACK/upsert, config/command/heartbeat, FCM và quyền ảnh; thống nhất schema với SW/App. |
| Mobile App | Contract và quy trình tích hợp | Xây DoorGuard, phân biệt desired/applied và Online thực, hợp nhất lịch sử hai Cloud, thử UI/FCM/quyền ảnh cùng Backend. |
| QC | Excel 49 TC, workbook 195, Bug Report | Lập lịch HW/CLOUD/APP E2E, điền Actual với chứng cứ riêng, retest ba defect; không đóng defect chỉ từ Mock. |

# CHƯƠNG 2. KIẾN TRÚC VÀ NGUYÊN LÝ HOẠT ĐỘNG

## 2.1. Kiến trúc tổng thể V1.0

**Sơ đồ 1 — luồng logic, không phải sơ đồ đấu dây/nguồn.** `→` là dữ liệu/điều khiển; nguồn 5V/UPS và GND chung đi riêng theo tài liệu phần cứng, không đi qua Cloud.

```text
       [MC-38, GPIO13]
               ↓
 [ESP32-CAM control loop] ─→ [Buzzer GPIO12: khóa]
               ↓ event queue
 [Capture worker] ←─ [OV2640]
               ↓ JPEG + metadata
 [Network task / SyncManager]
         ↓       ↓       ↓
     Firebase  Supabase  microSD /pending

 [DoorGuard] ⇄ [Cloud Backend] ⇄ [Network task]
 Nguồn 5V/UPS → board và còi; GND chung.
```

Hai ingress là API **đề xuất** do Cloud Backend triển khai, không phải endpoint mặc định của Firebase/Supabase. Firebase ưu tiên; lớp lưu thành công thì dừng. Không gửi ảnh Live. Nguồn pinout: `03_Hardware_Guide/HARDWARE_VERIFICATION_CHECKLIST.md` và `07_Technical_Documents/ARCHITECTURE.md`.

## 2.2. Firmware, task và ownership

`main.cpp` khởi tạo NVS/config, sensor, buzzer, `EventRuntime` và `NetworkRuntime`; Arduino `loop()` poll debounce/FSM, xử lý buzzer timer, control request và snapshot không chờ camera/SD/HTTPS. ISR GPIO13 chỉ cập nhật tín hiệu/counter ISR-safe. `EventRuntime` tạo **một capture task** sở hữu `Camera`; queue event 8, remote capture 1. `CaptureWorker` giữ `CameraFrame` move-only; frame trả driver đúng một lần sau handoff. `NetworkRuntime` tạo **một network task** cho Wi-Fi/NTP/outbound HTTPS, `SyncManager`, Pending replay, polling config/command, ACK và heartbeat; **không có task Sync riêng**. Handoff queue 1 và semaphore giới hạn frame. Network handoff đồng bộ giữ lifetime frame; `submit()` chờ completion nên độ trễ cần đo trên board. Không gọi đây là kiến trúc nhiều task Sensor/Alarm/Sync theo đề xuất tài liệu gốc; source thực chỉ có control loop, capture task, network task.

## 2.3. Sự kiện mở cửa

1. GPIO13 interrupt báo thay đổi; control loop đọc raw và `DoorSensorCore` xác nhận ổn định theo `DOOR_DEBOUNCE_MS=50` ms PROVISIONAL. Chỉ cạnh CLOSED→OPEN hợp lệ tạo sự kiện, giữ mở không tạo lặp; boot khi cửa đã mở chỉ đọc trạng thái (O-001).
2. `AlarmPolicy` đọc snapshot Armed/Disarmed, `buzzer_enabled`, `notification_enabled`; Armed có thể yêu cầu còi/ảnh, nhưng GPIO12 vẫn khóa. Disarmed không còi/FCM; P-004 chụp khi Disarmed chưa duyệt nên không nối camera thật.
3. `EventIdGenerator` dùng local MAC-derived ID và boot ID/counter; event/time snapshot được tạo. NTP chưa tin cậy thì `time_valid=false`, `timestamp=null`, giữ uptime/boot ID; không dùng giờ Cloud thay thời điểm cửa mở.
4. Event queue gửi zero-wait. Nếu đầy/ID không hợp lệ/consumer chưa ready thì ghi từ chối, không báo SYNCED giả. Cloud provisioning/ID hợp lệ mới cho capture path; alarm cục bộ vẫn hoạt động dù Cloud thiếu.
5. Capture worker chụp JPEG hoặc ghi `image_status=ERROR` nếu camera lỗi, tạo metadata, chuyển NetworkRuntime. `SyncManager` thử Firebase: image ACK rồi metadata ACK; chỉ khi cần mới thử Supabase cùng ID; khi Wi-Fi/Cloud không commit, ghi `/pending` trên SD. Không mặc định gửi cả hai Cloud. Cloud ACK phải khớp ID/provider/commit cả ảnh và metadata, không chỉ HTTP 2xx.

## 2.4. Mất mạng, Pending và replay

Khi Wi-Fi mất, bỏ Cloud và thử microSD **chỉ với event đã đi vào consumer hợp lệ**. `PendingStore` ghi JPEG/JSON qua file `.tmp`, rename final, rồi `.ready` cuối cùng; chỉ `.ready` hợp lệ là bản ghi replay. Sau mạng hồi phục, worker network quét hữu hạn, retry/backoff 5/10/20/40/60 giây (PROVISIONAL), cùng `event_id` và timestamp. ACK Cloud đủ mới ghi `.ack.tmp`, readback, rename `.ack`, readback; marker hỏng được quarantine tối đa 16 slot theo P-030. `.ready`/JPEG/JSON vẫn giữ, không xóa âm thầm; `.blocked` giữ lỗi schema/payload xác định. Cloud-first có cửa sổ mất điện trước khi ghi SD; Durable Outbox O-003 chưa bật. Thẻ đầy/lỗi ghi không được báo PENDING giả. FAT rename, retention và khôi phục mất điện cần thử thật.

## 2.5. Điều khiển từ DoorGuard

DoorGuard gửi ý định tới Cloud Backend; network task chỉ poll desired config và command ở Firebase ingress DRAFT. Control loop kiểm `device_id`, kiểu/trường, version rồi `ConfigManager` ghi NVS trước khi công bố applied. App hiển thị **đã yêu cầu** khác **đã áp dụng**; chỉ nhận thành công từ applied snapshot/heartbeat được Backend xác nhận. Command cần `command_id`, UTC tin cậy, expiry, quyền; ledger 16 slot ghi IN_PROGRESS trước side effect và kết quả trước ACK. `TEST_BUZZER` bị chặn khi GPIO12 chưa verified; `TEST_CAPTURE` chỉ Armed và ID Cloud đúng. Hết hạn/clock invalid/policy sai bị REJECTED; mất ACK chỉ retry ACK, không thực thi lại. Heartbeat đề xuất 30 giây, Offline 90 giây (PROVISIONAL); Backend/App cần chốt và tránh hiển thị Online khi `last_seen` cũ.

# CHƯƠNG 3. DANH MỤC SẢN PHẨM PHẦN MỀM BÀN GIAO

## 3.1. Định danh bản bàn giao

Gói đóng 05/12/2026 12:47:29 +07; Git HEAD `c2e9b35300b376ad5626a937629b3b3bab9bc353` **cộng working tree chưa commit**. Snapshot 372 file được định danh bằng `09_Handover/SOURCE_SNAPSHOT_MANIFEST.csv` (SHA-256 `4EFE5ADA26301EF260845BB9AADAB2CC88FFAC3341B4EF9FDBBC3C54D4F52A69`); HEAD riêng không đủ để tái tạo bản bàn giao. ZIP 13.130.039 byte, SHA-256 `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`; 578 file gồm 576 data và hai manifest tự tham chiếu ngoài danh sách hash. Trạng thái **Software Handover Ready**, **Production Release Not Ready**.

```powershell
Get-FileHash .\release\SnapDoor_IoT_Firmware_Handover.zip -Algorithm SHA256
python -I .\release\SnapDoor_IoT_Firmware_Handover\09_Handover\verify_release.py
```

Chạy từ workspace chứa `release/`; kết quả mong đợi hash trên, verifier exit 0 và các dòng MANIFEST/SOURCE/SECRET SCAN/WORKBOOK/EVIDENCE PASS. Khi nhận ZIP trên máy khác, giải nén trước rồi chạy verifier theo hướng dẫn `09_Handover`; không ghi vào ZIP gốc.

## 3.2. Cấu trúc gói

| Thư mục | Nội dung đã kiểm trong gói | Nhóm dùng |
|---|---|---|
| `01_Source_Code` | Project PlatformIO: `platformio.ini`, `src/include/test/tools/scripts/qc/docs`, README | SW/HW |
| `02_Firmware` | Production và HW test application binary, bootloader/partition, `FIRMWARE_INFO.md` | HW/SW |
| `03_Hardware_Guide` | Pinout, checklist, flashing, Wi-Fi, mười bài chẩn đoán | HW |
| `04_Cloud_App_Guide` | API DRAFT, 28 Cloud request, integration guide | Cloud/App/SW |
| `05_Test_Cases` | Excel 49 TC gốc, workbook 195 bài host, hồ sơ QC | QC |
| `06_QC_Bug_Report` | Bug Report Excel, ba defect và retest/risk | QC/SW |
| `07_Technical_Documents` | Requirements, Architecture, Decisions, Risk, traceability, docx thiết kế và slide | Toàn nhóm |
| `08_Test_Evidence` | Log build, Native/Mock/QC Prompt 14 | SW/QC |
| `09_Handover` | Manifest/hash, verifier, hướng dẫn build, giới hạn và biên bản | Toàn nhóm |

## 3.3. Hai profile firmware

`esp32cam` là production profile: không có lệnh DIAG Serial; binary chưa provision Cloud và chưa nghiệm thu. `esp32cam_hw_test` kế thừa board/framework nhưng thêm `SNAPDOOR_HW_TEST_PROFILE`, có DIAG và cấu hình test qua Serial; camera/SD chỉ chạy khi nhập lệnh. Cả hai vẫn khóa GPIO12. `02_Firmware/*.bin` là **application image**, không phải toàn bộ flash image. Ưu tiên mở `01_Source_Code` và nạp bằng PlatformIO sau kiểm tra phần cứng; không tự đoán địa chỉ flash hoặc nạp binary rời vào offset suy luận. `FIRMWARE_INFO.md` có hash/size binary.

# CHƯƠNG 4. HƯỚNG DẪN NHÓM PHẦN CỨNG

## 4.1. Linh kiện và công cụ

Đối chiếu bill of materials/sơ đồ nhóm HW: ESP32-CAM AI-Thinker, OV2640 và cáp, MC-38, module còi qua driver mức 3,3V, microSD FAT32 8–16 GB theo checklist, nguồn 5V, UPS/pin bảo vệ theo thiết kế, ESP32-CAM-MB hoặc USB-UART 3,3V logic, dây, máy Windows, đồng hồ đo điện và đầu đọc SD. Model còi/UPS, dung lượng PSRAM và thông số nguồn thực tế **chưa được cung cấp**; nhóm HW phải ghi model và đo, không thay linh kiện theo suy đoán.

## 4.2. Kiểm tra đấu nối trước khi cấp nguồn

| Linh kiện | Chân/điện áp theo thiết kế | Chức năng và điều kiện xác minh |
|---|---|---|
| MC-38 | GPIO13 ↔ GND; `INPUT_PULLUP`, logic 3,3V | Đo mức khi mở/đóng; kiểm GPIO13 cùng khe SD DAT3 trên board thật; chưa chốt polarity. |
| Buzzer/module driver | GPIO12 điều khiển, còi dùng nguồn theo sơ đồ HW; GND chung | GPIO12 là strap boot; đo lúc reset và chân input module trước khi nối. Không đưa 5V vào GPIO; `BUZZER_LEVEL_VERIFIED=false`. |
| microSD | SD_MMC 1-bit: CLK14, CMD15, D0=2 | Không chuyển 4-bit; thử mount/ghi khi GPIO13 ở cả hai trạng thái, thẻ lắp/rút lúc tắt nguồn. |
| OV2640 | Camera pin map AI-Thinker trong `include/config.h` | Kiểm chiều cáp, đầu nối và PSRAM; không tháo lúc có điện. |
| Nguồn/UPS | 5V board theo mạch đã duyệt, GND chung | Đo điện áp khi boot/Wi-Fi/camera/SD; không cấp hai nguồn đồng thời khi chưa xác minh mạch OR/UPS. |
| Đế nạp/UART | UART logic 3,3V, nguồn board theo đế được xác minh | Xác nhận TX/RX/GND, COM, bootloader/reset theo loại đế; không ghi eFuse. |

## 4.3. Cài môi trường và kiểm phiên bản

Giải nén toàn bộ ZIP, mở đúng thư mục `01_Source_Code` chứa `platformio.ini` trong VS Code, cài PlatformIO IDE, chờ tải `platformio/espressif32 @ 7.1.3`, Arduino ESP32, ArduinoJson 7.4.3. Mở Terminal trong thư mục này; dùng `pio --version`, `python --version`, `pio device list`. Nếu `pio` chưa có PATH, dùng `& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" --version` trong phiên Terminal. Native test cần WinLibs GCC host, không phải toolchain Xtensa; `gcc --version` phải trả về đúng bộ host. Ghi phiên bản thật vào biên bản. Không cần `secrets.h` cho bài DIAG local; có Wi-Fi thì dùng mục 4.9.

## 4.4. Build Hardware Test Profile

```powershell
pio run -e esp32cam_hw_test
```

Chạy trong `01_Source_Code`. `SUCCESS` và `.pio/build/esp32cam_hw_test/firmware.bin` là kết quả biên dịch, chưa chứng minh board chạy. Nếu thiếu package, kiểm mạng/PlatformIO registry; nếu thiếu quyền cache, dùng môi trường Terminal có quyền phù hợp, giữ log lỗi; không xóa source/cache để ép PASS. Nếu thiếu `platformio.ini`, đang mở sai thư mục. `platformio.ini` cố định board `esp32cam`, Arduino, monitor/upload 115200.

## 4.5. Nạp board — chỉ nhóm HW sau khi kiểm an toàn

Với ESP32-CAM-MB, xác nhận đế có mạch bootloader tự động và dùng cáp data; với USB-UART thủ công, theo sơ đồ đế để đưa GPIO0 vào bootloader và reset, rồi trả về chế độ chạy sau nạp. Cả hai cách phải có GND chung, UART logic 3,3V và nguồn 5V board đủ tải. Xác định COM thực bằng Device Manager và lệnh sau; đóng monitor trước upload. Không đoán COM hoặc flash offset.

```powershell
pio device list
pio run -e esp32cam_hw_test -t upload
pio device monitor -b 115200
```

Sau reset, chuỗi **dự kiến theo source**: `SnapDoor P02: ...`, `DIAG_PROFILE_READY`, `DIAG_STATUS`. Nếu upload lỗi, kiểm COM, cáp, GPIO0/BOOT/reset và nguồn; nếu boot loop, dừng test và đo 5V/GPIO12 strap/reset reason. Không tắt Brownout/Watchdog. Ghi log thô, không gán PASS trước khi thấy board thật.

## 4.6. Mười bài thực hành trên board

Các bài sau lấy từ `03_Hardware_Guide/HARDWARE_TEST_GUIDE.md`, đối chiếu log với `src/main.cpp`/`EventRuntime.cpp`. Mỗi log ghi là **mẫu dự kiến**, Actual/Status phải do nhóm HW điền sau khi làm. DIAG CAMERA/CAM_SD chỉ gửi khi người vận hành đồng ý chụp cảnh thử. Còi vẫn khóa.

### 4.6.1. Nguồn và boot

- **Mục tiêu:** board khởi động ổn định và biết nguyên nhân reset.
- **Điều kiện:** nguồn 5V/GND chung, camera/SD/lắp dây đã được nhóm phần cứng kiểm tra theo checklist, không kích còi.
- **Thao tác/lệnh:** cấp nguồn, reset 3 lần; gửi `DIAG STATUS` sau mỗi lần; đo điện áp 5V khi boot và khi tải thay đổi.
- **Log dự kiến:** `SnapDoor P02...`, `DIAG_PROFILE_READY`, `DIAG_STATUS ms=... reset=...`, `DIAG_MEMORY free_heap=...`; không có chu kỳ brownout/reboot.
- **Đánh giá:** reset reason giải thích được, monitor không lặp boot, nguồn nằm trong giới hạn linh kiện. Mã reset là số từ `esp_reset_reason()`; đối chiếu header ESP-IDF của toolchain đang cài.
- **Lỗi thường gặp:** cáp chỉ sạc, cấp nguồn yếu, GPIO12 strap sai, baud/COM sai.
- **Minh chứng:** log boot đầy đủ, điện áp đo, ảnh đấu dây và loại adapter. **TC:** `TC_ENV_001`, `TC_ALM_006` (phần boot; chưa chứng minh còi).
- **Xử lý an toàn:** Dừng tải thử, kiểm cáp data/COM/nguồn và GPIO12 strap; lưu reset reason rồi chuyển HW/SW nếu lặp.
- **Actual:** ____________________  **Status:** NOT RUN.


### 4.6.2. MC-38 và GPIO13

- **Mục tiêu:** thấy mức raw và chuyển trạng thái sau debounce, không tạo nhiều cạnh khi giữ cửa.
- **Điều kiện:** MC-38 nối GPIO13↔GND, `INPUT_PULLUP`; SD 1-bit như thiết kế. Cảm biến active level vẫn chưa verified.
- **Thao tác/lệnh:** `DIAG STATUS`; đóng/mở nam châm chậm nhiều lần; giữ mỗi trạng thái > thời gian `DOOR_DEBOUNCE_MS` trong `include/config.h`; thử xung ngắn hơn ngưỡng bằng thiết bị đo phù hợp; chạy lại khi SD cắm.
- **Log dự kiến:** `DIAG_STATUS ... gpio13=<0|1> door=<enum> isr=<count>` và `DIAG_DOOR transition=1` (Opened) hoặc `2` (Closed). `transition=0` không phát ra log.
- **Đánh giá:** raw level đổi hợp lý, một chuyển trạng thái mỗi cạnh hợp lệ, xung ngắn không đổi FSM; ghi lại thực tế để chốt polarity/debounce. Không tự chỉnh pinout.
- **Lỗi thường gặp:** dây/GND hở, nam châm quá xa, nhiễu, GPIO13/SD DAT3 xung đột.
- **Minh chứng:** log có timestamp và mức raw, video/ảnh vị trí nam châm, sơ đồ dây. **TC:** `TC_SEN_001`–`TC_SEN_006`, `TC_SD_001`; `TC_SEN_007` cần tích hợp đang upload nên chưa đạt chỉ bằng bài này.
- **Xử lý an toàn:** Đo lại mức GPIO13/GND và thử SD ở cả hai trạng thái; không tự đổi pin.
- **Actual:** ____________________  **Status:** NOT RUN.


### 4.6.3. Timer còi và khóa GPIO12

- **Mục tiêu:** thử timer độc lập; kiểm tra mức điều khiển còi an toàn trước khi cho phép phát thực.
- **Điều kiện:** nguồn/GND chung; driver/module nhận logic 3,3V, không cấp 5V vào GPIO12; kiểm mức GPIO12 lúc reset và strap boot, xác định active level của module bằng phép đo; `BUZZER_LEVEL_VERIFIED=false` ban đầu.
- **Thao tác/lệnh:** `DIAG BUZZER_TIMER`, đợi thời gian tối thiểu ở `include/config.h`, xem `DIAG_BUZZER_TIMER expired=1`; `DIAG BUZZER` hiện phải báo khóa. Chỉ sau khi nhóm phần cứng xác minh và người phụ trách duyệt, cập nhật level/verified trong config, build và nạp lại profile, đưa cấu hình Armed+buzzer_enabled hợp lệ rồi gửi `DIAG BUZZER` dưới giám sát.
- **Log dự kiến:** `DIAG_BUZZER_TIMER started=1 gpio12_untouched=1`, sau đó `expired=1`; `DIAG_BUZZER allowed=0 started=0` ở bản bàn giao.
- **Đánh giá:** timer hết hạn không chạm GPIO12; thử còi thật chỉ PASS khi đo đúng mức, thời lượng và không cản boot. Trong Prompt 13, thử còi thật **NOT RUN**.
- **Lỗi thường gặp:** sai active level, chân strap bị kéo khi boot, thiếu driver, timer có kết quả nhưng còi vẫn khóa.
- **Minh chứng:** log timer, sơ đồ/điện áp/reset, video và thời lượng nếu sau này thử thực. **TC:** `TC_ALM_001`, `TC_ALM_004`–`TC_ALM_006`, `TC_CMD_001` (chỉ sau tích hợp).
- **Xử lý an toàn:** Giữ GPIO12 khóa; đo module và boot strap, gửi kết quả cho HW/SW để duyệt riêng.
- **Actual:** ____________________  **Status:** NOT RUN.


### 4.6.4. Camera OV2640

- **Mục tiêu:** khởi tạo camera, chụp JPEG thật và giải phóng buffer.
- **Điều kiện:** người vận hành đồng ý chụp cảnh thử, cáp OV2640 đúng chiều, nguồn ổn định, PSRAM theo board AI-Thinker.
- **Thao tác/lệnh:** gửi `DIAG CAMERA` từng lần, chờ `DIAG_CAMERA_END`; lặp nhiều lần và `DIAG STATUS` giữa các lần. Không rút camera khi có điện.
- **Log dự kiến:** `DIAG_CAMERA_BEGIN result=0 psram=1`, `DIAG_CAMERA_CAPTURE result=0 jpeg_bytes=<n>`, `DIAG_CAMERA_END result=0`.
- **Đánh giá:** ba bước thành công, JPEG có độ dài hợp lệ; theo dõi free heap không giảm liên tục. Log độ dài chưa tự chứng minh nội dung ảnh; xem bài 10 để đọc file JPEG.
- **Lỗi thường gặp:** cáp ngược/lỏng, thiếu PSRAM, nguồn tụt, `result` khác 0.
- **Minh chứng:** log từng lần, ảnh chụp cảnh test và số byte. **TC:** `TC_CAM_001`–`TC_CAM_003`.
- **Xử lý an toàn:** Tắt nguồn trước khi kiểm cáp OV2640; ghi mã lỗi, điện áp và trạng thái PSRAM.
- **Actual:** ____________________  **Status:** NOT RUN.


### 4.6.5. PSRAM, heap, stack

- **Mục tiêu:** xác nhận PSRAM và sức khỏe bộ nhớ khi camera/SD hoạt động.
- **Điều kiện:** board đã boot, không có test khác đang chạy.
- **Thao tác/lệnh:** `DIAG STATUS` trước/sau 10 lần `DIAG CAMERA` hoặc `DIAG CAM_SD` được phép; ghi free_heap, psram_size, free_psram, capture_stack_hwm, queue_hwm.
- **Log dự kiến:** `DIAG_MEMORY ... psram_found=1 psram_size=<n> free_psram=<n> capture_stack_hwm=<n>`.
- **Đánh giá:** PSRAM có mặt, heap/PSRAM hồi phục sau `DIAG_CAMERA_END`, stack high water còn biên an toàn do nhóm phần cứng đo; không kết luận từ RAM tĩnh build.
- **Lỗi thường gặp:** module không có PSRAM, camera init lỗi, fragment heap; cần log reset và chuỗi đo.
- **Minh chứng:** chuỗi log trước/sau mỗi lần, loại board/PSRAM thực tế. **TC:** `TC_CAM_001`, `TC_CAM_003`, `TC_PERF_002` (phần quan sát, không phải TC nghiệm thu hoàn chỉnh).
- **Xử lý an toàn:** Ghi chuỗi min-free/high-water và reset reason; không giảm stack theo suy đoán.
- **Actual:** ____________________  **Status:** NOT RUN.


### 4.6.6. microSD 1-bit và đọc/ghi

- **Mục tiêu:** mount SD_MMC 1-bit và so byte file thử riêng, kể cả khi MC-38 trên GPIO13.
- **Điều kiện:** thẻ FAT32 8–16 GB theo checklist, đã sao lưu dữ liệu; tắt nguồn khi lắp thẻ.
- **Thao tác/lệnh:** boot xem `SD_RECOVERY`/`SD_INIT_ERROR`; gửi `DIAG SD`; mở/đóng MC-38 trong các lần thử; kiểm thư mục `/snapdoor_test` trên máy đọc thẻ khi tắt board.
- **Log dự kiến:** `DIAG_QUEUED accepted=1`, `DIAG_SD result=0 path=/snapdoor_test/probe.bin`. Probe thành công được xóa sau khi so byte; file cũ cùng tên khiến `result=2` để tránh ghi đè.
- **Đánh giá:** `result=0`, raw GPIO13 và chuyển trạng thái cửa vẫn đúng; ghi log lỗi nếu tháo thẻ hay thẻ đầy. Không xóa Pending cũ.
- **Lỗi thường gặp:** sai FAT32/nguồn, chân SD, thẻ đầy, probe cũ, SD init lỗi.
- **Minh chứng:** log mount/đọc ghi, dung lượng và ảnh thẻ, log GPIO13 đồng thời. **TC:** `TC_SD_001`–`TC_SD_003` (phần phần cứng); `TC_SD_004` cần bài riêng về Pending.
- **Xử lý an toàn:** Tắt nguồn trước khi kiểm FAT32/thẻ/dây; giữ Pending và file test cũ, không xóa dữ liệu sự kiện.
- **Actual:** ____________________  **Status:** NOT RUN.


### 4.6.7. Wi-Fi 2,4 GHz

- **Mục tiêu:** kết nối có IP và tự phục hồi khi AP mất.
- **Điều kiện:** `include/secrets.h` cục bộ theo WIFI_CONFIGURATION_GUIDE.md; AP thử được phép tắt/bật.
- **Thao tác/lệnh:** boot, `DIAG STATUS`; tắt/bật AP, lặp lại status và theo dõi cửa khi mất mạng.
- **Log dự kiến:** `WIFI_PHASE=... attempts=... losses=... retries=... timeouts=...`, `DIAG_NETWORK wifi_status=3 ip=<IP>` khi connected.
- **Đánh giá:** có IP hợp lệ, reconnect sau AP phục hồi, vòng giám sát cửa không ngừng. Wi-Fi không chứng minh Cloud.
- **Lỗi thường gặp:** AP 5 GHz, sai mật khẩu, DHCP, nguồn yếu.
- **Minh chứng:** log có thời điểm AP tắt/bật, địa chỉ IP và cạnh cửa. **TC:** `TC_NET_001`–`TC_NET_004`.
- **Xử lý an toàn:** Kiểm AP 2,4 GHz, DHCP và nguồn; không in mật khẩu ra log.
- **Actual:** ____________________  **Status:** NOT RUN.


### 4.6.8. NTP

- **Mục tiêu:** phân biệt thời gian UTC tin cậy với thời gian chưa đồng bộ.
- **Điều kiện:** Wi-Fi có IP và NTP được mạng cho phép.
- **Thao tác/lệnh:** boot và `DIAG STATUS` trước/sau khi đồng bộ; ngắt mạng và reset nếu cần thử trạng thái chưa đồng bộ.
- **Log dự kiến:** `TIME_VALID=1`, `DIAG_NETWORK ... time_valid=1 utc=<ISO UTC>`; trước đó `time_valid=0 utc=null`.
- **Đánh giá:** UTC hợp lý theo đồng hồ tham chiếu, sau mất sync không dùng giờ giả; báo kết quả thực đo. Không dùng server_time Cloud thay NTP.
- **Lỗi thường gặp:** UDP/NTP bị chặn, DNS, AP không Internet, đồng hồ chưa ổn định.
- **Minh chứng:** log UTC và đồng hồ tham chiếu. **TC:** `TC_EVT_002`, `TC_EVT_003`.
- **Xử lý an toàn:** Kiểm DNS/NTP/UDP và đồng hồ tham chiếu; không dùng giờ server chưa xác thực.
- **Actual:** ____________________  **Status:** NOT RUN.


### 4.6.9. UPS/nguồn dự phòng

- **Mục tiêu:** board tiếp tục hoạt động khi bỏ adapter theo mạch UPS đã được duyệt.
- **Điều kiện:** nhóm phần cứng kiểm tra pin, sạc, bảo vệ, cực tính và khả năng cấp tải; người giám sát có thiết bị đo. Không thử khi nguồn không an toàn.
- **Thao tác/lệnh:** `DIAG STATUS`, ngắt adapter theo thiết kế UPS, thử MC-38/`DIAG SD` và quan sát Wi-Fi, nối adapter lại. Không tháo dây pin sống.
- **Log dự kiến:** tiếp tục có `DIAG_STATUS`/`DIAG_DOOR`, không có boot banner lặp hoặc reset reason mới.
- **Đánh giá:** đo điện áp/dòng, thời gian duy trì và khả năng phục hồi; đánh giá TC theo điều kiện Excel gốc.
- **Lỗi thường gặp:** UPS không đủ dòng lúc camera/Wi-Fi, brownout, sạc/đầu nối sai.
- **Minh chứng:** điện áp/dòng/thời gian, log liên tục, ảnh mạch. **TC:** `TC_PWR_001`.
- **Xử lý an toàn:** Dừng khi nguồn/pin nóng hoặc sụt áp; kiểm mạch UPS được duyệt, không tháo pin sống.
- **Actual:** ____________________  **Status:** NOT RUN.


### 4.6.10. Camera + SD + cảm biến + Wi-Fi

- **Mục tiêu:** thử dùng camera và SD cùng lúc khi cửa/Wi-Fi vẫn được giám sát.
- **Điều kiện:** các bài 1, 2, 4, 6 đã an toàn; người vận hành cho phép chụp; đã sao lưu thẻ; không Cloud provisioning.
- **Thao tác/lệnh:** bảo đảm `/snapdoor_test/capture.jpg` chưa có (kiểm bằng đầu đọc thẻ khi board tắt); boot, gửi `DIAG CAM_SD`; khi worker chạy, thao tác MC-38 và quan sát Wi-Fi; sau tắt nguồn, mở JPEG bằng máy đọc thẻ. Lặp lại cần đổi/xóa **chỉ file test** theo quy trình nhóm phần cứng, không xóa Pending.
- **Log dự kiến:** `DIAG_CAMERA_BEGIN result=0`, `DIAG_CAMERA_CAPTURE result=0 jpeg_bytes=<n>`, `DIAG_CAMERA_SD result=0 path=/snapdoor_test/capture.jpg`, `DIAG_CAMERA_END result=0`, `DIAG_DOOR ...` khi cạnh hợp lệ.
- **Đánh giá:** JPEG đọc được, số byte khớp file, GPIO13/SD cùng hoạt động, cửa/Wi-Fi không bị treo. Bài này không kiểm ACK Cloud/failover.
- **Lỗi thường gặp:** trùng file test (`result=2`), nguồn sụt, PSRAM/SD lỗi, queue bận.
- **Minh chứng:** log đầy đủ, JPEG và hash, điện áp tải, ảnh đấu dây. **TC:** `TC_CAM_001`–`TC_CAM_003`, `TC_SD_001`, `TC_NET_003`, `TC_PERF_002` (mỗi TC cần điều kiện nghiệm thu đầy đủ riêng).

Sau mỗi bài, ghi **PASS/FAIL/NOT RUN** theo bằng chứng thực tế của bài kiểm tra nội bộ; 49 TC gốc vẫn NOT RUN cho đến khi chạy đúng tiền điều kiện và Expected Result của từng TC.
- **Xử lý an toàn:** Đối chiếu log từng subsystem, điện áp khi tải và file JPEG; không coi queue accepted là thành công.
- **Actual:** ____________________  **Status:** NOT RUN.


## 4.7. Bảng lệnh DIAG và mã kết quả

| Lệnh | Source thực hiện | Dòng dự kiến và cách đọc |
|---|---|---|
| `DIAG HELP` | `main.cpp::diagnosticCommand` | `DIAG_COMMANDS STATUS SD CAMERA CAM_SD BUZZER_TIMER BUZZER`; chỉ liệt kê lệnh. |
| `DIAG STATUS` | `diagnosticStatus` | `DIAG_STATUS` (ms/reset/gpio13/door/isr), `DIAG_MEMORY` (heap/PSRAM/stack), `DIAG_NETWORK` (Wi-Fi/IP/UTC/queue), `DIAG_GATES`; snapshot, không chứng minh mọi linh kiện PASS. |
| `DIAG SD` | queue tới capture worker | `DIAG_QUEUED accepted=1` rồi `DIAG_SD result=<n> path=/snapdoor_test/probe.bin`; accepted chỉ nghĩa đã nhận queue. |
| `DIAG CAMERA` | queue tới capture worker | `DIAG_CAMERA_BEGIN/CAPTURE/END result=<n>`; bytes JPEG cần kiểm ảnh thực. |
| `DIAG CAM_SD` | queue tới capture worker | Camera begin/capture, `DIAG_CAMERA_SD result=<n> path=/snapdoor_test/capture.jpg`, end; file cũ không bị overwrite. |
| `DIAG BUZZER_TIMER` | timer trong control loop | `started=1 gpio12_untouched=1`, sau đó `expired=1`; không thử âm thanh. |
| `DIAG BUZZER` | kiểm Buzzer hardwareEnabled + Armed + enabled | Bản bàn giao: `allowed=0 started=0`; không bypass khóa GPIO12. |

`CameraResult` trong `Camera.h`: 0 Ok, 1 NotInitialized, 2 InitFailed, 3 CaptureFailed, 4 InvalidJpeg, 5 TooLarge, 6 Busy, 7 NoMemory. SD test result trong guide: 0 Ok, 1 Unavailable, 2 ExistingFile, 3 DirectoryFailed, 4 WriteFailed, 5 ReadFailed, 6 ContentMismatch, 7 RemoveFailed. `DIAG_QUEUED accepted=0` thường là worker đang bận hoặc Cloud ready khóa test; ghi tình huống rồi thử lại an toàn, không sửa kết quả.

## 4.8. Gate xác minh còi

Trước khi nhóm SW xem xét đổi `BUZZER_LEVEL_VERIFIED=false`, nhóm HW đo input driver không đưa điện áp >3,3V vào GPIO12, active level thực, mức chân khi boot/reset, nguồn còi/UPS và GND chung; ghi 10 lần boot cùng module. Sau đó nhóm Product/HW/SW chốt policy, nhóm SW sửa cấu hình có review/build/test, áp dụng Armed+buzzer_enabled hợp lệ rồi nhóm HW mới thử còi thật theo checklist. Firmware hiện không có đường Armed cục bộ production độc lập Cloud provisioning; profile test cho phép JSON config qua Serial nhưng phải đúng local device ID/version và chỉ dùng sau gate an toàn. `DIAG BUZZER_TIMER` là lựa chọn hiện có để kiểm timer mà không kích GPIO12.

## 4.9. Wi-Fi cục bộ

Trong source đã giải nén, chạy `Copy-Item .\include\secrets.example.h .\include\secrets.h`; chỉ điền `SECRET_WIFI_SSID`/`SECRET_WIFI_PASSWORD` của AP 2,4 GHz trên máy được ủy quyền. Mẫu còn `SECRET_DEVICE_ID`, `SECRET_DEVICE_TOKEN`, `SECRET_PRIMARY_BASE_URL`, `SECRET_SECONDARY_BASE_URL`, `SECRET_PRIMARY_ROOT_CA`, `SECRET_SECONDARY_ROOT_CA` là placeholder Cloud; điền các trường đó **không** gọi `configureCloud()`. `secrets.h` không có trong release/Git; kiểm `git check-ignore include/secrets.h` nếu có Git, không in credential. Build/nạp lại HW test sau khi cấu hình, xem `DIAG_NETWORK wifi_status=3 ip=<IP>` và `time_valid`. Không có Wi-Fi/Cloud không được hiểu là đã lưu Pending khi consumer chưa provisioned.

## 4.10. Phiếu ghi kết quả phần cứng

| ID | Hạng mục | Điều kiện | Expected Result | Actual Result | Status | Minh chứng | Ghi chú |
|---|---|---|---|---|---|---|---|
| HW-01 | Nguồn/boot | Theo bài 4.6.1 | Theo bài 4.6.1 |  | NOT RUN |  |  |
| HW-02 | MC-38/GPIO13 | Theo bài 4.6.2 | Theo bài 4.6.2 |  | NOT RUN |  |  |
| HW-03 | Timer còi/GPIO12 | Theo bài 4.6.3 | Theo bài 4.6.3 |  | NOT RUN |  |  |
| HW-04 | Camera OV2640 | Theo bài 4.6.4 | Theo bài 4.6.4 |  | NOT RUN |  |  |
| HW-05 | PSRAM/heap/stack | Theo bài 4.6.5 | Theo bài 4.6.5 |  | NOT RUN |  |  |
| HW-06 | microSD 1-bit | Theo bài 4.6.6 | Theo bài 4.6.6 |  | NOT RUN |  |  |
| HW-07 | Wi-Fi | Theo bài 4.6.7 | Theo bài 4.6.7 |  | NOT RUN |  |  |
| HW-08 | NTP | Theo bài 4.6.8 | Theo bài 4.6.8 |  | NOT RUN |  |  |
| HW-09 | UPS | Theo bài 4.6.9 | Theo bài 4.6.9 |  | NOT RUN |  |  |
| HW-10 | Camera+SD+cửa+Wi-Fi | Theo bài 4.6.10 | Theo bài 4.6.10 |  | NOT RUN |  |  |

# CHƯƠNG 5. HƯỚNG DẪN NHÓM CLOUD BACKEND

## 5.1. Vai trò dịch vụ và ingress

Firebase Storage giữ JPEG, Realtime Database giữ event/config/command/heartbeat; Backend tin cậy gửi FCM. Supabase Storage và PostgreSQL là kênh dự phòng độc lập. Firmware V1.0 dùng `FirebaseService` và `SupabaseService` gọi **HTTPS ingress REST do nhóm Cloud xây**, không gọi Firebase/Supabase SDK trực tiếp. Backend phải bảo vệ credential quản trị, xác thực token thiết bị quyền tối thiểu, kiểm TLS/ID và lưu bền trước ACK. Không đưa service account, FCM admin key, Supabase service_role vào firmware hoặc App.

## 5.2. Firebase staging — việc cần làm

Tạo project staging tách production, private Storage và RTDB rules, registry thiết bị/token, ingress có CA/host chính thức. Implement image PUT rồi event metadata PUT theo mục 5.4, upsert idempotent cùng `event_id`, reject cùng ID/khác ảnh. Cấu hình desired có `config_version` tăng, không coi request của App là applied; lưu applied từ device/heartbeat. Poll command có expiry/trusted NTP phía firmware, ACK idempotent. Heartbeat lưu `last_seen`; Backend dùng event snapshot Armed/notification_enabled để gửi FCM tối đa một lần theo `event_id`. Thử 401/403, 408/429/5xx, mất ACK và ảnh đã lưu nhưng metadata lỗi; chứng cứ là request/response đã khử token, record DB/Storage và thời điểm commit.

## 5.3. Supabase staging — việc cần làm

Tạo project/ingress **độc lập Firebase**, private bucket và bảng event có unique `event_id`, `device_id`, `image_path`, timestamp/received_at riêng; bảo vệ RLS/ACL. Implement cùng hai PUT image/metadata và ACK gồm provider `supabase`, bảo đảm upsert cùng nội dung, 409 khi ID va chạm khác nội dung. App/Backend hợp nhất lịch sử hai kho theo `event_id` vì mất ACK có thể tạo bản sao cross-cloud. Thiết bị không giữ service_role, không tự gửi đồng thời hai nơi. Test Firebase down mà Supabase còn hoạt động, Supabase down và SD Pending.

## 5.4. Sáu endpoint firmware đang dùng — **DRAFT**

Tất cả dùng HTTPS, CA xác minh, `Authorization: Bearer <device_token>` đề xuất; không có endpoint production được nhóm Cloud duyệt. Ví dụ chỉ là schema DRAFT từ `04_Cloud_App_Guide/API_CONTRACT.md`, không phải log Cloud thật. Các module firmware liên quan: `NetworkRuntime` poll/heartbeat/ACK, `FirebaseService`/`SupabaseService` upload, `HttpsTransport` kết nối, `RemoteControl` xác minh lệnh.

| Method/đường dẫn DRAFT | Request, header/body | Response/ACK và hành vi firmware |
|---|---|---|
| `GET /api/devices/{id}/config` | Bearer; device ID trong path; không body | JSON đúng 6 trường `device_id, armed, buzzer_enabled, buzzer_duration, notification_enabled, config_version`; `ConfigManager` kiểm ID/version/range, lưu NVS trước applied. Lỗi giữ last-known-good, `config_stale=true`. |
| `POST /api/devices/{id}/heartbeat` | Bearer + JSON door_status, armed_applied, pending_count, config_version_applied, config_stale, health, boot_id, uptime_ms, time_valid/timestamp | Chỉ HTTP 200 cùng `received_at` UTC hợp lệ là ACK; 401/403 quyền cần sửa, timeout/backoff; App không suy Online chỉ vì request phát. |
| `PUT /api/events/{event_id}/image` | Bearer; `Content-Type: image/jpeg`; ảnh trước metadata | HTTP 200 JSON `event_id`, `object_path=events/<id>.jpg`, `committed=true`, `provider` đúng. 204/body thiếu hoặc ID/path/provider sai không đủ ACK; retry/fallback theo loại lỗi. |
| `PUT /api/events/{event_id}` | Bearer; JSON event metadata, `image_status`, time_valid/timestamp, provider và sync_status=NEW | HTTP 200 JSON `event_id`, `committed=true`, `image_committed=true` khi có ảnh, `provider` đúng; metadata-only ERROR cần `image_committed=false`. Không coi chỉ ảnh thành công là SYNCED. |
| `GET /api/devices/{id}/commands` | Bearer; không body | JSON `commands[]` với command_id/device_id/type/issued_at/expires_at, `server_time` không thay NTP. Không có trusted UTC hoặc lệnh hết hạn thì từ chối side effect. |
| `POST /api/commands/{id}/ack` | Bearer; JSON `status=EXECUTED|FAILED|REJECTED`, `error_code` nếu có | HTTP 200 và body khớp command_id/status mới xác nhận; timeout/lost ACK retry cùng kết quả, không chạy lại lệnh; 409 khác trạng thái cần điều tra. |

```json
{"event_id":"SD001-<uuid>","object_path":"events/SD001-<uuid>.jpg","committed":true,"duplicate":false,"provider":"firebase"}
{"event_id":"SD001-<uuid>","committed":true,"image_committed":true,"created":true,"provider":"firebase"}
```

Hai dòng trên lần lượt là image ACK và metadata ACK minh họa; **không phải một JSON response gộp**. Request metadata hiện có trường `event_id`, `device_id`, `boot_id`, `event_type`, `door_status`, `time_valid`, `timestamp`, `uptime_ms`, `observed_ms`, `confirmed_ms`, `armed`, `buzzer`, `buzzer_requested`, `capture_requested`, `notify_requested`, `buzzer_enabled`, `buzzer_duration_sec`, `notification_enabled`, `config_version`, `image_status`, `image_path`, `storage_provider`, `sync_status`. Cloud chốt schema/size/required/null. Với `time_valid=false`, timestamp phải null, không dùng `server_time` không tin cậy. 401/403: không retry vô hạn; 408/429/5xx/timeout: transient; 4xx schema xác định: block/điều tra, không quay vòng. Phản hồi 2xx sai body không phải commit.

## 5.5. Bảng quyết định failover

| Tình huống | Firmware V1.0 | Trách nhiệm Backend/QC |
|---|---|---|
| Firebase đủ image + metadata ACK | Dừng, SYNCED; không thử Supabase/SD | Commit bền và trả đúng ID/provider/path. |
| Firebase ảnh OK, metadata lỗi/mất ACK | Chưa SYNCED, giữ `event_id`, có thể thử Supabase theo lỗi tạm; ghi cờ partial | Upsert idempotent và đối soát ảnh mồ côi; không báo ảnh đã lưu là event hoàn chỉnh. |
| Firebase timeout/408/429/5xx | Backoff/failover sang Supabase cùng ID | Trả retry hint/rate limit, test độc lập ingress. |
| Supabase đủ ACK | SYNCED ở Supabase, dừng | App hợp nhất lịch sử, quyền ảnh riêng tư. |
| Cả hai không commit hoặc Wi-Fi mất | Ghi SD `.ready` nếu consumer provisioned và thẻ ghi đủ | Thử no-Wi-Fi/Cloud outage, không giả ACK. |
| ACK mất rồi replay | Retry cùng ID, không xóa Pending trước ACK mới | Idempotent upsert, reject ID trùng khác dữ liệu; test cross-cloud duplicate. |
| 401/403 hoặc TLS sai | Fail closed; không bỏ xác minh cert, lưu/ghi lỗi theo đường hợp lệ | Sửa credential/CA/ACL, xác nhận response sạch token. |

## 5.6. Provisioning và identity — blocker hiện tại

`main.cpp` tạo local ID `SD-<MAC>` từ `ESP.getEfuseMac()` để NVS và event ID; nó **không phải** Cloud ID đã duyệt. `NetworkRuntime::configureCloud(const CloudEndpoint&, const CloudEndpoint&)` ở `src/network/NetworkRuntime.cpp` kiểm host/token/root CA PEM/device_id trước khi task bắt đầu; `readyFor(event)` còn kiểm prefix ID. **Không có lời gọi production tới hàm này** trong snapshot. `secrets.example.h` chỉ chứa macro mẫu; chép thành `secrets.h` và điền URL/token/CA không tự nối chúng với Cloud. Sau khi nhóm Cloud chốt hai ingress, identity/boot ID/event ID, token tối thiểu, CA và lifetime `CloudEndpoint`, nhóm SW phải thiết kế caller có sở hữu dữ liệu ổn định, review và test theo mốc riêng. Không đưa đoạn code wiring chưa kiểm vào tài liệu này, không ghi eFuse.

## 5.7. Phiếu 28 thông tin Cloud/App cần giao

Nguồn nguyên văn nội dung và trạng thái: `04_Cloud_App_Guide/CLOUD_INTEGRATION_REQUEST.md`; cột kết quả để trống cho nhóm tiếp nhận. Không gửi bí mật qua tài liệu/chat. Mục này và Phụ lục C dùng cùng danh sách 28 mục để tránh bỏ sót.

| STT | Nội dung cần cung cấp | Mục đích | Định dạng mong đợi | Phụ trách | Trạng thái | Kết quả bàn giao |
|---|---|---|---|---|---|---|
| 1 | Firebase ingress URL (staging) | HTTPS; backend/Cloud Function hoặc adapter | HTTPS URL staging | Cloud Backend | CHƯA CÓ |  |
| 2 | Supabase ingress URL (staging) | Phải **độc lập** Firebase (sự cố Firebase không chặn Supabase) | HTTPS URL staging | Cloud Backend | CHƯA CÓ |  |
| 3 | Môi trường staging tách biệt production | Dữ liệu thử không lẫn dữ liệu thật | Tài liệu/cấu hình staging được duyệt | Cloud Backend | CHƯA CÓ |  |
| 4 | Root CA (PEM) cho từng ingress | Firmware xác minh chứng chỉ; không dùng `setInsecure()` | Root CA PEM từng ingress | Cloud Backend | CHƯA CÓ |  |
| 5 | Phương thức xác thực | Đề xuất: `Authorization: Bearer <device_token>` | Tài liệu/cấu hình staging được duyệt | Cloud Backend | CHƯA CHỐT |  |
| 6 | Device ID | Đề xuất định dạng `SD001` | Device ID và mapping | Cloud Backend | CHƯA CHỐT |  |
| 7 | Device token (staging) | Riêng từng thiết bị, quyền tối thiểu, có thể thu hồi; thời hạn và cách gia hạn | Token riêng theo thiết bị, giao an toàn | Cloud Backend | CHƯA CÓ |  |
| 8 | Mã lỗi khi token hết hạn / sai quyền | Đề xuất 401 `token_expired` / 403 | Tài liệu/cấu hình staging được duyệt | Cloud Backend | CHƯA CHỐT |  |
| 9 | API Contract (endpoint, method) | 6 endpoint: config, heartbeat, image, event, commands, ack | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 10 | JSON Schema: config, event, heartbeat, command, ACK | Xem API_CONTRACT mục 4 và `tools/mock_cloud/fixtures/` | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA CÓ |  |
| 11 | HTTP Response Schema | Ảnh: `{event_id, object_path, committed}`; event: `{event_id, committed, image_committed, created}` | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 12 | Event ID và quy tắc upsert | `event_id` = `device_id` + UUID; PUT idempotent; cùng ID khác ảnh → 409 | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 13 | Thứ tự ảnh/metadata | Metadata `image_status=OK` chỉ nhận khi ảnh đã lưu; `ERROR` chỉ metadata | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 14 | Giới hạn kích thước ảnh, rate limit, `Retry-After` | Mock: 512 KB; 429 có `Retry-After` | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA CÓ |  |
| 15 | Config Version | Số nguyên tăng đơn điệu; thiết bị từ chối version cũ | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 16 | Nguồn cấu hình chính (authority) | Đề xuất: **Firebase**; Supabase không ghi đè (DECISIONS P-014) | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 17 | Command ID, loại lệnh | `TEST_BUZZER`, `TEST_CAPTURE`; `command_id` duy nhất | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 18 | Command Expiry | Đề xuất tối đa 60 s (`expires_at` UTC); `server_time` không thay trusted NTP thiết bị; xin xác nhận hiệu lực đến lúc bắt đầu side effect hay hoàn tất, và outcome khi camera đã bắt đầu | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 19 | Command ACK | `EXECUTED` / `FAILED` / `REJECTED` + `error_code`; ACK lặp idempotent; xin xác nhận `EXPIRED`, `CLOCK_INVALID`, `POLICY_BLOCKED`, `WRONG_DEVICE`, `INVALID_COMMAND` | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 20 | Heartbeat | Chu kỳ đề xuất 30 s; trường `door_status`, `armed_applied`, `config_version_applied`, `pending_count`, `health`; backend ghi `last_seen` | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 21 | Ngưỡng offline App | Đề xuất 90 s | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend / App | CHƯA XÁC NHẬN |  |
| 22 | Tần suất poll config/command | Đề xuất 5 s / 3 s — **xin đánh giá chi phí/hạn mức**; có thể thay bằng cơ chế khác do nhóm Cloud chọn (ngoài MQTT) | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 23 | FCM | Backend tin cậy gửi theo `armed` + `notification_enabled` trong snapshot sự kiện; firmware không giữ khóa FCM | Tài liệu/cấu hình staging được duyệt | Cloud Backend | CHƯA CÓ |  |
| 24 | Chống thông báo trùng | Cùng `event_id` không gửi FCM 2 lần (retry/mất ACK); lưu trạng thái thông báo riêng | Tài liệu/cấu hình staging được duyệt | Cloud Backend | CHƯA CÓ |  |
| 25 | Hợp nhất lịch sử hai Cloud | App đọc cả Firebase và Supabase, hợp nhất theo `event_id` (không chỉ fallback khi GET lỗi) | Tài liệu/cấu hình staging được duyệt | Cloud Backend / App | CHƯA CÓ |  |
| 26 | Quyền truy cập ảnh | Bucket riêng tư; App truy cập qua quyền người dùng/URL ký có hạn | Tài liệu/cấu hình staging được duyệt | Cloud Backend / App | CHƯA CÓ |  |
| 27 | Storage quota | Dung lượng, số object, chính sách xóa/lưu trữ | Tài liệu/cấu hình staging được duyệt | Cloud Backend / App | CHƯA CÓ |  |
| 28 | Chi phí dịch vụ | Gói Firebase (Storage/Functions) và Supabase hiện hành; có cần billing không | Tài liệu/cấu hình staging được duyệt | Cloud Backend / App | CHƯA CÓ |  |

## 5.8. Checklist nghiệm thu Backend staging

| Hạng mục | Cách kiểm có chứng cứ | Status |
|---|---|---|
| HTTPS/CA, host, token quyền tối thiểu | Chứng chỉ hợp lệ; sai cert/token/device trả lỗi; không log token | NOT RUN |
| Upload ảnh, metadata, ACK đúng ID/provider/path | Đọc object và record sau response; thử ảnh-only/metadata-only | NOT RUN |
| Retry/upsert/failover/dedup | Inject timeout/mất ACK/Firebase down/Supabase up, trùng ID khác ảnh | NOT RUN |
| Desired/applied config và command ACK | Version tăng, NVS applied, duplicate/expiry/reboot theo contract | NOT RUN |
| Heartbeat, Offline, FCM, quyền ảnh | Ghi `last_seen`, ngưỡng được duyệt, một push/event, bucket private | NOT RUN |

# CHƯƠNG 6. HƯỚNG DẪN NHÓM MOBILE APP DOORGUARD

## 6.1. Mục tiêu và ranh giới

DoorGuard cho người dùng có quyền xem trạng thái cửa, trạng thái kết nối, lịch sử/ảnh và yêu cầu Arm/Disarm/cấu hình/lệnh test qua Backend. Backend kiểm quyền, firmware báo applied/ACK. Không có Live Camera trong V1.0; màn Live chỉ là ý tưởng V1.1, không đưa vào tích hợp V1.0. Màn đăng nhập/quản lý quyền và tổng quan được mô tả trong thiết kế/slide nhưng chi tiết UI/API người dùng vẫn do nhóm App/Cloud xác nhận.

## 6.2. Màn hình và công việc cần xây

Đăng nhập/quyền thiết bị; tổng quan trạng thái cửa và Online/Offline; Arm/Disarm; lịch sử event; ảnh riêng tư; cấu hình thời lượng còi, bật/tắt còi/thông báo; Test Buzzer; Test Capture; trạng thái lệnh, lỗi, chờ và offline. Với từng màn, ghi `device_id`, thời gian dữ liệu, desired/applied, loading/error/empty; không hiển thị camera stream hoặc kết quả test hardware giả.

## 6.3. Online/Offline và trạng thái thiết bị

Backend ghi `last_seen` từ heartbeat đã ACK. App đọc cùng `door_status`, `armed_applied`, `config_version_applied`, `config_stale`, `pending_count`, `health.camera/sd/wifi`, `boot_id`, `uptime_ms`. Ngưỡng Offline 90 giây là PROVISIONAL; Backend/App phải duyệt và so thời gian nhận có tin cậy. `pending_count=null` là không đo được, không đồng nghĩa 0; `camera=null` là chưa xác minh, không phải camera tốt. Thấy desired config mới không nghĩa device đã áp dụng; mất heartbeat không giữ Online cũ. Dùng thời điểm nhận Cloud riêng với timestamp sự kiện.

## 6.4. Arm/Disarm

App gửi desired config qua Backend đã xác thực; Backend tăng `config_version` và cho device poll ở Firebase ingress. Device kiểm schema/ID/version, ghi NVS rồi báo applied snapshot/heartbeat; App chỉ chuyển trạng thái **đã áp dụng** khi version và `armed_applied` khớp. Nếu timeout/offline hoặc version cũ, hiển thị đang chờ/thất bại và giữ trạng thái thực tế cuối có thời điểm. Không coi HTTP response của nút bấm là firmware đã Arm/Disarm; P-004 ảnh khi Disarmed vẫn chưa duyệt.

## 6.5. Test Buzzer và Test Capture

Backend phát `command_id` duy nhất, `device_id`, `type=TEST_BUZZER|TEST_CAPTURE`, `issued_at`, `expires_at` UTC theo DRAFT. App hiển thị requested → queued/awaiting ACK → EXECUTED, FAILED hoặc REJECTED; timeout của App là chưa biết kết quả, không đổi thành FAILED nếu device chưa phản hồi. Device dùng NTP tin cậy, ledger để tránh chạy lại duplicate, kiểm expiry ngay trước side effect. `TEST_BUZZER` bản V1.0 bị REJECTED `GPIO12_UNVERIFIED`; `TEST_CAPTURE` cần Armed/Cloud ID hợp lệ. Các mã `EXPIRED`, `CLOCK_INVALID`, `WRONG_DEVICE`, `POLICY_BLOCKED`, `INVALID_COMMAND` còn PROVISIONAL. Lệnh đã vào camera driver không hủy cưỡng bức, outcome sau Disarm/expiry là O-007 OPEN. ACK lặp chỉ xác nhận cùng result; `UNVERIFIED_REBOOT` cần hiển thị riêng theo contract được duyệt.

## 6.6. Lịch sử và ảnh

Đọc lịch sử Firebase và Supabase theo quyền người dùng, hợp nhất `event_id` trước khi render. Cùng ID có thể nằm hai Cloud khi mất ACK; không hiển thị hai thẻ event. Hiển thị timestamp UTC của event theo múi giờ App nếu `time_valid=true`, hoặc “thời gian thiết bị chưa xác minh” và `received_at` tách biệt nếu null. Ảnh `image_status=ERROR` hoặc object chưa khả dụng cần placeholder/lỗi, không gắn ảnh khác ID. Bucket private, URL ký có hạn/quyền là việc Backend/App chốt. Pending trên SD chưa phải event đọc được từ Cloud cho tới replay ACK.

## 6.7. FCM

Backend tin cậy gửi FCM theo snapshot `armed`/`notification_enabled` của sự kiện, idempotent theo `event_id`; firmware không giữ FCM admin key. App đăng ký token người dùng/thiết bị với Backend, xử lý push khi foreground/background, mở đúng event khi nhấn, truy cập ảnh theo quyền hiện tại. Khi push đến trước ảnh hoặc event sync, hiển thị trạng thái chờ phù hợp. Không kết luận FCM PASS từ Mock firmware.

## 6.8. Bảng chức năng và nguồn dữ liệu

| Chức năng App | Nguồn dữ liệu | API/contract liên quan | Điều kiện | Trạng thái hiển thị |
|---|---|---|---|---|
| Cửa/Online | Backend heartbeat đã nhận | `POST .../heartbeat` device→Backend DRAFT | `last_seen`, null health | Online/Offline/unknown + thời điểm |
| Arm/Disarm/còi/thông báo | Backend desired + device applied | `GET .../config`, heartbeat DRAFT | device ID/version/ACK | Requested/Applied/Stale |
| Test Buzzer/Capture | Backend command + device ACK | `GET .../commands`, `POST .../ack` DRAFT | quyền, trusted NTP, GPIO12 gate | Pending/EXECUTED/FAILED/REJECTED |
| Lịch sử/ảnh | Firebase + Supabase Backend; ảnh private | Image/event PUT là **device API**, App API chưa chốt | dedup ID/ACL | event, ảnh lỗi/chờ, thời gian tin cậy |
| FCM | Backend tin cậy | Không có FCM endpoint firmware | Armed/notification, dedup | push và deep link đúng ID |

## 6.9. Checklist App

Nhóm App cần chốt user auth/device ACL, schema đọc lịch sử/ảnh, màn hình và trạng thái mục 6.2, desired/applied, offline/null, command lifecycle, dedup hai Cloud, private image và FCM; thử bằng staging với token người dùng thật của môi trường test. Ghi screenshot/log/request đã khử bí mật; ghép với QC 49 TC. Tất cả hiện **NOT RUN** trên App thật.

# CHƯƠNG 7. QUY TRÌNH TÍCH HỢP TOÀN HỆ THỐNG

Mỗi bước chỉ chuyển tiếp khi điều kiện trong bảng đạt bằng chứng. Cloud staging và DoorGuard UI có thể phát triển **song song** trong khi nhóm HW kiểm linh kiện; E2E chỉ bắt đầu sau khi cả ba nhánh sẵn sàng.

| Bước | Chủ trì; đầu vào | Công việc/sản phẩm đầu ra | Điều kiện chuyển và phối hợp |
|---|---|---|---|
| 1. Kiểm gói | SW/QC; ZIP | Hash, manifest/verifier, biên bản nhận | Hash đúng; báo SW nếu khác. |
| 2. Build source | SW/HW; `01_Source_Code` | Log build hai profile | SUCCESS; build chỉ là precondition. |
| 3. Nguồn/GPIO | HW; sơ đồ/checklist | Điện áp, pinout, strap GPIO12/13 | An toàn mới nạp; phối hợp SW nếu pin xung đột. |
| 4. Nạp HW profile | HW; COM và build | Serial boot/DIAG | Nạp theo PlatformIO, không reset loop. |
| 5. Linh kiện | HW; board | 10 phiếu bài 4.6 | Camera/SD/sensor/PSRAM/nguồn có log và phép đo. |
| 6. Lỗi HW | HW→SW; evidence | Bug Report và mức ưu tiên | Triệu chứng tái hiện, không tự đổi GPIO. |
| 7. Cloud staging | Cloud; 28 mục | Hai ingress độc lập, DB/Storage/ACL | Test contract và cert/token tối thiểu. |
| 8. API Contract | Cloud+SW+App; DRAFT | Schema/ACK/status/limits đã duyệt | Không dùng mock schema làm production ngầm. |
| 9. Identity | Cloud+SW; local ID/boot ID | Mapping device ID, auth/token | `readyFor()` có thể xác thực đúng event ID. |
| 10. Provision firmware | SW+Cloud; contract/secret an toàn | Caller/lifetime CloudEndpoint + build/retest | Review, staging test; không nhúng admin key. |
| 11. Firebase | Cloud+SW/QC; staging | Ảnh+metadata ACK, config/command/heartbeat | Record/object bền và ACK đúng ID. |
| 12. Supabase | Cloud+SW/QC; staging | Dự phòng độc lập, upsert | Firebase down vẫn commit đúng. |
| 13. Offline SD | HW+SW/QC; thẻ/Cloud fault | Pending/replay, ACK local | Không mất dữ liệu/không xóa trước ACK theo TC. |
| 14. DoorGuard | App+Cloud; staging | Màn và trạng thái thực | Desired/applied, Offline, ảnh/private, dedup. |
| 15. Control/FCM | App+Cloud+SW/QC | Command ACK, push | Điều kiện GPIO12/rights/expiry và dedup. |
| 16. E2E | QC+toàn nhóm | 49 TC với Actual/evidence | Mọi precondition HW/CLOUD/APP đáp ứng. |
| 17. Bug Report | QC; test FAIL | Defect có Expected/Actual/log | SW nhận và phân loại risk vs defect. |
| 18. Sửa/Retest | SW+QC; defect | Fix, build, regression, retest | QC xác minh, không tự CLOSED. |
| 19. Nghiệm thu | Chủ nhiệm/QC; toàn bộ evidence | Biên bản Go/No-go | OPEN/PROVISIONAL chốt, 49 TC đủ bằng chứng. |

# CHƯƠNG 8. KẾT QUẢ KIỂM THỬ PHẦN MỀM ĐÃ BÀN GIAO

## 8.1. Build Prompt 14

| Profile | RAM tĩnh | Flash | Application firmware.bin | Ghi chú |
|---|---:|---:|---:|---|
| esp32cam | 54.888 B | 1.133.577 B | 1.140.160 B | Build SUCCESS, chưa nạp. |
| esp32cam_hw_test | 55.168 B | 1.137.293 B | 1.143.872 B | Build SUCCESS, DIAG chưa chạy board. |

Nguồn: `02_Firmware/FIRMWARE_INFO.md` và `08_Test_Evidence/artifacts/handover/prompt14/build_*.log`. RAM trên là tĩnh; heap/PSRAM/stack runtime chưa đo. Build staging cùng máy có cùng size nhưng binary không byte-identical, không phải xác minh máy Windows thứ hai.

## 8.2. Kết quả host không trùng

| Bộ | PASS | FAIL | Bằng chứng |
|---|---:|---:|---|
| Native Unit Test | 122 | 0 | `native_all.log` |
| Mock Server localhost | 27 | 0 | `mock_server.log` |
| Cloud Adapter localhost | 10 | 0 | `cloud_adapter.log` |
| SyncManager localhost | 8 | 0 | `sync_integration.log` |
| Remote Control localhost | 9 | 0 | `remote_integration.log` |
| Independent QC harness | 19 | 0 | `qc_faults.log` |
| **Tổng** | **195** | **0** | `results.json` |

Các lần retest Native thuộc cùng bộ 122, không cộng thêm. Mock localhost không xác minh TLS ESP32, Cloud lưu bền hoặc App. 49 TC nghiệm thu tách riêng, tất cả NOT RUN. Đọc workbook `05_Test_Cases/SnapDoor_IoT_Software_Test_Results.xlsx`: Summary công thức, tab chi tiết từng suite, 49 Acceptance và 3 defect; xem lệnh/log/assertion từng hàng trước khi dùng làm bằng chứng.

## 8.3. Cách dùng ba Excel

`SnapDoor_IoT_Software_Test_Results.xlsx` là minh chứng 195 bài host, không ghi nghiệm thu board vào đây. `TestCase_SnapDoor_IoT.xlsx` là **49 TC gốc** với 7 cột; giữ nguyên ID/Steps/Expected/Actual trống/Status NOT RUN, ghi thực thi ở bản kết quả riêng theo template QC. `06_QC_Bug_Report/SnapDoor_IoT_Bug_Report.xlsx` là ba defect được điền từ mẫu trống `Bug_Report.xlsx` tìm tại Downloads; file đích danh `Bug_Report(5).xlsx` thiếu, không khẳng định cùng layout. Khi phát hiện lỗi mới, lập dòng mới có bằng chứng, không sửa trạng thái lỗi cũ theo suy đoán.

## 8.4. Ba defect

| ID | Nguyên nhân và sửa | Retest/mức chứng minh | Severity/Priority/State và điều kiện CLOSED |
|---|---|---|---|
| P09-DEF-01 Pending ACK Recovery | Ghi thẳng `.ack` để lại marker dở. Sửa `.ack.tmp` + readback/rename, quarantine 16 slot sau ACK Cloud mới; giữ payload. | Native fake FS/Sync, Mock, QC fault harness PASS; SD/FAT/power loss thật chưa kiểm. | Medium/P2/**RESOLVED**; QC chạy SD thật và xác nhận recovery trước CLOSED. |
| P09-DEF-02 Expired Command Execution | Deadline trước đây chỉ kiểm lúc nhận. Sửa `CommandDeadline` qua queue và guard ngay trước còi/camera, UTC+monotonic/policy/device ID. | Native fake clock/side-effect counters, Mock/QC PASS; FreeRTOS/GPIO/camera thật chưa kiểm. | Medium/P2/**RESOLVED**; QC kiểm trên board/staging và chốt O-007 trước CLOSED. |
| QC-DOC-01 Outdated Workspace Path | `CLAUDE.md` còn D:; AGENTS/D-015 nêu C:. Tài liệu D-001 lịch sử đã đánh superseded; giữ `CLAUDE.md` theo quy tắc hai công cụ. | Đối chiếu văn bản; không có retest sửa hoàn toàn. | Low/P3/**OPEN một phần**; đồng bộ chỉ dẫn hiện hành khi được duyệt và retest trước CLOSED. |

Nguồn: `06_QC_Bug_Report/QC_BUG_REPORT_DETAILS.md`, `QC_RETEST_SUMMARY.md`, `PROMPT14_BUG_REPORT_UPDATE.md`. RESOLVED ở host không phải CLOSED. Risk chưa kiểm là mục riêng, không tự biến thành bug.

## 8.5. Nghiệm thu 49 TC

49/49 NOT RUN trong Excel gốc, gồm sensor, alarm, camera, SD, network, Cloud, sync, config/command/App, nguồn/hiệu năng/bảo mật. Mọi TC cần board thật; 21 phụ thuộc Cloud, 6 phụ thuộc App theo `REQUIREMENTS_TRACEABILITY.md`. QC chọn môi trường đúng Precondition từng hàng, thu log/ảnh đo thực, đánh PASS/FAIL/BLOCKED/NOT RUN trên **file kết quả riêng**. Phụ lục D giữ đúng nội dung 49 TC gốc.

# CHƯƠNG 9. XỬ LÝ SỰ CỐ VÀ PHỐI HỢP SỬA LỖI

## 9.1. Bảng xử lý sự cố an toàn

| Triệu chứng | Nguyên nhân cần kiểm | Kiểm tra và xử lý an toàn; nhóm chủ trì/chuyển SW |
|---|---|---|
| PlatformIO không nhận dự án / không tìm `pio` | Mở sai root, PATH Terminal cũ | Mở `01_Source_Code` có `platformio.ini`; `pio --version` hoặc `& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" --version`. SW hỗ trợ nếu config không parse. |
| Không thấy COM / upload thất bại | Cáp chỉ sạc, driver, port bận, GPIO0/reset/UART | `pio device list`, đóng monitor, kiểm cáp/nguồn/boot mode theo đế. HW giữ log upload; chuyển SW nếu lỗi build/profile. |
| Không boot / reset lặp | Nguồn yếu, GPIO12 strap, camera/SD, brownout | HW đo 5V khi tải, reset reason và GPIO12 lúc boot; dừng test nặng. Không tắt Brownout/Watchdog hay ghi eFuse. |
| Camera init lỗi / không PSRAM | Cáp OV2640, PSRAM/module, nguồn | HW tắt nguồn kiểm cáp, `DIAG STATUS`/`DIAG CAMERA` khi được phép; lưu mã `CameraResult`; SW xem source nếu cùng board tốt vẫn lỗi. |
| SD không mount / GPIO13 sai | FAT32, pin SD, GPIO13 DAT3, nhiễu/nguồn | HW tắt nguồn kiểm thẻ, `DIAG SD` ở hai trạng thái cửa; giữ Pending, không đổi pin. Chuyển SW kèm log/ảnh mạch. |
| Còi không kêu | GPIO12 khóa, driver/active level, Armed/buzzer_enabled | `DIAG_GATES`, `DIAG BUZZER_TIMER`; HW đo driver/strap. Khóa chưa verified là hành vi đúng, không bypass. |
| Wi-Fi không nối / NTP invalid | SSID 2,4 GHz, DHCP, DNS/UDP, nguồn | `DIAG_NETWORK`, `WIFI_PHASE`, `TIME_VALID`; kiểm AP và credential cục bộ không log password. SW nếu reconnect FSM lỗi. |
| HTTPS/TLS lỗi / HTTP 401/403 | CA/host, clock, token/ACL/device ID | Cloud+SW kiểm cert chain/host/UTC, response đã khử token và `readyFor`; không dùng HTTP hoặc `setInsecure()`. |
| ACK Cloud sai / Pending không replay | ID/provider/path/commit thiếu, `.ready`/`.ack`/`.blocked`, SD lỗi | Cloud kiểm record/object; SW/QC kiểm log Pending, cùng event ID và marker; không xóa file để thử lại. |
| App sai Online/applied / command không chạy | last_seen cũ, desired≠applied, expiry, ledger đầy, GPIO12 lock | App+Cloud đọc heartbeat/ACK, SW kiểm queue/ledger/trusted time; phân biệt REJECTED/FAILED/timeout, chuyển SW khi guard sai. |
| Push FCM không đến | Backend chưa cấu hình, quyền/token App, dedup | Cloud kiểm FCM server log theo event ID; App kiểm token/quyền/foreground. Firmware không gửi FCM trực tiếp. |

## 9.2. Mẫu gửi lỗi về nhóm phần mềm

`Defect ID (nếu có): ____; V1.0 ZIP SHA-256 / binary hash: ____; profile: ____; board/model/PSRAM/SD/nguồn/UPS: ____; Cloud staging/App version: ____; ngày giờ và múi giờ: ____; bước tái hiện 1–N: ____; Expected: ____; Actual: ____; Serial log thô: ____; HTTP response đã khử token: ____; ảnh/video/sơ đồ/điện áp: ____; tần suất: ____; tác động: ____; người ghi: ____.` Không gửi secret hoặc ảnh riêng tư vào issue công khai. SW phân biệt lỗi sản phẩm với blocker môi trường/risk, sửa nguyên nhân, chạy regression; QC retest độc lập.

# CHƯƠNG 10. KẾ HOẠCH VÀ CHECKLIST BÀN GIAO

## 10.1. Nhóm phần mềm

Source snapshot/manifest, hai binary/hash, build/test log, 195 bài, README, API DRAFT, guide HW/Cloud/App và hồ sơ ba defect đã đóng gói. SW tiếp tục giải thích source, nhận lỗi có chứng cứ, cùng Cloud chốt 28 mục và provisioning/caller sau review; không tự đánh Production Ready.

## 10.2. Nhóm phần cứng

Kiểm linh kiện/nguồn/UPS và GND, GPIO12 strap/driver/active level, GPIO13/MC-38 với SD 1-bit, OV2640/PSRAM/NVS; build/nạp HW profile theo quyền, chạy 10 bài 4.6 và đo đồng thời, lưu Actual/log/ảnh. Chỉ SW sửa cấu hình GPIO12 sau gate. Không tự đổi pin, tắt bảo vệ nguồn hay ghi eFuse.

## 10.3. Nhóm Cloud Backend

Điền 28 mục, staging độc lập, thiết kế/duyệt sáu endpoint DRAFT, token/CA/ID, ACK lưu bền, upsert và cross-cloud dedup, private image, desired/applied, command, heartbeat và FCM. Cùng SW test caller/provisioning trước Cloud E2E; giữ secret ngoài repo.

## 10.4. Nhóm App

Chốt API người dùng/quyền, xây màn mục 6.2; hiển thị desired/applied/Offline đúng, dedup sự kiện, ảnh riêng tư, lệnh test và FCM; ghi UI evidence. Không trình bày Live Camera là tính năng V1.0.

## 10.5. Checklist nghiệm thu toàn hệ thống

| Công việc | Chủ trì | Điều kiện bắt đầu | Kết quả cần đạt | Minh chứng | Trạng thái |
|---|---|---|---|---|---|
| Board boot/nguồn/GPIO | HW/QC | Nạp HW profile an toàn | Không reset loop, đo mức đúng | Log + ảnh/đồng hồ | NOT RUN |
| Camera/SD/cửa/còi | HW/QC | Gate GPIO12, quyền chụp | TC liên quan đạt đúng Expected | JPEG, log, phép đo | NOT RUN |
| Hai Cloud và Pending | Cloud/SW/QC | Contract, ID, cert/token, board | ACK/failover/replay đúng | DB/object + log | NOT RUN |
| DoorGuard/FCM | App/Cloud/QC | Backend staging, quyền | Applied/Online/lịch sử/push đúng | UI + server log | NOT RUN |
| 49 TC gốc | QC | Mọi precondition | PASS/FAIL có minh chứng từng hàng | Kết quả riêng | NOT RUN |
| Defect retest | QC/SW | HW/Cloud/App phù hợp | Chỉ CLOSED theo điều kiện mục 8.4 | Log/ảnh/bug record | NOT RUN |

## 10.6. Giới hạn và quyết định còn mở

Ledger command 16 slot không tự evict; ACK marker quarantine 16 slot, retention/cleanup Pending chưa chốt; cloud-first có cửa sổ mất điện trước SD; duplicate giữa Firebase/Supabase cần App/Backend hợp nhất. Caller `CloudEndpoint` tương lai phải bảo đảm lifetime `const char*`; DNS/TLS và handoff đồng bộ có thể chặn, queue hữu hạn có thể đầy, heartbeat bị starve, capture in-flight không hủy cưỡng bức. GPIO12/13, SD 1-bit, nguồn/PSRAM/stack chưa đo; Cloud identity/provisioning thiếu. P-004, O-001, O-003, O-007 và các tham số PROVISIONAL chưa được duyệt. Đây là **rủi ro/blocker**, không tự ghi thành defect đã xảy ra. Xem `09_Handover/KNOWN_LIMITATIONS_AND_DECISIONS.md` và `07_Technical_Documents/RISK_REGISTER.md`.

## 10.7. Biên bản xác nhận bàn giao

| Trường | Nội dung để điền khi nhận |
|---|---|
| Phiên bản/gói | SnapDoor IoT V1.0, ZIP SHA-256 nêu mục 3.1 |
| Ngày bàn giao | ____________________ |
| Người bàn giao | ____________________ |
| Người tiếp nhận phần cứng | ____________________ |
| Người tiếp nhận Cloud Backend | ____________________ |
| Người tiếp nhận Mobile App | ____________________ |
| Danh sách sản phẩm thực nhận | ____________________ |
| Nội dung chưa hoàn thành / ghi chú | ____________________ |
| Chữ ký người bàn giao | ____________________ |
| Chữ ký người nhận HW / Cloud / App | ____________________ |

# PHỤ LỤC A. LỆNH THƯỜNG DÙNG

Các lệnh build/test chạy trong `01_Source_Code`, trừ lệnh hash/verifier ở workspace chứa `release/`. Lệnh upload/DIAG chỉ nhóm HW thực hiện khi đã kiểm an toàn. Native GCC/DLL cần WinLibs `mingw64\bin` trên PATH **phiên Terminal**, không chép DLL vào project.

```powershell
pio --version
pio device list
pio run -e esp32cam
pio run -e esp32cam_hw_test
pio run -e esp32cam_hw_test -t upload
pio device monitor -b 115200
pio test -e native
python -I -m unittest discover -s tools/mock_cloud/tests -v
python -I tools/cloud_adapter_integration/test_adapter_mock.py
python -I tools/sync_integration/test_sync_mock.py
python -I tools/remote_control_integration/test_remote_mock.py
python -I scripts/handover/verify_profile_isolation.py
```

`scripts/handover/run_checks.ps1` chạy toàn bộ regression và lưu log; `scripts/gen_traceability.py` có thể ghi file tài liệu nên chỉ dùng trên bản sao khi muốn giữ snapshot nguyên vẹn. Serial Monitor 115200: `DIAG HELP`, `DIAG STATUS`, `DIAG SD`, `DIAG CAMERA`, `DIAG CAM_SD`, `DIAG BUZZER_TIMER`, `DIAG BUZZER` (khóa). Các lệnh `DIAG CAMERA/CAM_SD` có thể chụp ảnh thật, không tự chạy chỉ để hoàn tất checklist.

# PHỤ LỤC B. ÁNH XẠ MODULE → SOURCE

| Chức năng | File chính trong `01_Source_Code` | Dấu vết cần xem |
|---|---|---|
| Sensor/debounce/FSM | `src/hardware/DoorSensor.*`, `DoorSensorCore.*` | GPIO13, event cạnh |
| Buzzer/timer/policy | `src/hardware/Buzzer.*`, `BuzzerTimer.*`, `src/services/AlarmPolicy.*` | `BUZZER_LEVEL_VERIFIED`, Armed |
| Camera/frame | `src/hardware/Camera.*`, `CameraFrame.*`, `src/services/CaptureWorker.*` | RAII, JPEG, release once |
| Event/queue | `src/services/EventPipeline.*`, `EventRuntime.*`, `src/main.cpp` | event ID, worker, DIAG |
| Wi-Fi/NTP/TLS | `src/network/WiFiManager.*`, `TimeService.*`, `HttpsTransport.*`, `TlsWire.*` | clock trust, cert, timeout |
| Cloud | `src/cloud/CloudAdapter.*`, `FirebaseService.*`, `SupabaseService.*` | ingress/ACK validation |
| Failover/replay | `src/services/SyncManager.*`, `src/storage/SDStorage.*`, `PendingStore.*`, `SDPendingRepository.*` | `.ready/.ack/.blocked` |
| Config/command | `src/services/ConfigManager.*`, `NvsConfigStore.*`, `RemoteControl.*`, `NvsCommandLedger.*` | desired/applied, expiry, ledger |
| Network task | `src/network/NetworkRuntime.*` | configureCloud, queues, heartbeat |
| Tham số/kiểu | `include/config.h`, `include/models.h`, `include/secrets.example.h` | PROVISIONAL, không lưu secret thật |

# PHỤ LỤC C. 28 THÔNG TIN CLOUD/APP CẦN CUNG CẤP

Đây là bản tra cứu lại cùng 28 mục của Chương 5.7; trạng thái và ô kết quả không được điền thay nhóm Cloud/App.

| STT | Nội dung cần cung cấp | Mục đích | Định dạng mong đợi | Phụ trách | Trạng thái | Kết quả bàn giao |
|---|---|---|---|---|---|---|
| 1 | Firebase ingress URL (staging) | HTTPS; backend/Cloud Function hoặc adapter | HTTPS URL staging | Cloud Backend | CHƯA CÓ |  |
| 2 | Supabase ingress URL (staging) | Phải **độc lập** Firebase (sự cố Firebase không chặn Supabase) | HTTPS URL staging | Cloud Backend | CHƯA CÓ |  |
| 3 | Môi trường staging tách biệt production | Dữ liệu thử không lẫn dữ liệu thật | Tài liệu/cấu hình staging được duyệt | Cloud Backend | CHƯA CÓ |  |
| 4 | Root CA (PEM) cho từng ingress | Firmware xác minh chứng chỉ; không dùng `setInsecure()` | Root CA PEM từng ingress | Cloud Backend | CHƯA CÓ |  |
| 5 | Phương thức xác thực | Đề xuất: `Authorization: Bearer <device_token>` | Tài liệu/cấu hình staging được duyệt | Cloud Backend | CHƯA CHỐT |  |
| 6 | Device ID | Đề xuất định dạng `SD001` | Device ID và mapping | Cloud Backend | CHƯA CHỐT |  |
| 7 | Device token (staging) | Riêng từng thiết bị, quyền tối thiểu, có thể thu hồi; thời hạn và cách gia hạn | Token riêng theo thiết bị, giao an toàn | Cloud Backend | CHƯA CÓ |  |
| 8 | Mã lỗi khi token hết hạn / sai quyền | Đề xuất 401 `token_expired` / 403 | Tài liệu/cấu hình staging được duyệt | Cloud Backend | CHƯA CHỐT |  |
| 9 | API Contract (endpoint, method) | 6 endpoint: config, heartbeat, image, event, commands, ack | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 10 | JSON Schema: config, event, heartbeat, command, ACK | Xem API_CONTRACT mục 4 và `tools/mock_cloud/fixtures/` | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA CÓ |  |
| 11 | HTTP Response Schema | Ảnh: `{event_id, object_path, committed}`; event: `{event_id, committed, image_committed, created}` | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 12 | Event ID và quy tắc upsert | `event_id` = `device_id` + UUID; PUT idempotent; cùng ID khác ảnh → 409 | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 13 | Thứ tự ảnh/metadata | Metadata `image_status=OK` chỉ nhận khi ảnh đã lưu; `ERROR` chỉ metadata | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 14 | Giới hạn kích thước ảnh, rate limit, `Retry-After` | Mock: 512 KB; 429 có `Retry-After` | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA CÓ |  |
| 15 | Config Version | Số nguyên tăng đơn điệu; thiết bị từ chối version cũ | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 16 | Nguồn cấu hình chính (authority) | Đề xuất: **Firebase**; Supabase không ghi đè (DECISIONS P-014) | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 17 | Command ID, loại lệnh | `TEST_BUZZER`, `TEST_CAPTURE`; `command_id` duy nhất | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 18 | Command Expiry | Đề xuất tối đa 60 s (`expires_at` UTC); `server_time` không thay trusted NTP thiết bị; xin xác nhận hiệu lực đến lúc bắt đầu side effect hay hoàn tất, và outcome khi camera đã bắt đầu | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 19 | Command ACK | `EXECUTED` / `FAILED` / `REJECTED` + `error_code`; ACK lặp idempotent; xin xác nhận `EXPIRED`, `CLOCK_INVALID`, `POLICY_BLOCKED`, `WRONG_DEVICE`, `INVALID_COMMAND` | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 20 | Heartbeat | Chu kỳ đề xuất 30 s; trường `door_status`, `armed_applied`, `config_version_applied`, `pending_count`, `health`; backend ghi `last_seen` | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 21 | Ngưỡng offline App | Đề xuất 90 s | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend / App | CHƯA XÁC NHẬN |  |
| 22 | Tần suất poll config/command | Đề xuất 5 s / 3 s — **xin đánh giá chi phí/hạn mức**; có thể thay bằng cơ chế khác do nhóm Cloud chọn (ngoài MQTT) | Theo API Contract DRAFT; chờ xác nhận | Cloud Backend | CHƯA XÁC NHẬN |  |
| 23 | FCM | Backend tin cậy gửi theo `armed` + `notification_enabled` trong snapshot sự kiện; firmware không giữ khóa FCM | Tài liệu/cấu hình staging được duyệt | Cloud Backend | CHƯA CÓ |  |
| 24 | Chống thông báo trùng | Cùng `event_id` không gửi FCM 2 lần (retry/mất ACK); lưu trạng thái thông báo riêng | Tài liệu/cấu hình staging được duyệt | Cloud Backend | CHƯA CÓ |  |
| 25 | Hợp nhất lịch sử hai Cloud | App đọc cả Firebase và Supabase, hợp nhất theo `event_id` (không chỉ fallback khi GET lỗi) | Tài liệu/cấu hình staging được duyệt | Cloud Backend / App | CHƯA CÓ |  |
| 26 | Quyền truy cập ảnh | Bucket riêng tư; App truy cập qua quyền người dùng/URL ký có hạn | Tài liệu/cấu hình staging được duyệt | Cloud Backend / App | CHƯA CÓ |  |
| 27 | Storage quota | Dung lượng, số object, chính sách xóa/lưu trữ | Tài liệu/cấu hình staging được duyệt | Cloud Backend / App | CHƯA CÓ |  |
| 28 | Chi phí dịch vụ | Gói Firebase (Storage/Functions) và Supabase hiện hành; có cần billing không | Tài liệu/cấu hình staging được duyệt | Cloud Backend / App | CHƯA CÓ |  |

# PHỤ LỤC D. 49 TEST CASE NGHIỆM THU GỐC

Nội dung 7 cột dưới đây được chép từ `05_Test_Cases/TestCase_SnapDoor_IoT.xlsx`, sheet `49_TestCase_SnapDoor`, hàng 11–59; không sửa ID/Steps/Expected. Actual gốc trống, Status gốc NOT RUN. “Nhóm đề xuất” chỉ để phân công chạy, không là cột Excel gốc. Không dùng phụ lục này để thay workbook gốc khi ghi kết quả.

### TC_ENV_001 — Build và nạp firmware

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_ENV_001 |
| Title | Build và nạp firmware |
| Precondition | VS Code, PlatformIO; board ESP32-CAM AI-Thinker kết nối USB-UART. |
| Steps | 1. Chạy pio run.<br>2. Chạy pio run -t upload.<br>3. Reset board và mở Serial Monitor 115200. |
| Expected Result | Build và upload thành công; board chạy bình thường, log khởi tạo hiển thị, không reset liên tục. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_SEN_001 — Đọc trạng thái cửa ban đầu

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SEN_001 |
| Title | Đọc trạng thái cửa ban đầu |
| Precondition | MC-38 nối GPIO13/GND; đã xác minh mức logic. |
| Steps | 1. Khởi động khi cửa đóng, đọc log.<br>2. Tắt/bật nguồn khi cửa mở, đọc log. |
| Expected Result | Trạng thái CLOSED/OPEN khớp thực tế ở mỗi lần khởi động; không nhầm cạnh mở mới. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_SEN_002 — Phát hiện mở và đóng cửa

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SEN_002 |
| Title | Phát hiện mở và đóng cửa |
| Precondition | Board đã khởi động; cửa đóng ổn định. |
| Steps | 1. Mở cửa, chờ ổn định.<br>2. Đóng cửa, chờ ổn định.<br>3. Đối chiếu log. |
| Expected Result | Có đúng một DOOR_OPEN cho lần mở; trạng thái chuyển OPEN rồi CLOSED chính xác. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_SEN_003 — Giữ cửa mở lâu

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SEN_003 |
| Title | Giữ cửa mở lâu |
| Precondition | Cửa đóng; camera và log hoạt động. |
| Steps | 1. Mở cửa.<br>2. Giữ mở 60 giây.<br>3. Kiểm tra số event mới. |
| Expected Result | Chỉ một event mở cửa; không phát sinh ảnh/log lặp do giữ HIGH. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_SEN_004 — Chống nhiễu ngắn

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SEN_004 |
| Title | Chống nhiễu ngắn |
| Precondition | Ngưỡng debounce cấu hình 50 ms; có công cụ mô phỏng tín hiệu an toàn 3,3V. |
| Steps | 1. Tạo xung mở 20 ms rồi trả trạng thái đóng.<br>2. Lặp 10 lần.<br>3. Kiểm tra log và còi. |
| Expected Result | Không xác nhận DOOR_OPEN và không kích hoạt còi từ các xung ngắn hơn ngưỡng. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_SEN_005 — Kiểm tra ngưỡng debounce

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SEN_005 |
| Title | Kiểm tra ngưỡng debounce |
| Precondition | Đã xác nhận ngưỡng 50 ms; có bộ tạo xung hoặc mô phỏng. |
| Steps | 1. Thử tín hiệu ổn định 49, 50 và 51 ms, trở về đóng giữa các lần.<br>2. Lặp và ghi thời điểm xác nhận. |
| Expected Result | 49 ms bị lọc; từ 50 ms được xác nhận theo độ phân giải lấy mẫu thực tế; ghi sai lệch nếu có. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_SEN_006 — Mở cửa nhiều lần liên tiếp

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SEN_006 |
| Title | Mở cửa nhiều lần liên tiếp |
| Precondition | Cửa đóng; các module sẵn sàng. |
| Steps | 1. Mở/đóng 10 lần, mỗi trạng thái ổn định trên ngưỡng.<br>2. Đối chiếu event_id và số lần mở. |
| Expected Result | 10 sự kiện mở hợp lệ, ID riêng; trạng thái cuối đúng; không treo. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_SEN_007 — Cạnh mở khi đang upload

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SEN_007 |
| Title | Cạnh mở khi đang upload |
| Precondition | Cloud staging có thể trì hoãn phản hồi; thiết bị online. |
| Steps | 1. Mở cửa để bắt đầu upload.<br>2. Đóng rồi mở lại trong thời gian upload.<br>3. Kiểm tra log cảm biến và hàng đợi. |
| Expected Result | Cạnh mở thứ hai vẫn được nhận; không bị chặn bởi HTTP; nếu quá tải phải ghi nhận lỗi rõ ràng. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_ALM_001 — Armed và bật còi

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_ALM_001 |
| Title | Armed và bật còi |
| Precondition | armed=true, buzzer_enabled=true; cửa đóng; module còi tương thích 3,3V. |
| Steps | 1. Mở cửa.<br>2. Quan sát còi, ảnh và metadata. |
| Expected Result | Còi bật; tạo ảnh/log với armed=true và buzzer=true; cảnh báo theo cấu hình. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_ALM_002 — Disarmed và mở cửa

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_ALM_002 |
| Title | Disarmed và mở cửa |
| Precondition | armed=false; đã chốt chính sách vẫn chụp ảnh khi Disarmed. |
| Steps | 1. Mở cửa.<br>2. Quan sát còi, log, ảnh và push. |
| Expected Result | Không hú còi, không gửi cảnh báo an ninh; ảnh/log được ghi theo chính sách đã chốt. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_ALM_003 — Armed nhưng tắt chức năng còi

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_ALM_003 |
| Title | Armed nhưng tắt chức năng còi |
| Precondition | armed=true, buzzer_enabled=false; cửa đóng. |
| Steps | 1. Mở cửa.<br>2. Theo dõi còi và bản ghi sự kiện. |
| Expected Result | Không hú; vẫn chụp ảnh và ghi event, cảnh báo theo notification_enabled. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_ALM_004 — Còi tự tắt theo timer

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_ALM_004 |
| Title | Còi tự tắt theo timer |
| Precondition | armed=true; buzzer_duration=30 giây. |
| Steps | 1. Mở cửa.<br>2. Đo thời gian còi bật.<br>3. Mở/đóng cửa hoặc quan sát log trong lúc còi hoạt động. |
| Expected Result | Còi tự tắt sau khoảng 30 giây theo dung sai đã chốt; xử lý thiết bị không bị chặn. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_ALM_005 — Disarm khi đang hú

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_ALM_005 |
| Title | Disarm khi đang hú |
| Precondition | Còi đang bật do sự kiện mở cửa; mạng hoạt động. |
| Steps | 1. Gửi lệnh Disarm từ App hoặc API staging.<br>2. Kiểm tra applied config và còi. |
| Expected Result | Còi tắt ngay khi firmware áp dụng cấu hình; phản hồi trạng thái DISARMED. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_ALM_006 — Khởi động không hú còi ngoài ý muốn

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_ALM_006 |
| Title | Khởi động không hú còi ngoài ý muốn |
| Precondition | Còi và SD đã đấu nối theo pinout; cửa đóng. |
| Steps | 1. Khởi động lại 5 lần.<br>2. Quan sát chân điều khiển và tiếng còi. |
| Expected Result | Còi mặc định tắt; không hú do boot; board khởi động ổn định. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_CAM_001 — Chụp JPEG thành công

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_CAM_001 |
| Title | Chụp JPEG thành công |
| Precondition | OV2640 gắn đúng; camera đã init; có đủ bộ nhớ. |
| Steps | 1. Mở cửa hoặc gửi lệnh test ảnh hợp lệ.<br>2. Lấy ảnh từ nơi lưu.<br>3. Mở ảnh bằng trình xem. |
| Expected Result | JPEG mở được, dung lượng lớn hơn 0, hình ảnh phản ánh cảnh thực tế. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_CAM_002 — Camera khởi tạo hoặc chụp lỗi

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_CAM_002 |
| Title | Camera khởi tạo hoặc chụp lỗi |
| Precondition | Môi trường test có cơ chế giả lập lỗi camera hoặc tháo camera khi tắt nguồn. |
| Steps | 1. Khởi động hoặc kích hoạt lỗi capture.<br>2. Mở cửa khi Armed.<br>3. Kiểm tra log và còi. |
| Expected Result | Ghi image_status=ERROR; không khai báo ảnh thành công; vẫn nhận sự kiện và điều khiển còi. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_CAM_003 — Chụp nhiều ảnh và giải phóng buffer

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_CAM_003 |
| Title | Chụp nhiều ảnh và giải phóng buffer |
| Precondition | Camera hoạt động; có log heap/PSRAM. |
| Steps | 1. Chụp 50 lần cách nhau đủ thời gian xử lý.<br>2. Theo dõi heap và lỗi camera.<br>3. Kiểm tra các JPEG. |
| Expected Result | Không treo, không rò rỉ bộ nhớ tăng liên tục; ảnh hợp lệ hoặc lỗi được ghi rõ. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_SD_001 — SD 1-bit hoạt động cùng GPIO

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SD_001 |
| Title | SD 1-bit hoạt động cùng GPIO |
| Precondition | microSD hợp lệ; camera, MC-38, còi đã nối. |
| Steps | 1. Khởi tạo SD 1-bit.<br>2. Ngắt Wi-Fi, mở cửa khi Armed.<br>3. Đọc JPEG/JSON trên thẻ và kiểm tra còi. |
| Expected Result | Ảnh và metadata đọc được; cảm biến/còi vẫn đúng, không xung đột GPIO12/13. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_SD_002 — Thẻ nhớ không có hoặc init thất bại

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SD_002 |
| Title | Thẻ nhớ không có hoặc init thất bại |
| Precondition | Cloud không khả dụng; tháo SD khi tắt nguồn. |
| Steps | 1. Khởi động không có thẻ.<br>2. Mở cửa khi Armed.<br>3. Kiểm tra log. |
| Expected Result | Báo lỗi SD; vẫn phát hiện và hú còi; không đánh dấu lưu Pending thành công. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_SD_003 — Thẻ nhớ đầy hoặc ghi thất bại

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SD_003 |
| Title | Thẻ nhớ đầy hoặc ghi thất bại |
| Precondition | SD test gần đầy; Cloud không khả dụng. |
| Steps | 1. Mở cửa để tạo ảnh vượt dung lượng còn lại.<br>2. Kiểm tra log, dữ liệu Pending trước đó.<br>3. Tiếp tục mở cửa. |
| Expected Result | Báo lỗi ghi; không tạo dấu ready cho bản ghi chưa hoàn chỉnh; không xóa Pending cũ âm thầm; giám sát vẫn chạy. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_SD_004 — Phục hồi file Pending ghi dở

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SD_004 |
| Title | Phục hồi file Pending ghi dở |
| Precondition | Có thẻ SD staging chứa JPG/JSON thiếu hoặc file tạm, chưa có dấu ready. |
| Steps | 1. Khởi động board.<br>2. Kiểm tra danh sách Pending.<br>3. Khôi phục mạng. |
| Expected Result | Không gửi bản ghi chưa hoàn chỉnh như event hợp lệ; log lỗi hoặc phục hồi theo quy tắc đã chốt. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_NET_001 — Kết nối Wi-Fi thành công

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_NET_001 |
| Title | Kết nối Wi-Fi thành công |
| Precondition | Wi-Fi 2,4 GHz và thông tin xác thực hợp lệ. |
| Steps | 1. Khởi động firmware.<br>2. Kiểm tra log IP và trạng thái.<br>3. Gọi API staging. |
| Expected Result | Thiết bị kết nối, có IP; truy cập Cloud khi endpoint hoạt động. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_NET_002 — Wi-Fi sai mật khẩu hoặc không có AP

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_NET_002 |
| Title | Wi-Fi sai mật khẩu hoặc không có AP |
| Precondition | Cấu hình Wi-Fi không hợp lệ; SD hoạt động. |
| Steps | 1. Khởi động.<br>2. Mở cửa trong lúc chờ kết nối.<br>3. Quan sát retry. |
| Expected Result | Không treo hoặc chờ vô hạn; chức năng cục bộ tiếp tục, retry có giới hạn/backoff. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_NET_003 — Mất Wi-Fi khi đang giám sát

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_NET_003 |
| Title | Mất Wi-Fi khi đang giám sát |
| Precondition | Thiết bị đang online; SD hoạt động. |
| Steps | 1. Tắt AP test.<br>2. Mở cửa khi Armed.<br>3. Kiểm tra còi, ảnh và thư mục Pending. |
| Expected Result | Chuyển offline; vẫn chụp và hú theo cấu hình; lưu ảnh/JSON trên SD, không báo đã gửi. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_NET_004 — Tự kết nối lại Wi-Fi

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_NET_004 |
| Title | Tự kết nối lại Wi-Fi |
| Precondition | Thiết bị offline do AP tắt; thông tin Wi-Fi vẫn đúng. |
| Steps | 1. Bật lại AP.<br>2. Theo dõi Serial Monitor.<br>3. Kiểm tra trạng thái online. |
| Expected Result | Kết nối tự động không cần reset; bắt đầu đồng bộ Pending theo quy tắc. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_CLOUD_001 — Firebase lưu ảnh và metadata thành công

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_CLOUD_001 |
| Title | Firebase lưu ảnh và metadata thành công |
| Precondition | Firebase staging, token thiết bị hợp lệ; Supabase và SD sẵn sàng. |
| Steps | 1. Mở cửa.<br>2. Kiểm tra ảnh Storage và log RTDB cùng ID.<br>3. Kiểm tra log fallback. |
| Expected Result | Cả ảnh và metadata được xác nhận; không gọi Supabase hoặc tạo Pending cho event đã thành công theo cloud-first. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_CLOUD_002 — Firebase lỗi tạm thời, Supabase thành công

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_CLOUD_002 |
| Title | Firebase lỗi tạm thời, Supabase thành công |
| Precondition | Firebase staging giả lập 503/timeout; Supabase hoạt động. |
| Steps | 1. Mở cửa.<br>2. Theo dõi thứ tự request.<br>3. Kiểm tra ảnh và log Supabase. |
| Expected Result | Thử Firebase trước, chuyển Supabase, dùng cùng event_id; không tạo Pending khi đã lưu đầy đủ. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_CLOUD_003 — Firebase upload ảnh OK nhưng metadata lỗi

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_CLOUD_003 |
| Title | Firebase upload ảnh OK nhưng metadata lỗi |
| Precondition | Firebase staging cho upload nhưng từ chối ghi metadata; Supabase hoạt động. |
| Steps | 1. Mở cửa.<br>2. Kiểm tra phản hồi hai bước.<br>3. Đối chiếu ID và nơi lưu cuối. |
| Expected Result | Không coi Firebase đã SYNCED chỉ vì ảnh upload thành công; fallback/retry cùng ID, App loại trùng nếu cần. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_CLOUD_004 — Cả Firebase và Supabase đều lỗi

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_CLOUD_004 |
| Title | Cả Firebase và Supabase đều lỗi |
| Precondition | Hai endpoint staging trả lỗi; Wi-Fi và SD hoạt động. |
| Steps | 1. Mở cửa.<br>2. Kiểm tra thứ tự API và file SD. |
| Expected Result | Firebase rồi Supabase thất bại; tạo Pending đủ JPEG, JSON và dấu ready; không báo SYNCED. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_CLOUD_005 — Xác thực bị từ chối

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_CLOUD_005 |
| Title | Xác thực bị từ chối |
| Precondition | Token test hết hạn/sai quyền; endpoint trả 401/403. |
| Steps | 1. Mở cửa.<br>2. Theo dõi log và retry.<br>3. Kiểm tra dữ liệu dự phòng. |
| Expected Result | Không retry vô hạn; ghi lỗi quyền; fallback hoặc lưu SD; không in token. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_CLOUD_006 — TLS không hợp lệ

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_CLOUD_006 |
| Title | TLS không hợp lệ |
| Precondition | Endpoint test có chứng chỉ không tin cậy; SD hoạt động. |
| Steps | 1. Gửi event tới endpoint test.<br>2. Theo dõi lỗi TLS và luồng dự phòng. |
| Expected Result | Không bỏ qua xác minh TLS; từ chối kết nối; dùng đường dự phòng hợp lệ. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_SYNC_001 — Đồng bộ Pending khi mạng trở lại

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SYNC_001 |
| Title | Đồng bộ Pending khi mạng trở lại |
| Precondition | Có ít nhất 3 event Pending hợp lệ; Cloud đã sẵn sàng. |
| Steps | 1. Khôi phục mạng.<br>2. Theo dõi lần lượt event_id.<br>3. Kiểm tra Cloud và thư mục Pending. |
| Expected Result | Mỗi event được lưu đầy đủ; chỉ xóa/chuyển Pending sau ACK thành công. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_SYNC_002 — Mất ACK sau khi Cloud đã lưu

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SYNC_002 |
| Title | Mất ACK sau khi Cloud đã lưu |
| Precondition | API staging lưu event nhưng mô phỏng mất phản hồi. |
| Steps | 1. Gửi event.<br>2. Cho firmware thử lại cùng ID.<br>3. Kiểm tra database và lịch sử/FCM. |
| Expected Result | Upsert không tạo bản ghi trùng trong cùng Cloud; App hợp nhất ID giữa hai Cloud; không phát lại FCM cho cùng event nếu backend hỗ trợ. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_SYNC_003 — Backoff khi Cloud tiếp tục lỗi

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SYNC_003 |
| Title | Backoff khi Cloud tiếp tục lỗi |
| Precondition | Pending hợp lệ; mạng có nhưng API trả 503/429. |
| Steps | 1. Bắt đầu retry.<br>2. Ghi thời gian các lần thử.<br>3. Mở cửa trong lúc chờ. |
| Expected Result | Khoảng chờ tăng theo cấu hình đề xuất 5/10/20/40/60 giây (có thể jitter); giám sát cửa tiếp tục. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_SYNC_004 — Khôi phục hàng đợi sau reboot

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SYNC_004 |
| Title | Khôi phục hàng đợi sau reboot |
| Precondition | Có Pending hoàn chỉnh trên SD; Cloud chưa khả dụng. |
| Steps | 1. Reset ESP32.<br>2. Kiểm tra hàng đợi phục hồi.<br>3. Bật Cloud và theo dõi đồng bộ. |
| Expected Result | Pending giữ nguyên qua reboot; gửi lại đúng ID, không mất dữ liệu đã ghi hoàn tất. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_EVT_001 — Event ID duy nhất sau reboot

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_EVT_001 |
| Title | Event ID duy nhất sau reboot |
| Precondition | Firmware có cơ chế UUID hoặc bộ đếm bền vững. |
| Steps | 1. Tạo 5 sự kiện.<br>2. Reset board, tạo thêm 5.<br>3. So sánh ID. |
| Expected Result | 10 ID khác nhau; metadata gắn đúng ảnh. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_EVT_002 — Đồng bộ NTP và thời gian sự kiện

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_EVT_002 |
| Title | Đồng bộ NTP và thời gian sự kiện |
| Precondition | Wi-Fi/ NTP sẵn sàng; có đồng hồ tham chiếu. |
| Steps | 1. Chờ NTP đồng bộ.<br>2. Mở cửa.<br>3. So sánh timestamp và thời điểm thực tế. |
| Expected Result | time_valid=true; thời gian UTC hợp lệ, App hiển thị đúng múi giờ; sai lệch được đo. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_EVT_003 — Chưa đồng bộ NTP sau khởi động

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_EVT_003 |
| Title | Chưa đồng bộ NTP sau khởi động |
| Precondition | Khởi động offline, chưa có thời gian hợp lệ. |
| Steps | 1. Mở cửa.<br>2. Đọc metadata Pending.<br>3. Khôi phục mạng và kiểm tra timestamp. |
| Expected Result | timestamp=null, time_valid=false, có boot_id/uptime_ms; received_at nếu có là trường riêng, không giả thời gian xảy ra. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_CFG_001 — Đổi Arm/Disarm từ xa

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_CFG_001 |
| Title | Đổi Arm/Disarm từ xa |
| Precondition | App/API staging hoạt động; thiết bị online. |
| Steps | 1. Gửi cấu hình Armed phiên bản mới.<br>2. Kiểm tra applied config/version.<br>3. Gửi Disarmed và mở cửa. |
| Expected Result | Thiết bị áp dụng đúng phiên bản, phản hồi trạng thái thực tế; còi theo chế độ mới. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_CFG_002 — Cấu hình không hợp lệ hoặc phiên bản cũ

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_CFG_002 |
| Title | Cấu hình không hợp lệ hoặc phiên bản cũ |
| Precondition | Có cấu hình hợp lệ lưu trên board; API test. |
| Steps | 1. Gửi buzzer_duration âm, sai kiểu hoặc version cũ.<br>2. Kiểm tra trạng thái đang áp dụng. |
| Expected Result | Từ chối cấu hình sai/cũ, giữ cấu hình hợp lệ gần nhất; có log lỗi. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_CFG_003 — Khôi phục cấu hình khi offline sau reboot

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_CFG_003 |
| Title | Khôi phục cấu hình khi offline sau reboot |
| Precondition | Đã lưu cấu hình hợp lệ vào NVS; Wi-Fi tắt. |
| Steps | 1. Reset board.<br>2. Mở cửa.<br>3. Kiểm tra config và còi. |
| Expected Result | Khôi phục cấu hình hợp lệ gần nhất; không tự đổi Armed/Disarmed do mất mạng. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_CMD_001 — Lệnh test còi và test ảnh hợp lệ

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_CMD_001 |
| Title | Lệnh test còi và test ảnh hợp lệ |
| Precondition | API staging; command_id mới, chưa hết hạn; thiết bị online. |
| Steps | 1. Gửi TEST_BUZZER và TEST_CAPTURE lần lượt.<br>2. Kiểm tra còi, JPEG và ACK từng lệnh. |
| Expected Result | Mỗi lệnh hợp lệ thực hiện một lần, ACK đúng kết quả; không nhầm event mở cửa. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_CMD_002 — Lệnh trùng hoặc hết hạn

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_CMD_002 |
| Title | Lệnh trùng hoặc hết hạn |
| Precondition | Đã chạy một command_id; có đồng hồ hợp lệ. |
| Steps | 1. Gửi lại cùng ID.<br>2. Gửi lệnh mới đã hết hạn.<br>3. Kiểm tra log và ACK. |
| Expected Result | Không thực hiện lại lệnh trùng; lệnh hết hạn bị từ chối; không tạo ảnh/còi ngoài ý muốn. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: Cloud/SW/QC.

### TC_APP_001 — Heartbeat và trạng thái thiết bị

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_APP_001 |
| Title | Heartbeat và trạng thái thiết bị |
| Precondition | API/App staging đã tích hợp; firmware online. |
| Steps | 1. Quan sát heartbeat và trạng thái cửa.<br>2. Ngắt Wi-Fi, chờ ngưỡng offline đã thống nhất.<br>3. Khôi phục Wi-Fi. |
| Expected Result | Heartbeat có trạng thái, applied config và pending_count; App xác định offline/online theo lần liên lạc cuối. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: App/Cloud/QC.

### TC_APP_002 — Push cảnh báo đúng cấu hình

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_APP_002 |
| Title | Push cảnh báo đúng cấu hình |
| Precondition | Firebase/FCM backend và App test hoạt động; Armed; bật thông báo. |
| Steps | 1. Mở cửa.<br>2. Kiểm tra thông báo và ID sự kiện.<br>3. Tắt notification_enabled rồi thử lại. |
| Expected Result | Lần đầu nhận push liên kết đúng event; lần sau không push, ảnh/log vẫn ghi; không dùng khóa quản trị trên thiết bị. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: App/Cloud/QC.

### TC_PWR_001 — Ngắt adapter, UPS duy trì thiết bị

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_PWR_001 |
| Title | Ngắt adapter, UPS duy trì thiết bị |
| Precondition | UPS, pin bảo vệ và nguồn đã được nhóm phần cứng xác nhận an toàn. |
| Steps | 1. Ngắt nguồn adapter (không tháo dây pin).<br>2. Mở cửa khi đang dùng UPS.<br>3. Cấp nguồn lại, kiểm tra log/reset. |
| Expected Result | Nếu UPS đủ tải, thiết bị tiếp tục giám sát, không reset ngoài ý muốn; ghi thời gian thực tế và trạng thái mạng. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_PERF_001 — Đo độ trễ phát hiện và cảnh báo

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_PERF_001 |
| Title | Đo độ trễ phát hiện và cảnh báo |
| Precondition | Có đồng hồ tham chiếu, Serial log, Cloud/App test; mạng ổn định. |
| Steps | 1. Mở cửa 20 lần hợp lệ.<br>2. Ghi t0–t4 theo mục 13.2 tài liệu.<br>3. Tính trung vị và lớn nhất. |
| Expected Result | Có số liệu thực đo; phát hiện hướng tới ≤2 giây theo mục tiêu; báo cáo độ trễ chụp/upload/push riêng, không tự đánh giá PASS nếu SLA chưa chốt. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_PERF_002 — Hàng đợi đầy khi nhiều sự kiện

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_PERF_002 |
| Title | Hàng đợi đầy khi nhiều sự kiện |
| Precondition | Queue hữu hạn; Cloud staging chậm; SD hoạt động. |
| Steps | 1. Tạo nhiều cạnh mở hợp lệ đến khi queue đầy.<br>2. Theo dõi còi, log, heap và Pending.<br>3. Cho mạng bình thường trở lại. |
| Expected Result | Không treo; ưu tiên cảnh báo tại chỗ; thử lưu SD và ghi bộ đếm lỗi nếu không lưu được; xử lý backlog có giới hạn. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: HW/QC.

### TC_SEC_001 — Bảo vệ bí mật và dữ liệu ảnh

| Trường gốc | Nội dung nguyên văn |
|---|---|
| TC-ID | TC_SEC_001 |
| Title | Bảo vệ bí mật và dữ liệu ảnh |
| Precondition | Có mã nguồn firmware, repository test và bucket private staging. |
| Steps | 1. Kiểm tra .gitignore và source.<br>2. Kiểm tra Serial log khi lỗi auth.<br>3. Thử truy cập ảnh bằng tài khoản test không có quyền. |
| Expected Result | Không commit/in mật khẩu, token hay service_role/service account; ảnh bị từ chối với tài khoản không có quyền. |
| Actual |  |
| Status | NOT RUN |

Nhóm thực hiện đề xuất: SW/Cloud/App/QC.


# PHỤ LỤC E. MẪU GHI NHẬN KẾT QUẢ THỰC HÀNH

Ghi một phiếu cho mỗi bài HW mục 4.6 và mỗi nhóm API/App; giữ log thô ở kho bằng chứng do nhóm quản lý. Không điền PASS từ báo cáo này.

| ID/bài | Nhóm và người thực hiện | Ngày/thiết bị/môi trường | Expected | Actual | Status | Log/ảnh/hash/record | Defect liên quan |
|---|---|---|---|---|---|---|---|
| HW-____ |  |  |  |  | NOT RUN |  |  |
| CLOUD-____ |  |  |  |  | NOT RUN |  |  |
| APP-____ |  |  |  |  | NOT RUN |  |  |

# PHỤ LỤC F. TÀI LIỆU NGUỒN VÀ THÔNG TIN CHƯA CÓ

**Nguồn chính đã đối chiếu:** `START_HERE.md`; `01_Source_Code` (README, `platformio.ini`, `include/config.h`, `include/secrets.example.h`, `src`, `test`, `tools`); `02_Firmware/FIRMWARE_INFO.md`; `03_Hardware_Guide`; `04_Cloud_App_Guide`; `05_Test_Cases` và Excel; `06_QC_Bug_Report`; `07_Technical_Documents` gồm tài liệu thiết kế phần mềm docx, slide kế hoạch, requirements, architecture, decisions, risk và traceability; `08_Test_Evidence`; `09_Handover`. `docs/reports/PROMPT14_FINAL_SOFTWARE_HANDOVER.md` ở workspace là báo cáo tạo gói; số liệu được đối chiếu với snapshot đóng gói.

**Thông tin chưa có:** log board/ảnh/điện áp thực, kết quả GPIO12/13/SD/PSRAM/UPS, Cloud staging contract và 28 mục ở Phụ lục C, dữ liệu DoorGuard/FCM thật, biên bản 49 TC, tài liệu triển khai Cloud/App riêng `SnapDoor_IoT_Bao_Cao_Trien_Khai_Cloud_App.docx` và mẫu Bug Report đích danh `Bug_Report(5).xlsx`. Bản Bug Report trong gói sử dụng mẫu trống khác như mục 8.3. Những thiếu hụt này không được điền bằng giả định.

Các chỉ dẫn đường D: trong `CLAUDE.md` của snapshot là lịch sử; mở thư mục chứa `platformio.ini` trên máy nhận. Không lấy tài liệu hoặc source Live Camera V1.1 làm chức năng V1.0.
