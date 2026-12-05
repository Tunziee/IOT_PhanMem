# AGENTS.md — Quy tắc dự án SnapDoor IoT dành cho Codex

Firmware AI-Thinker ESP32-CAM (OV2640) | VS Code + PlatformIO | Arduino | C/C++.
Đọc lại file này trước mỗi mốc. Không ghi secret vào đây. Giữ nguyên `CLAUDE.md` để cả hai công cụ tiếp tục sử dụng dự án.

## 1. Nguồn sự thật (đọc trước khi triển khai)
- `docs/reference/SnapDoor_IoT_Thiet_Ke_Phan_Mem.docx` — thiết kế chi tiết (14 mục). Văn bản trích: `docs/reference/extracted/design_docx.txt`.
- `docs/reference/TestCase_SnapDoor_IoT.xlsx` — 49 test case nghiệm thu (7 cột). Bản đọc: `docs/testing/TEST_CASES.md`.
- `docs/reference/iot.pptx` — chỉ là thông tin bổ sung (mục tiêu, sơ đồ, mockup App); không phải đặc tả.
- Người dùng xác nhận workspace hiện tại là `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT` (03/12/2026), thay cho đường dẫn `D:\DoAn_IoT` ghi trong tài liệu cũ. pptx chỉ là thông tin bổ sung; docx là baseline phát triển **tạm**. Thứ tự docx > Excel > Pics > pptx là PROVISIONAL (D-008), chưa được nhóm duyệt. Prompt Pack là quy trình, không ghi đè yêu cầu trực tiếp của người dùng.
- Tham số PROVISIONAL/OPEN phải có trong `docs/DECISIONS.md` trước khi dùng; báo người dùng duyệt trước khi sang mốc mới (D-011). Người dùng đã cho phép dùng P-007…P-017 tạm thời để làm Prompt 02; các mục này vẫn là PROVISIONAL, không coi là APPROVED.
- `docs/reference/Pics/` — sơ đồ hệ thống (1.jpg), sơ đồ khối (2.jpg), bảng pinout (3.jpg).
- `docs/reference/SnapDoor_IoT_Claude_Code_Prompt_Pack.md` — quy trình mốc 00–11.
- Mâu thuẫn giữa nguồn: ghi vào `docs/requirements/SOURCE_CONFLICTS.md`, không tự quyết thay đổi yêu cầu.
- Không sửa, ghi đè, xóa hay di chuyển tài liệu gốc (ở thư mục gốc workspace và `docs/reference/`).

## 2. Phạm vi và kiến trúc (giữ nguyên)
- Phạm vi: firmware + tích hợp thiết bị–Cloud (FR01–FR15). Backend, provisioning Firebase/Supabase, FCM server, App thuộc nhóm Cloud & App.
- Không thêm chức năng ngoài phạm vi khi chưa được duyệt: AI/ML, MQTT, nhận diện khuôn mặt, stream 24/7, OTA, Telegram/email…
- Phát triển theo module (`src/hardware|network|cloud|storage|services`); không dồn logic vào `main.cpp`.
- Pinout cố định: MC-38 GPIO13↔GND (INPUT_PULLUP), còi GPIO12 (qua driver/module, không cấp 5V vào GPIO), SD_MMC 1-bit, camera pin map AI-Thinker. Không tự đổi chân, board, linh kiện, nền tảng.
- Mọi thông số phát triển (GPIO level, debounce, còi, queue, task, timeout, heartbeat, poll, retry…) là PROVISIONAL — chỉ đặt ở `include/config.h` (namespace `snapdoor::cfg`), ghi trong `docs/DECISIONS.md` (P-001…P-029). Không hardcode rải rác. Không coi active level cảm biến/còi là đã kiểm chứng (`*_VERIFIED = false`).
- Chính sách theo chế độ nằm ở `src/services/AlarmPolicy` (tách khỏi EventManager). DISARMED chụp ảnh (P-004) và BOOT_OPEN (O-001) **chưa được chấp thuận**: không nối camera thật theo các chính sách này khi chưa có xác nhận của người dùng.
- Phạm vi chờ duyệt: `docs/requirements/SCOPE_PENDING_APPROVAL.md` — không tự triển khai, không tự loại bỏ.

## 3. Quy tắc firmware
- Xử lý hướng sự kiện: ngắt GPIO + debounce phần mềm + FSM.
- ISR chỉ đặt cờ / notify task ISR-safe. Không camera, SD, HTTP, Serial nặng, `delay` trong ISR.
- Không dùng `delay` dài làm gián đoạn giám sát (cấm `delay(30000)`); timer không chặn, xử lý `millis()` rollover bằng phép trừ unsigned.
- Tác vụ chặn (HTTP, SD, camera) ở worker riêng; queue hữu hạn; không giữ mutex khi gọi mạng; buffer có chủ sở hữu, giải phóng đúng một lần.
- Failover cố định **Firebase → Supabase → microSD**. Lớp thành công thì dừng. Mất Wi-Fi bỏ qua Cloud. Không Supabase-first, không gửi cả hai mặc định.
- Thành công = ACK xác nhận đúng `event_id` và lưu bền cả ảnh (nếu có) + metadata.
- Không xóa/move dữ liệu Pending khi chưa có ACK đồng bộ hợp lệ. Không xóa Pending cũ âm thầm khi thẻ đầy.
- Không bỏ qua kiểm tra chứng chỉ TLS (`setInsecure()` bị cấm), không HTTP plaintext ở bản triển khai.
- Không vô hiệu hóa Brownout hoặc Watchdog để né lỗi.
- Không đưa service account, FCM admin key, Supabase service_role vào firmware. Không in token/mật khẩu ra log.
- Không ghi eFuse. Không đổi GPIO/sơ đồ đấu nối; kiểm chứng phần cứng theo `docs/HARDWARE_VERIFICATION_CHECKLIST.md`.
- Chế độ Mock (`SNAPDOOR_ALLOW_INSECURE_MOCK`) chỉ dùng kèm `SNAPDOOR_TEST_PROFILE`; production không được tự chuyển sang mock.

## 4. Trung thực kiểm thử
- Không tạo chức năng giả (stub trả `true`) để vượt kiểm thử; mock chỉ nằm trong test, tách khỏi firmware release.
- Không tạo kết quả thực nghiệm, log, ảnh, số đo giả.
- Không đánh PASS khi chưa có minh chứng. Mức bằng chứng: BUILD / NATIVE / MOCK / HW / CLOUD / APP (D-009). Kết quả trên Mock Cloud (`tools/mock_cloud`) **không** phải PASS cho Cloud thật.
- Trạng thái công việc: READY / PROVISIONAL / BLOCKED / OPEN / VERIFIED. Không tự chuyển PROVISIONAL/OPEN thành APPROVED. Rủi ro không phải lỗi đã xác nhận.
- Không sửa TC-ID, Expected Result hay 7 cột của Excel gốc; kết quả ghi vào file riêng theo `docs/testing/TEST_RESULTS_TEMPLATE.md` (D-009).

## 5. Quy trình
- Build sau mỗi thay đổi quan trọng: `pio run -e esp32cam`; test logic thuần: `pio test -e native`; mock: `python -I -m unittest discover -s tools/mock_cloud/tests`; traceability: `python -I scripts/gen_traceability.py`. Lưu log vào `artifacts/build_logs/`, `artifacts/test_logs/`. (`pio` đã thêm vào PATH user; terminal mở trước đó cần mở lại, hoặc dùng `%USERPROFILE%\.platformio\penv\Scripts\pio.exe`.)
- Kiểm thử hồi quy sau mỗi lần sửa lỗi; sửa theo nguyên nhân gốc.
- Cập nhật `docs/IMPLEMENTATION_STATUS.md` (và traceability, risk, decisions khi liên quan) sau mỗi giai đoạn.
- Không tự nạp board, không dùng Cloud thật, không phát còi/chụp ảnh thật khi chưa được người dùng xác nhận.
- Không tự commit/push, không tạo repo công khai, không `git reset --hard` / `clean -fd` / force push. Commit không ghi dấu vết Claude/AI.
