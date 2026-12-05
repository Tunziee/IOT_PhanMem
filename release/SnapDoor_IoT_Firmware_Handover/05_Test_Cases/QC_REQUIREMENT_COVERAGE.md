# Prompt 12 — Requirement coverage

Đối chiếu trực tiếp 15 FR/9 NFR trong `docs/requirements/REQUIREMENTS.md` với source, 49 TC Excel và log QC. Bản bảy cột nguyên văn từng TC ở `QC_49_TC_RESULTS.md`: **49 ID duy nhất, 49 NOT RUN nghiệm thu**. Có mapping không đồng nghĩa PASS. Ký hiệu B/N/M = build/native/mock; HW/CLOUD/APP = bằng chứng còn thiếu.

## 15 functional requirements

| FR / chức năng | Triển khai thực tế và file | TC liên quan | Bao phủ QC / bằng chứng | Khoảng thiếu, rủi ro và điều kiện nghiệm thu |
|---|---|---|---|---|
| FR01 đọc cửa | `DoorSensor`, `DoorSensorCore`, `main.cpp` GPIO13/ISR/FSM | SEN_001/002 | B/N: `native_all.log`; source | Mức MC-38, trạng thái boot và SD D3 trên board; HW đúng OPEN/CLOSED. |
| FR02 chống nhiễu | `DoorSensorCore`, `EventPipeline`, `EventRuntime` | SEN_002–007 | B/N: debounce/hold/reopen/queue | 49/50/51 ms và cạnh lúc upload trên GPIO/FreeRTOS; HW đúng một event/lần mở. |
| FR03 chụp ảnh | `Camera`, `CameraFrame`, `CaptureWorker`, `EventRuntime` | CAM_001–003 | B/N: validation/ownership | 50 ảnh thật, PSRAM và camera failure; HW JPEG đúng hoặc metadata ERROR. |
| FR04 còi | `Buzzer`, `BuzzerTimer`, `AlarmPolicy`, `main.cpp` | ALM_001–006 | B/N: policy/timer; GPIO12 khóa | GPIO12 strap/driver/active level, thời gian/dung sai và Disarmed; HW chỉ hú khi được phép. |
| FR05 Wi-Fi | `WiFiManager`, `NetworkPolicy`, `NetworkRuntime` | NET_001–004 | B/N: fake reconnect/backoff | Thiếu Wi-Fi credential/AP; HW reconnect không chặn cảm biến. |
| FR06 Arm/Disarm | `ConfigManager`, `NvsConfigStore`, `NetworkRuntime`, `main.cpp` | CFG_001/003, ALM_002/005 | B/N/M: config/remote draft | Cloud ID/provisioning, NVS/board/App; applied đúng và không tự đổi khi offline. P-004 OPEN. |
| FR07 Firebase | `FirebaseService`, `CloudAdapter`, `HttpsTransport` | CLOUD_001/003/005/006 | B/N/M: adapter mock/ACK | Không caller `configureCloud`, ingress/token/CA/staging; ảnh+metadata ACK thật cùng ID. |
| FR08 Supabase | `SupabaseService`, `SyncManager` | CLOUD_002–004 | B/N/M: failover mock | Ingress thứ hai độc lập, Cloud thật; chỉ fallback sau Firebase fail, cùng event ID. |
| FR09 microSD | `SDStorage`, `PendingStore`, `SDPendingRepository` | SD_001–004, NET_003, CLOUD_004 | B/N/M: fake FS, QC 19 case | SD_MMC 1-bit/full/partial write/reset thật; JPEG/JSON/ready bền. |
| FR10 đồng bộ | `SyncManager`, `PendingStore` | SYNC_001–004, NET_004 | B/N/M: replay/backoff/ACK, QC 19 | Cloud/SD thật, dedup/FCM, FAT power loss; không xóa Pending trước ACK. P09-DEF-01 chỉ PASS NATIVE. |
| FR11 nhật ký | `EventPipeline`, `EventRuntime`, `TimeService` | EVT_001–003, CAM_002, SEN_006 | B/N: ID/time fake | NVS/NTP/ảnh/log board và App timezone; event ID bền, timestamp null khi invalid. |
| FR12 test từ xa | `RemoteControl`, `NvsCommandLedger`, `NetworkRuntime`, `main.cpp`, `EventRuntime` | CMD_001/002 | B/N/M: parse/ledger/deadline, QC 19 | GPIO12/camera/FreeRTOS/NVS/Cloud quyền; một side effect và ACK thật. P09-DEF-02 PASS NATIVE, O-007 OPEN. |
| FR13 cấu hình | `ConfigManager`, `AlarmPolicy`, `RemoteControl` | CFG_001/002, ALM_003/004, APP_002 | B/N/M: version/range/intent | Authority hai Cloud/App/FCM và hardware; last-known-good/applied đúng. |
| FR14 heartbeat | `RemoteControlClient`, `NetworkRuntime` | APP_001 | B/N/M: payload/ACK mock; phủ mỏng 1 TC | Backend `last_seen` và App offline/online theo ngưỡng đã chốt; CLOUD/APP. |
| FR15 khôi phục | `NvsConfigStore`, `NvsCommandLedger`, `PendingStore`, `SDStorage` | CFG_003, SYNC_004, SD_004 | B/N: fake reboot/ACK | Power loss/SD/NVS thật, retention; không mất Pending đã hoàn tất. |

## 9 non-functional requirements

| NFR | Bằng chứng thành phần | Khoảng thiếu / điều kiện nghiệm thu |
|---|---|---|
| NFR01 phản hồi ≤2 s mục tiêu | Source control loop, NATIVE FSM | TC_PERF_001: 20 lần t0–t4 thật, median/max; chưa đo. |
| NFR02 không chặn sensor | ISR chỉ tăng counter; queue send zero-wait, camera/network worker | TC_SEN_007/ALM_004/NET_002: FreeRTOS timing, `portMAX_DELAY`/DNS/TLS stall chưa đo. |
| NFR03 tài nguyên hữu hạn | Queue 8, remote 1, finite response 4096; BUILD RAM tĩnh | TC_PERF_002: heap/stack/PSRAM/high-water/leak và stress board chưa đo. |
| NFR04 chịu lỗi mạng | NATIVE/MOCK offline→Pending | TC_NET_003/CLOUD_004: AP/Cloud/SD thật chưa thử. |
| NFR05 log event/status/lỗi | Source fields, Serial printf | TC_EVT_001–003: log và thời gian board/Cloud chưa đối chiếu. |
| NFR06 TLS/quyền tối thiểu/ảnh private | Source CA/time/host guard, mock 401/403/TLS | TC_CLOUD_005/006/SEC_001: TLS ESP32, ACL/bucket/token rotation chưa kiểm. |
| NFR07 không cam kết tuyệt đối | Tài liệu nêu power-loss window | TC_PWR_001: UPS/nguồn và mất dữ liệu thực chưa đo. |
| NFR08 t0–t4 median/max | Checklist có định nghĩa | TC_PERF_001 chưa chạy 20 lần; không có số đo. |
| NFR09 không lộ secret/ảnh | `secrets.h` vắng, ignored; grep không có `setInsecure()` trong production | TC_SEC_001: Serial thật, bucket/App permission và quét secret đầy đủ chưa chứng minh. |

## 49 test case và xung đột yêu cầu

Bản QC riêng `QC_49_TC_RESULTS.md` giữ đúng 7 cột, 5 cột đầu của từng TC lấy trực tiếp Excel; Actual rỗng, Status `NOT RUN`. Theo nhóm: ENV 1, SEN 7, ALM 6, CAM 3, SD 4, NET 4, CLOUD 6, SYNC 4, EVT 3, CFG 3, CMD 2, APP 2, PWR 1, PERF 2, SEC 1. Bằng chứng thành phần không đủ Precondition/Steps gốc. Các TC gần nhất với retest: SD_004, SYNC_001/002/004, CMD_001/002; riêng EVT_002, PWR_001, PERF_001 chưa có test thành phần trực tiếp.

Requirement conflicts vẫn OPEN/PROVISIONAL trong `docs/requirements/SOURCE_CONFLICTS.md`: D1 REST/MQTT, D2 Supabase/ImgBB, D3 private/public ảnh, D7 Wi-Fi luôn bật, D15 chụp khi Disarmed, D19 Durable Outbox, D20 ngưỡng offline, D21 dung sai còi, D22 debounce resolution. Không đổi Expected Result. Nghiệm thu cần nhóm chốt các mục ảnh hưởng TC trước khi chấm PASS.
