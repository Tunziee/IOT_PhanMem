# Hướng dẫn kiểm thử phần cứng Live Camera — chỉ sau khi mở gate

**Trạng thái hiện tại: chưa được phép thực hiện Live trên board.** `LIVE_CAMERA_ENABLED=false`; chưa có cert/key/pin, authority và revocation contract. Không nạp firmware, gọi DIAG camera hay bật còi chỉ từ tài liệu này. Người phụ trách HW/Security/Cloud/App phải cung cấp cấu hình staging có định danh, quyền và HTTPS được xác minh; không dùng credential thử Native hay bypass TLS.

1. Ghi mã board, nguồn 5 V/UPS, phiên bản firmware/hash, AP, PSRAM, SD_MMC 1-bit, camera và MC-38. Kiểm pinout/GPIO13, driver GPIO12 theo `docs/HARDWARE_VERIFICATION_CHECKLIST.md`; GPIO12 vẫn khóa đến khi được kiểm chứng.
2. Provision identity, certificate/key device, App certificate pin, public verify key và revocation proof theo hợp đồng đã duyệt; xác minh không có key/token trong source, log hoặc URL. Không mở port WAN/UPnP.
3. Trước khi bật Live, đo heap nội/PSRAM min, stack high-water, reset reason ở idle, lúc hai HTTPS listener TLS handshake và lúc slot PSRAM được reserve. Nếu headroom không đạt ngưỡng L-05 đã duyệt, giữ DISABLED.
4. Với capability Backend staging hợp lệ, ARMED và App pin đúng: Start một phiên, đọc status, xem MJPEG, Stop; đồng thời gọi Status/Stop khi response stream đang mở. Kiểm 401/403 khi thiếu/sai token, sai pin, scope, device/boot, expiry, revoke/stale proof; không hạ xuống HTTP.
5. Gây Door Event và Remote Capture khi stream hoạt động; đo event t0–t2, Cloud/Pending t0–t4, heartbeat gap, FPS/frame delay/drop, queue/stack/heap min, Wi-Fi throughput. Kiểm client chậm/ngắt, mất Wi-Fi, Disarm, camera/SD lỗi, reboot và nhiều phiên. Ghi median/max và raw logs; không suy từ RAM tĩnh sang runtime.
6. Theo dõi dòng điện, điện áp, nhiệt độ, watchdog/brownout và stability dài hạn theo số giờ/vòng do QC duyệt. Kiểm Live không tạo event/Pending/video/FCM và không làm sai thứ tự Firebase → Supabase → microSD.

Ghi Actual, môi trường, log/ảnh minh chứng vào kết quả riêng cho `TC_LIVE_001`–`032`; chỉ đánh PASS khi toàn bộ Expected Result và tiền điều kiện tương ứng được xác nhận. Dừng test nếu mất TLS identity, thiếu proof quyền, nguồn không ổn định hoặc tài nguyên dưới ngưỡng đã duyệt.

## Bổ sung Prompt 15.2A

Live test profile đã compile/link `CameraStreamingService` nhưng **không tự provision hoặc mở listener**. Nhóm HW chỉ chạy sau khi Cloud/Security cấp staging certificate/key, issuer public key, identity, App pin và authenticated revocation cache theo `LIVE_CAMERA_CONFIGURATION_GUIDE.md`; cần caller staging được review, không dùng key Native. Ghi rõ phần mềm đang chạy là staging variant nào và xác minh token thiếu/sai bị 401 trước khi gửi JPEG.

Kiểm riêng hai listener HTTPS: `GET Status` và `DELETE Stop` phải trả lời trong khi một MJPEG socket đang giữ stream; đo stop latency từ request tới đóng socket và slot PSRAM được trả. Thử socket chậm >1 s/call và tổng frame >3 s (L-07 PROVISIONAL), client ngắt đột ngột, Start trùng và client thứ hai. Ghi high-water stack cho cả hai HTTPD task, free heap ở handshake hai socket, PSRAM khi slot 512 KiB và event/remote capture đồng thời. Nếu không đạt headroom/ngưỡng L-05 được duyệt, giữ Live disabled và gửi raw log/reset reason cho nhóm phần mềm.

## Bổ sung Prompt 15.3 — thủ tục staging thực tế

1. Chỉ sau khi Security/Cloud/App cấp contract staging và phê duyệt test trên board, tạo provider riêng theo `src/network/LiveTestProvisioning.h` trong `src/local/` (không commit). Provider cấp cert/key staging qua nguồn bảo vệ ngoài repo; public issuer key, device/boot identity và `ILiveRevocationCache` đã xác thực phải sống suốt service. Không dùng fixture key Native, không dùng boolean revoke giả.
2. Build `esp32cam_live_test`; trước khi nạp board theo quy trình HW riêng, rà lại binary/hash/profile. Khi chưa có provider hoặc thiếu Wi-Fi, UTC tin cậy, PSRAM, revoke proof fresh, xác nhận không có HTTPS listener. Sau khi đủ gate, xác nhận `configure()`, `begin()`, `poll()`, `stopServer()` và response của cả 5 route qua HTTPS với App pin.
3. Kiểm shutdown dưới tải: stream đang giữ frame view, sender vừa rời khi mutex bận, Status/Stop đang xử lý và service được dừng. Ghi thời gian chờ, callback còn active, slot đã trả, heap/stack và reset reason. LIVE-DEF-002 chỉ có bằng chứng source/build cho đến khi bước này chạy.
4. Với từng `TC_LIVE_001`–`032`, ghi board serial/firmware hash, tiền điều kiện, Actual, raw log và verdict vào bản kết quả riêng. Không chuyển workbook Prompt 15.3 thành PASS hồi tố.
