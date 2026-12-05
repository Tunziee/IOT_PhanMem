# Prompt 09 — Checklist HW, Cloud và End-to-End (chưa thực hiện)

Thứ tự thực thi khi có phê duyệt và đủ ESP32-CAM/linh kiện/Cloud/App. Mỗi hàng **NOT RUN**. Ghi ngày, người chạy, firmware SHA/build log, cấu hình (không ghi secret), ảnh/log/ID, Actual và PASS/FAIL vào bản kết quả riêng. Dùng ảnh cảnh test không có người thật nếu chưa được phép. Tắt nguồn trước khi tháo/lắp camera hoặc thẻ; nhóm phần cứng xác nhận GPIO12/13/nguồn/UPS trước khi kích hoạt.

| # | Kịch bản và TC | Công cụ đo | Dữ liệu/bằng chứng cần thu |
|---:|---|---|---|
| 1 | Build, upload, boot, reset 5 lần — TC_ENV_001, TC_ALM_006 | PlatformIO, USB-UART, Serial 115200, đồng hồ/logic analyzer GPIO12 | Lệnh, exit code, firmware hash, log reset reason/boot, dạng sóng GPIO12, không boot-loop |
| 2 | MC-38 đóng/mở, boot open/closed — TC_SEN_001/002 | Đồng hồ mức 3.3V, logic analyzer, Serial | Mức GPIO13, ISR count, thời điểm cạnh, trạng thái và event_id |
| 3 | Nhiễu 20 ms ×10, biên 49/50/51 ms, giữ mở 60 s, 10 lần mở — TC_SEN_003–006 | Pulse generator 3.3V, logic analyzer, Serial | Cạnh vào, timestamp FSM, số event hợp lệ/trùng, trạng thái cuối |
| 4 | Cạnh thứ hai trong lúc upload chậm — TC_SEN_007, TC_PERF_002 | AP/staging có delay, logic analyzer, Serial | Hai edge, hai ID/queue high-water/reject counter, báo động cục bộ |
| 5 | Còi Armed/Disabled/Disarmed, timer/retrigger — TC_ALM_001–005 | Driver còi đã xác minh, logic analyzer, đồng hồ đo áp/dòng, Serial | Mức GPIO12 boot/active, thời gian hú, phản hồi khi config đổi, ACK applied |
| 6 | Camera init/capture lỗi, JPEG thật — TC_CAM_001/002 | OV2640, Serial, JPEG viewer, heap/PSRAM telemetry | Ảnh gốc, định dạng/size, image_status, lỗi driver, event_id gắn ảnh |
| 7 | 50 capture liên tiếp — TC_CAM_003 | Camera, heap/PSRAM/stack high-water logger | 50 JPEG hoặc lỗi rõ; free heap/PSRAM trước/sau từng lần, crash/reset |
| 8 | SD_MMC 1-bit với cửa đóng/mở, camera và còi đồng thời — TC_SD_001 | microSD FAT32, đầu đọc PC, logic analyzer GPIO12/13 | Mount log, JPEG/JSON/.ready, GPIO trace, ID khớp |
| 9 | Không SD, SD đầy, partial write/rename, reboot file dở — TC_SD_002–004 | SD test riêng, power fixture an toàn, đầu đọc | Log lỗi, `.tmp/.ready/.ack/.blocked`, hash bản ghi cũ, không xóa âm thầm |
| 10 | Wi-Fi 2.4 GHz đúng/sai, AP tắt/bật — TC_NET_001–004 | AP/router test, Serial, Wi-Fi analyzer | IP, thời điểm reconnect/backoff, cạnh cửa khi offline, Pending trên SD |
| 11 | NTP sync, rollback, offline timestamp — TC_EVT_002/003 | NTP staging, đồng hồ UTC tham chiếu, Serial | `time_valid`, UTC/null, boot_id/uptime_ms, sai lệch đo thực |
| 12 | HTTPS CA/hostname/token đúng/sai, DNS/TLS stall — TC_CLOUD_005/006, TC_SEC_001 | Staging HTTPS, packet/server log, CA test | TLS rejection, không plaintext/bypass, token ẩn khỏi log, failover |
| 13 | Firebase ảnh + metadata ACK đủ, partial, lost ACK — TC_CLOUD_001/003 | Firebase staging, server log, Storage/RTDB console | JPEG, metadata, ACK cùng ID, số request, không báo SYNCED sớm |
| 14 | Firebase 503 → Supabase; cả hai lỗi → SD — TC_CLOUD_002/004 | Hai staging endpoint, fault controls, đầu đọc SD | Thứ tự Firebase→Supabase→SD, cùng ID, provider ACK, Pending đủ |
| 15 | Offline replay, 429/503 backoff, mất ACK, reboot — TC_SYNC_001–004 | AP toggle, Cloud logs, SD reader, đồng hồ | ID trước/sau, retry interval, `.ack` chỉ sau ACK, giữ `.ready`/JPEG/JSON |
| 16 | Event ID qua reboot và NVS recovery — TC_EVT_001, TC_CFG_003 | Serial, NVS test fixture, Cloud/SD log | 10 ID duy nhất, config version trước/sau, không tự đổi Armed |
| 17 | Desired config version, invalid/stale, Arm/Disarm — TC_CFG_001/002 | Cloud staging, App, Serial, GPIO12 | JSON/version, applied ACK, config NVS, trạng thái còi thực |
| 18 | TEST_BUZZER/TEST_CAPTURE, duplicate/expired, queue delay, reboot ledger — TC_CMD_001/002 | Staging command service, Serial, logic analyzer, JPEG viewer | command_id, thời điểm nhận/thực thi/expiry, side effect count, ACK/outcome |
| 19 | Heartbeat, offline threshold, App trạng thái — TC_APP_001 | Backend/App staging, AP toggle, đồng hồ | Heartbeat payload/received_at, App Online→Offline, version applied |
| 20 | Push theo notification_enabled, cross-cloud dedup — TC_APP_002 | FCM staging, Mobile App, backend log | Một event_id, số push, ảnh hiển thị/quyền đọc, trạng thái bật/tắt |
| 21 | UPS/mất điện adapter, watchdog, nguồn — TC_PWR_001 | Bộ đo áp/dòng, đồng hồ, Serial, UPS đã được HW duyệt | Áp khi Wi-Fi/camera/còi, runtime thực, reset reason, không tự điền 4–7 h |
| 22 | Độ trễ 20 lần mở và stress queue dài hạn — TC_PERF_001/002 | Logic analyzer + UTC clocks, server/App timestamp, telemetry | t0 edge, t1 xác nhận, t2 JPEG, t3 ACK, t4 App; median/max từng đoạn, điều kiện mạng/độ phân giải, heap/PSRAM/stack/queue high-water/watchdog |

Khi thực thi, liên kết mỗi bằng chứng với đúng TC-ID trong `docs/testing/PROMPT09_49_TC_EVIDENCE.md`; không dùng số liệu Native/Mock thay số đo board. Chỉ ngắt adapter sau khi nhóm HW xác nhận UPS/pin và sơ đồ đấu nguồn an toàn.
