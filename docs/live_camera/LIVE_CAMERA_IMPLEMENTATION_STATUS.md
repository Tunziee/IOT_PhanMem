# Live Camera V1.1 — trạng thái triển khai Prompt 15.2

Ngày 05/12/2026. **Production DISABLED** (`cfg::LIVE_CAMERA_ENABLED=false`). Đọc phần cập nhật Prompt 15.2A bên dưới để biết trạng thái mới nhất; bảng 15.2 là baseline lịch sử.

| Phase | Kết quả thực tế | Giới hạn |
|---|---|---|
| A — feasibility | Proof riêng `work/prompt15_2/feasibility` compile/link hai HTTPS listener/HTTPD task khác port và control port, mbedTLS P-256, PSRAM allocation, socket timeout/max sockets | Chưa chạy board, TLS handshake, Stop/Status đồng thời, free heap/stack hoặc socket cleanup thực |
| B — session | `StreamSessionManager` pure FSM, Start/Stop/expiry UTC + monotonic, rollback, Wi-Fi/Disarm/revoke/disconnect/reboot/error reason, một phiên, JTI ledger 16 slot fail closed | Chưa được nối với HTTP/Wi-Fi/TimeService production; ledger policy PROVISIONAL |
| C — auth | `StreamAuth` xác minh chữ ký ECDSA P-256 bằng Windows CNG ở Native và mbedTLS trong ESP build; kiểm device/boot/scope/permission/nbf/exp/revoke/trust/replay input | Canonical format DRAFT, chưa có wire decoder, public key provisioned hoặc revocation proof production |
| D — arbitration | `EventRuntime` phục vụ Door Event → Remote Capture → Live credit; credit tối đa 1; kiểm lại queue/policy sau driver capture; `main.cpp` đưa event vào queue trước remote trong cùng vòng | Live credit khóa bởi feature flag; chưa đo event latency; V1 synchronous handoff vẫn có thể chặn worker |
| E — framebuffer | `LiveFrameSlot` copy JPEG vào một slot bounded, trả `CameraFrame` trước khi sender lấy view; cancel không free khi sender sở hữu; `PsramLiveBufferAllocator` không fallback DRAM | Chưa có service/sender gắn slot; PSRAM thật chưa đo |
| F — HTTPS transport | **Chưa tích hợp** `CameraStreamingService` hoặc endpoint Live production | LIVE-O02/O03/O04, cert/key/pin, board TLS RAM và bounded send chưa có bằng chứng; không mở HTTPS ẩn danh |
| G — hồi quy | Build hai profile, Native/Mock/QC từ source hiện tại trong `artifacts/live_camera/prompt15_2/` | 49 TC V1.0 và 32 TC Live vẫn NOT RUN nghiệm thu |

Không thay `Camera`/`CameraFrame`/`CaptureWorker`/`NetworkRuntime`/`SyncManager`/Cloud failover. Không có đường Live tạo event, Pending hoặc FCM. `LIVE_CAMERA_ENABLED=false` không được đổi chỉ vì compile proof PASS.

## Cập nhật Prompt 15.2A — software transport

- `CameraStreamingService` đã được nối vào build `esp32cam_live_test` bằng caller trong `main.cpp`; profile này không provision cert/key/revocation nên **không mở listener**. Production và HW test giữ Live disabled.
- Có hai listener HTTPS riêng cho control và MJPEG; route capabilities, Start/Stop/Status và stream; `StreamCapabilityCodec` giải mã wire DRAFT; `StreamAuth` xác minh ECDSA P-256 ở mọi request; `LiveTransportCore` giữ session/JTI/slot và chính sách fail closed. `LiveSendPolicy` giới hạn chunk và tổng deadline, được kiểm bằng Native với mock socket.
- `EventRuntime` vẫn là owner camera. Worker trả driver framebuffer sau khi copy JPEG vào PSRAM slot; sender chỉ sở hữu view slot. Door/Remote được ưu tiên; Wi-Fi, Disarm, expiry, revoke và timeout dừng phiên ở ranh giới an toàn.
- **Chỉ COMPILE/NATIVE VERIFIED** cho transport. HTTPS handshake, đồng thời Stop/Status với MJPEG, App pin, revocation source thật, latency và resource trên board vẫn NOT RUN. Contract LIVE-O02/O03/O04 chưa được duyệt/cung cấp. L-07 là PROVISIONAL; L-05 vẫn OPEN. Không tuyên bố operational hoặc production ready.
- Bằng chứng và đếm PASS/FAIL hiện hành ở `docs/reports/PROMPT15_2A_LIVE_CAMERA_TRANSPORT.md`; 49 TC V1.0 và 32 TC Live nghiệm thu vẫn NOT RUN.

## Cập nhật Prompt 15.3 — Developer Testing

- **DEVELOPER TESTING COMPLETE trong phạm vi BUILD/NATIVE/MOCK/QC host**, chờ người dùng đánh giá trước Prompt 15.4 Independent QC. Sau sửa lỗi parser và vòng đời handler, 3 profile build SUCCESS; 225/225 host PASS (195 V1 + 23 Live baseline + 7 mới). Workbook V1.1 có 14 sheet, 81 TC nghiệm thu vẫn NOT RUN.
- `LIVE-DEF-001` RESOLVED mức Native/Build; `LIVE-DEF-002` RESOLVED mức source/build, HW concurrency NOT RUN. Không CLOSED. Test profile có hook provisioning điều kiện; không có provider/secret trong repo, không mở listener mặc định. Production `LIVE_CAMERA_ENABLED=false`, GPIO12 khóa, V1 ZIP giữ SHA-256.
- LIVE-O01/O02/O04/O05/O06 OPEN, LIVE-O03 BLOCKED; L-05 OPEN và L-07 PROVISIONAL. Không phê duyệt contract, không đo TLS/PSRAM/FPS/latency/Stop trên board, không chạy Cloud/App. Báo cáo chi tiết ở `docs/reports/PROMPT15_3_LIVE_CAMERA_DEVELOPER_TESTING.md`.
