# BÁO CÁO PROMPT 05 — Wi-Fi, NTP & HTTPS

Ngày 03/12/2026. Workspace: `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`. Phạm vi người dùng cho phép: mã nguồn, build, Native Test, Mock Integration Test. Không nạp board, dùng Cloud thật, commit/push, sửa tài liệu gốc hoặc `CLAUDE.md`. Giữ nguyên thay đổi chưa commit của PRE-01/Prompt 02–04.

## 1. File thay đổi và chức năng

| File | Nội dung |
|---|---|
| `src/network/NetworkPolicy.{h,cpp}` | State machine Wi-Fi, NTP validity, backoff/jitter, phân loại HTTP/retry và validate host/path/token. |
| `src/network/WiFiManager.{h,cpp}` | Adapter Wi-Fi Station, kiểm tra IP, reconnect trong network task. |
| `src/network/TimeService.{h,cpp}` | NTP UTC bất đồng bộ, anchor UTC+uptime, snapshot timestamp cho event. |
| `src/network/HttpsTransport.{h,cpp}` | HTTP GET/POST/PUT dùng chung, JSON/JPEG, response bounded, fake wire injection. |
| `src/network/TlsWire.{h,cpp}` | WiFiClientSecure với CA, SNI/hostname, timeout, đóng socket. |
| `src/network/NetworkRuntime.{h,cpp}` | FreeRTOS network task sở hữu Wi-Fi/NTP/TLS, không làm việc mạng trong control loop. |
| `src/services/EventPipeline.{h,cpp}` | Event nhận snapshot UTC hợp lệ; trước NTP vẫn `time_valid=false`, timestamp rỗng/null. |
| `src/services/EventRuntime.{h,cpp}` | Đổi counters đọc xuyên task từ `volatile` sang `std::atomic`. |
| `src/main.cpp`, `include/config.h`, `platformio.ini` | Nối network task và TimeService, cấu hình P-022…P-024, native build pure logic. |
| `test/test_native_network/test_main.cpp` | 14 test mới cho Wi-Fi, thời gian, fake HTTP wire, JSON/JPEG, lỗi và quyền sở hữu socket. |
| `AGENTS.md`, `docs/DECISIONS.md`, `docs/RISK_REGISTER.md`, `docs/IMPLEMENTATION_STATUS.md`, `scripts/gen_traceability.py`, `docs/REQUIREMENTS_TRACEABILITY.md` | Quy tắc, thông số PROVISIONAL, rủi ro và bằng chứng mới. |
| `artifacts/build_logs/build_09_prompt05.log`, `build_09_hw_test_profile.log`, `artifacts/test_logs/native_prompt05.log`, `mock_cloud_prompt05.log` | Log lệnh thực chạy. |

Không thay đổi GPIO, Sensor, Buzzer, Camera, SDStorage hoặc chính sách failover Firebase → Supabase → microSD. `include/secrets.h` không tồn tại tại thời điểm build; `.gitignore` loại file này khỏi Git. `secrets.example.h` giữ nguyên làm mẫu. Không có SSID/password/token/CA thật trong mã nguồn hoặc log mới.

## 2. WiFiManager: trạng thái và reconnect

```mermaid
stateDiagram-v2
  [*] --> Unconfigured: thiếu secrets.h hoặc SSID hợp lệ
  [*] --> WaitingRetry: có credentials
  WaitingRetry --> Connecting: hết thời gian chờ
  Connecting --> Connected: Wi-Fi có IP
  Connecting --> WaitingRetry: timeout 10 s
  Connected --> Lost: mất IP/link
  Lost --> WaitingRetry: lên lịch retry
  WaitingRetry --> Connected: radio đã có IP
```

Chỉ NetworkRuntime task gọi WiFiManager. `WiFi.mode(WIFI_STA)`; ESP32-CAM hỗ trợ 2,4 GHz, chưa kiểm tra AP thật. SSID/password chỉ lấy từ `include/secrets.h` cục bộ nếu có và khác placeholder; không có thì `Unconfigured`, không retry. Wi-Fi `Connected` chỉ có nghĩa link và IP, **không** khẳng định Internet/Cloud. Sau timeout hoặc mất IP, backoff theo P-003: base 5/10/20/40/60 s, jitter 0–25% base nhưng tổng không quá 60 s, đo bằng `millis()` unsigned để chịu rollover. Mỗi trạng thái đổi ghi counters attempts/losses/retries/timeouts, không ghi credentials. Không có vòng chờ vô hạn trong control loop; network task chạy tick 100 ms (P-024).

## 3. NTP, time_valid và EventRecord

`configTime(0,0,"pool.ntp.org")` khởi động SNTP UTC trong network task; chỉ khi `sntp_get_sync_status()==COMPLETED` và epoch đạt min 2024-01-01 mới đặt anchor hợp lệ. Timeout 10 s, retry sau 5 s; resync sau 6 h, holdover tối đa 24 h. Hết holdover thì trạng thái bị vô hiệu vĩnh viễn cho đến lần sync mới, kể cả sau `millis()` rollover. Khi hệ thống lệch anchor >120 s, trạng thái thời gian bị vô hiệu và cần sync lại. NTP mới lùi >2 s so với dự đoán được đếm là rollback, sau đó dùng anchor NTP mới cho **sự kiện mới**. Các giới hạn là P-023 PROVISIONAL.

Control loop lấy snapshot `EventTime` qua critical section ngắn, format UTC `YYYY-MM-DDTHH:MM:SSZ` ngoài khóa và đưa vào EventManager trước khi queue copy. Sự kiện trước NTP giữ `event_id`, `boot_id`, uptime và `time_valid=false`; adapter Prompt 06 phải serialize `timestamp_utc` rỗng thành JSON `null`. Sự kiện cũ không được viết lại theo giờ NTP hay giờ upload. Debounce, còi và retry tiếp tục dùng uptime, không dùng UTC có thể nhảy.

## 4. HTTPS Client và bảo mật TLS

`HttpsTransport` dùng `IHttpWire` để tiêm lỗi trong native test; production wire là `TlsWire`/WiFiClientSecure, **chỉ port 443**. Caller cung cấp host/path, CA PEM và bearer token từ cấu hình tin cậy tương lai; module kiểm host/path/token tránh header injection, từ chối thiếu CA hoặc `time_valid=false`, không nhận URL HTTP/plaintext và không tự theo redirect. `TlsWire` gọi `setCACert`, truyền hostname cho SNI và kiểm chứng tên chứng chỉ; bản framework hiện có dùng `MBEDTLS_SSL_VERIFY_REQUIRED` và `mbedtls_ssl_set_hostname`. Không dùng `setInsecure()`; không log Authorization header hoặc body.

GET/POST/PUT hỗ trợ JSON và JPEG binary, Content-Type/Length, write kiểm số byte; response status/header/body bounded (header 1024 B, body 4096 B), Content-Length/chunked/connection-close, JSON object validation với response 2xx. Socket đóng bằng RAII trên mọi đường sau khi bắt đầu kết nối. 2xx luôn là `AckUnverified`: adapter Prompt 06–07 phải xác minh đúng event_id và commit cả metadata/ảnh mới được xem `SYNCED`. `Retry-After` dạng số giây 0–60 được đọc; HTTP-date chưa được dùng. Không retry tự động 400/401/403, và transport chưa quyết định failover nghiệp vụ.

Giới hạn quan trọng: tổng budget 20 s được kiểm trong parser và vòng write; DNS, TLS handshake và một lệnh socket write riêng có thể vượt budget do hành vi blocking của framework. Chỉ network worker được phép gọi; cần đo trên board. WiFiClientSecure có thể gộp hostname mismatch với chuỗi CA lỗi thành `InvalidCertificate`; `HostnameMismatch` là loại lỗi trong contract nhưng chưa được phân biệt đáng tin cậy ở adapter phần cứng. Chưa có endpoint/token/CA chính thức, vì vậy **không có HTTPS request production nào được gửi ở Prompt 05**. Module request được compiler biên dịch và native test chạy, nhưng `nm` trên `firmware.elf` cho thấy linker chưa giữ `HttpsTransport::request` vì chưa có Cloud adapter gọi nó; số Flash hiện tại chưa bao gồm toàn bộ request path.

## 5. Kiến trúc task và ownership

```mermaid
flowchart LR
  Loop[Control loop: Sensor/Alarm/EventManager] -->|snapshot UTC ngắn| Time[TimeService anchor]
  Loop -->|EventRecord byte copy| Queue[Queue 8]
  Queue --> Capture[Capture Worker: Camera/SD]
  Net[NetworkRuntime task: Wi-Fi/NTP/HTTPS] --> Time
  Capture -->|chưa có Cloud consumer| Degraded[NoConsumer; không capture/lưu giả]
  Net -. Prompt 06 adapter .-> Capture
```

NetworkRuntime sở hữu WiFiManager, TlsWire/HttpsTransport và NTP updates; không có HTTP call trong ISR/control loop. TimeService chia sẻ anchor qua ESP32 critical section ngắn; EventRuntime counters đọc xuyên task dùng atomic 32 bit thay cho volatile. CameraFrame vẫn thuộc Capture Worker; transport chưa nhận framebuffer vì không có Cloud consumer. Khi nối Prompt 06, consumer đồng bộ phải giới hạn thời gian handoff và không giữ tham chiếu frame sau return. Queue đầy/consumer vắng vẫn giữ còi tại chỗ, tăng thống kê và ghi nhận mất event có thể xảy ra; O-003 Durable Outbox vẫn OPEN.

## 6. Phân loại lỗi HTTP

| Nhóm | Các mã/lỗi | Hướng xử lý chuẩn bị |
|---|---|---|
| Connectivity transient | Wi-Fi unavailable, DNS, connect/read/write timeout, interrupted, partial write | Retry hữu hạn ở tầng tương lai, không block control loop. |
| TLS/config | thiếu CA, time invalid, TLS failure, invalid certificate/hostname mismatch | Không bypass TLS; sửa thời gian/CA/host. |
| Authentication | HTTP 401/403 | Không retry nóng khi token/quyền chưa đổi. |
| Business/schema | HTTP 400/404/409/413, invalid response, response quá lớn | Ghi lỗi và kiểm hợp đồng/kích thước. |
| Transient server | HTTP 408/429/5xx | Backoff; 429 đọc `Retry-After` số giây hợp lệ. |
| Success transport | HTTP 2xx | `AckUnverified`, **chưa phải** event được lưu bền. |
| Redirect | HTTP 3xx | Không tự theo; không chuyển token sang host khác. |

## 7. Build, Native, Mock và tài nguyên

| Lệnh | Kết quả thực | Log |
|---|---|---|
| `pio run -e esp32cam` | SUCCESS, exit 0; firmware.bin tạo, không upload | `artifacts/build_logs/build_09_prompt05.log` |
| `pio run -e esp32cam_hw_test` | SUCCESS, exit 0; chỉ build | `artifacts/build_logs/build_09_hw_test_profile.log` |
| `pio test -e native` | **66/66 PASSED**: 52 hồi quy + 14 mới | `artifacts/test_logs/native_prompt05.log` |
| `python -I -m unittest discover -s tools/mock_cloud/tests -v` | **27/27 OK**, hồi quy mock server cũ | `artifacts/test_logs/mock_cloud_prompt05.log` |
| `python -I scripts/gen_traceability.py` | 49 TC / 15 FR, 49 NOT RUN | `docs/REQUIREMENTS_TRACEABILITY.md` |

14 native test mới dùng fake radio/time/wire để kiểm state, timeout, reconnect, jitter, rollover, NTP validity/rollback, event timestamp, JSON POST, JPEG PUT, binary/partial write, DNS/TLS/CA guard, HTTP 429/redirect/401, response quá lớn/sai JSON/chunked, total budget và đóng connection. Đây là kiểm thử **logic/transport với fake wire**, không phải HTTPS ESP32. Bộ Python Mock Cloud 27 test độc lập vẫn đạt; chưa tích hợp firmware hoặc HttpsTransport với mock server qua TLS thật.

| Profile | Prompt 04 | Prompt 05 | Chênh lệch |
|---|---:|---:|---:|
| Production RAM build | 27.844 B | 53.200 B | +25.356 B |
| Production Flash build | 469.213 B | 1.083.645 B | +614.432 B |
| HW profile RAM build | 28.116 B | 53.472 B | +25.356 B |
| HW profile Flash build | 473.689 B | 1.088.305 B | +614.616 B |

`firmware.bin`: production 1.090.224 B, HW profile 1.094.880 B. Cấu hình task: Capture 8192 B, Network 8192 B, queue 8, response 4096 B, JPEG in-flight 1/trần 512 KiB. Heap runtime gồm TLS/socket buffers, JSON parser, Wi-Fi, FreeRTOS task/queue và camera/SD; build RAM không đại diện đỉnh sử dụng. Đường `HttpsTransport::request` chưa được linker giữ nên Flash còn tăng khi Prompt 06 gọi thật. Free Heap, minimum free heap, PSRAM, TLS allocation, stack high-water, task timing và reconnect thực tế: **NOT VERIFIED**.

## 8. Lỗi xử lý, rủi ro và nghiệm thu

Build đầu phát hiện `ClockEstimate` khởi tạo theo cú pháp C++17 không tương thích compiler ESP32 C++11; đã sửa và build lại. Đã sửa counters `volatile` thành atomic, giới hạn timeout TCP/TLS riêng trước khi đặt response timeout, ngăn NTP invalid khiến retry liên tục, và ngăn holdover hết hạn hợp lệ trở lại sau `millis()` rollover. Native/mock regression và hai build cuối đều đạt. Không có lỗi phần cứng/Cloud thật được xác nhận.

Rủi ro còn lại: R-35 (không có consumer, event có thể mất), R-36 (ID sau xóa/restore NVS), R-37 (runtime scheduling/stack), R-38 (DNS/TLS/socket blocking), R-39 (CA/host/credentials và phân biệt lỗi chứng chỉ), R-40 (UTC drift/rollback). Các test HW/Cloud BLOCKED: AP sai mật khẩu/mất/sống lại, NTP offline/rollback, chứng chỉ sai hostname/CA, DNS/handshake stall, tốc độ truyền JPEG, leak/heap/stack/watchdog dưới tải, SD cùng camera/GPIO, Firebase/Supabase ACK và Pending recovery.

**49/49 Test Case nghiệm thu vẫn NOT RUN**, gồm TC_NET_001–004, TC_EVT_003, TC_CLOUD_006, TC_SEC_001. Bằng chứng NATIVE/MOCK chỉ phủ logic từng phần; Expected Result trong Excel gốc không đổi. P-004, O-001, O-003, P-018, D-016, P-019…P-024 và mọi mục OPEN/PROVISIONAL khác vẫn chưa được nhóm phê duyệt.

## 9. Gate Prompt 05 và điều kiện sang Prompt 06

Gate **mã nguồn + BUILD/NATIVE/MOCK của Prompt 05 đạt** với giới hạn rõ trên; dừng tại gate Prompt 05. Để nối Firebase/Supabase ở Prompt 06 cần người dùng cho phép mốc mới và nhóm Cloud/App cung cấp endpoint/host, CA trust anchor, auth/token và schema/ACK chính thức. Nếu các thông tin đó chưa có, vẫn có thể phát triển adapter theo contract nháp nhưng không thể kết luận Cloud production hay nghiệm thu TC. Không bật Durable Outbox, không giả Cloud failure để ép SD, không coi 2xx là `SYNCED`.
