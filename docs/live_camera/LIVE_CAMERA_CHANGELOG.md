# Changelog Live Camera V1.1 — Prompt 15.2

05/12/2026:

- Tạo snapshot trước sửa ở `artifacts/live_camera/prompt15_2/prechange/`; ZIP V1.0 giữ nguyên.
- Thêm proof riêng `work/prompt15_2/feasibility/` cho HTTPS dual listener, P-256, PSRAM, timeout/socket; không tích hợp vào firmware production.
- Thêm `StreamSessionManager`, `StreamAuth`, `LiveCaptureCredit`, `CapturePriority`, `LiveFrameSlot`, `PsramLiveBufferAllocator` và Native tests độc lập.
- Sửa `EventRuntime` ưu tiên Door Event trước Remote, thêm một Live credit bị feature gate khóa; chuyển enqueue event trong `main.cpp` lên trước xử lý lệnh remote cùng vòng.
- Thêm hằng Live PROVISIONAL ở `include/config.h`, ghi L-06 vào `docs/DECISIONS.md`; `platformio.ini` chỉ thêm source Native và Windows CNG linker flag.
- Không triển khai HTTPS endpoint, Cloud backend hoặc App vì chưa có contract/cert/revocation/board evidence. Không đổi Firebase → Supabase → microSD, GPIO hay V1.0 release.

Các tài liệu Prompt 15.1 chứa mô tả “chưa triển khai” phản ánh thời điểm 15.1; đọc cùng `LIVE_CAMERA_IMPLEMENTATION_STATUS.md` để biết trạng thái code hiện tại. Bộ 32 TC Live và 49 TC V1.0 giữ nguyên NOT RUN.

## 05/12/2026 — Prompt 15.2A

- Lưu snapshot trước thay đổi trong `artifacts/live_camera/prompt15_2a/prechange/`; không sửa ZIP/snapshot bàn giao V1.0.
- Thêm `StreamCapabilityCodec`, `LiveTransportCore`, `LiveSendPolicy` và `CameraStreamingService`; kết nối `EventRuntime`/`TimeService` với Live test profile có fail-closed provisioning.
- Bổ sung L-07 PROVISIONAL trong `docs/DECISIONS.md` và `include/config.h`; `LIVE_CAMERA_ENABLED=false`, GPIO12 khóa, LIVE-O01–O06 giữ OPEN/BLOCKED.
- Thêm Native test mới cho wire token, Start/Stop/Status, revocation, slot ownership, priority, socket failure, deadline và cancellation; kết quả cuối ở `docs/reports/PROMPT15_2A_LIVE_CAMERA_TRANSPORT.md`.
- Thêm `LIVE_CAMERA_CONFIGURATION_GUIDE.md`, cập nhật API/hướng dẫn HW/Cloud/App/blocker/status. Không upload board, Cloud thật hoặc đóng gói V1.1.
