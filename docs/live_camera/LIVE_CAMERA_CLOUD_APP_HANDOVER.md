# Yêu cầu bàn giao cho Cloud, DoorGuard và phần cứng — Live Camera V1.1

> **Cập nhật trạng thái 15.2A:** Local HTTPS transport đã compile/link ở Live test profile, chưa chạy board; Cloud/App vẫn chưa cung cấp contract/provisioning/revocation. Firmware production giữ Live DISABLED và không sửa API V1.0. Xem `LIVE_CAMERA_CONFIGURATION_GUIDE.md` cho giao diện đầu vào và `LIVE_CAMERA_API_DRAFT.md` cho năm endpoint.

Trạng thái **DRAFT/BLOCKED**, chưa có backend, App hoặc board thật được kiểm ở Prompt 15.1. Luồng ảnh chỉ LAN, Cloud là authority quyền/phiên, **không** relay hoặc lưu video liên tục. Các endpoint chi tiết ở [LIVE_CAMERA_API_DRAFT.md](LIVE_CAMERA_API_DRAFT.md); sáu endpoint V1.0 tại `docs/API_CONTRACT.md` giữ nguyên.

## Cloud Backend cần cung cấp và xác nhận

1. Identity `device_id` chính thức và mapping với local MAC-derived ID/event prefix V1.0, boot ID, owner/user ACL và quyền `camera:view`; không tự dùng local ID làm Cloud identity.
2. Cấp capability ngắn hạn ký số, claim `iss/aud/device_id/boot_id/scope/session_id/jti/nbf/exp`, thuật toán/chìa public verify, phiên bản schema, lỗi auth và key rotation. Không gửi private signing key hoặc admin token xuống firmware.
3. Revoke `jti`/epoch và proof có xác thực để firmware kiểm tính tươi. Chốt tần suất và hành vi khi Backend unreachable nhưng LAN vẫn có Wi-Fi; mặc định dừng Live khi proof quá cũ.
4. Cơ chế provision certificate/public-key pin cho thiết bị và App, quản lý device private key, rotation, pairing, mất thiết bị, quyền vật lý. Không đưa key thật vào source hoặc gói firmware.
5. Xác nhận thời hạn, rate limit, concurrency một viewer, policy Armed/Disarmed, audit metadata không chứa URL token/ảnh. Không thay V1.0 Firebase→Supabase→microSD, Cloud ACK, FCM, private image path hoặc desired/applied config nếu chưa có quyết định riêng.
6. DRAFT API backend `authorize/revoke/revocations` phải có mẫu request/response, status code, retry và kiểm tra end-to-end trên staging thật trước production.

## DoorGuard cần thực hiện

1. Màn hình Live với Start/Stop rõ ràng, loading, offline, unauthorized, expired, busy, paused for event, camera error và reconnect chỉ sau authorization mới.
2. HTTP client HTTPS LAN đặt Authorization header trên **mọi** local API/MJPEG request, xác minh certificate/public-key pin, parser multipart JPEG, giới hạn buffer/render. Không dùng `<img src=URL?token=...>` hay client không hỗ trợ header/pin.
3. Đóng stream connection khi rời màn hình/background/logout, gọi Stop và Backend revoke khi có thể; không giả định Stop thành công nếu thiết bị offline. Không lưu video liên tục, cache/screenshot/OS logging theo privacy policy được duyệt.
4. Tìm thiết bị LAN đã pair và hiển thị identity/boot ID đúng; không scan/mở cổng công khai. Test sai AP, Wi-Fi mất, đổi IP, cert rotation, token hết hạn, nhiều điện thoại cùng xem.
5. Phân biệt trạng thái Live local với heartbeat V1.0 và trạng thái Cloud desired/applied; không đánh dấu Online/Camera Ready chỉ vì Backend vừa cấp token.

## Nhóm phần cứng cần đo

- PSRAM thực có/không, free internal heap/PSRAM min khi HTTPS handshake, slot JPEG, capture sự kiện + Cloud/SD đồng thời; stack high-water/queue high-water/watchdog/reset reason.
- FPS, frame drop, độ trễ frame, event t0–t2 và ảnh/Cloud t0–t4, heartbeat jitter, client chậm, Wi-Fi reconnect, nhiều phiên; ghi median/max cùng điều kiện test, không phỏng đoán.
- Nguồn 5V/UPS, dòng/điện áp và nhiệt độ trong phiên dài; GPIO13 sensor và GPIO12 còi (vẫn khóa cho đến khi mức phần cứng được duyệt), SD_MMC 1-bit và OV2640 cùng hoạt động.
- Không tự nạp hoặc chụp/phát còi theo tài liệu này; thực hiện sau quy trình HW/phê duyệt riêng.

## Nhóm phần mềm chịu trách nhiệm Prompt 15.2 sau gate

Transport hai HTTPS listener đã được compile/link trên pinned Arduino-ESP32 2.0.17, và logic session/auth/send/camera arbitration có Native tests. Nhóm tích hợp cần kiểm chứng trên board rằng control/status/stop vẫn trả lời khi MJPEG mở, đo memory hai HTTPD task/TLS, client chậm và event latency. Snapshot polling qua HTTPS là phương án dự phòng cần quyết định riêng. Không dùng PASS V1.0 hoặc Native làm bằng chứng Live chạy trên thiết bị.

## Phiếu quyết định cần nhận lại

| ID | Cần ai chốt | Trả lời tối thiểu để mở gate |
|---|---|---|
| LIVE-O01 | Product/Privacy/Cloud/App | Quyền xem khi DISARMED, xử lý Disarm khi đang gửi frame |
| LIVE-O02 | Cloud/App/SW | Identity, claim capability, thuật toán ký và lifecycle một lần dùng |
| LIVE-O03 | HW/Security/Cloud/App | Cert/key provision và App pin, rotation/recovery; bảo vệ khi mất thiết bị |
| LIVE-O04 | Cloud/SW | Revocation proof, freshness timeout, hành vi offline |
| LIVE-O05 | SW/HW/QC | Ngưỡng event latency/ảnh/heartbeat và cách xử lý handoff/driver blocking |
| LIVE-O06 | Cloud/App | Schema status Live trong App/heartbeat và audit log retention |

Không phê duyệt ngầm các mục trên. Nếu Cloud/App chưa thể cung cấp quyền/cert/revoke, firmware Live giữ DISABLED nhưng các chức năng V1.0 tiếp tục hoạt động theo baseline hiện tại.
