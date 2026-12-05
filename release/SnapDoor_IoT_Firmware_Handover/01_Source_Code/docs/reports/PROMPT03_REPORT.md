# BÁO CÁO PROMPT 03 — Camera & microSD Storage

Ngày: 03/12/2026. Workspace: `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`. Phạm vi được người dùng chấp thuận: mã nguồn, build và native test. Không upload board, không dùng Cloud thật, không commit/push, không sửa tài liệu gốc hoặc `CLAUDE.md`. Các thay đổi PRE-01/Prompt 02 chưa commit được giữ nguyên.

## 1. Tệp đã tạo và chỉnh sửa

| Tệp | Thay đổi |
|---|---|
| `src/hardware/Camera.{h,cpp}` | Driver OV2640 AI-Thinker, PSRAM/fallback, init/capture/end và mã lỗi. |
| `src/hardware/CameraFrame.{h,cpp}` | Lease framebuffer move-only, kiểm tra JPEG, trả buffer đúng một lần. |
| `src/storage/PendingStore.{h,cpp}` | Giao dịch Pending độc lập filesystem, validate ID/metadata/JPEG, commit `.ready` cuối, đọc và phân loại sau reboot. |
| `src/storage/SDStorage.{h,cpp}` | Adapter SD_MMC 1-bit, mutex, mount, thư mục, đọc/ghi/rename, kiểm tra file, quét recovery và tìm Pending hợp lệ. |
| `test/test_native_camera`, `test/test_native_storage` | 12 test mới với release callback và fake filesystem có fault injection. |
| `include/config.h`, `platformio.ini`, `AGENTS.md` | Pin map, giới hạn cục bộ P-019/P-020, build pure logic native và cập nhật quy tắc Codex. |
| `docs/DECISIONS.md`, `docs/RISK_REGISTER.md`, `docs/IMPLEMENTATION_STATUS.md`, `scripts/gen_traceability.py`, `docs/REQUIREMENTS_TRACEABILITY.md` | Ghi thông số tạm, rủi ro, bằng chứng và trạng thái nghiệm thu; generator được cập nhật để tái tạo traceability. |
| `artifacts/build_logs/build_07_prompt03.log`, `build_07_hw_test_profile.log`, `artifacts/test_logs/native_prompt03.log` | Log lệnh thực chạy với exit code. |

`src/main.cpp`, DoorSensor, Buzzer, ConfigManager và AlarmPolicy không thay đổi ở mốc này. Camera/SDStorage chưa được gọi từ `main.cpp`; tích hợp worker và event pipeline thuộc Prompt 04. Không tự chụp ảnh theo chính sách DISARMED P-004.

## 2. Camera: phương pháp và chức năng

- Dùng pin map OV2640 AI-Thinker trong `config.h`, `PIXFORMAT_JPEG`, VGA nếu PSRAM khả dụng; khi thiếu PSRAM dùng QVGA/DRAM, một framebuffer. XCLK 20 MHz, quality 12 và trần JPEG cục bộ 512 KiB là P-019 **PROVISIONAL**, chưa đo trên board và không phải giới hạn Cloud O-002.
- `begin()` trả trạng thái khởi tạo; `capture()` xử lý framebuffer null, sai format, marker JPEG lỗi và ảnh quá giới hạn. Bộ đếm `inFlight` được dành trước khi gọi driver, giới hạn theo `MAX_JPEG_IN_FLIGHT=1`.
- `CameraFrame` chỉ chuyển quyền sở hữu bằng move; destructor/reset gọi `esp_camera_fb_return()` một lần. Camera không deinit khi còn frame. Các thao tác driver và trạng thái chung có mutex; module được thiết kế cho capture worker, không chạy trong ISR/vòng xử lý cảm biến.

## 3. SDStorage: phương pháp và chức năng

- `SD_MMC.begin("/sdcard", true, false)` giữ 1-bit và không tự format. Kiểm tra card type; tạo `/pending`, `/synced`, `/logs`; mọi thao tác filesystem có mutex.
- `PendingStore` từ chối ID có đường dẫn, JSON sai `event_id`/`image_status`, JPEG thiếu marker hoặc vượt giới hạn, file trùng. `image_status=ERROR` là bản ghi chỉ có JSON, không tạo JPEG giả.
- Ghi JPEG/JSON vào `.tmp`, kiểm tra số byte và kích thước sau khi đóng file, rename sang file cuối; ghi/rename `.ready` **cuối cùng**. Nếu đầy thẻ, ghi dở hoặc rename lỗi, bản ghi không có `.ready` và không được xem là Pending hợp lệ. Không tự xóa file dở hay Pending cũ.
- `inspect`, `readMetadata`, `readImage`, `recover` và `nextReady` phục vụ phục hồi/Sync sau này. `recover` phân loại ready/invalid/unfinished mà không sửa dữ liệu. `nextReady` trả từng ID sau khi nhả lock để caller tương lai không giữ mutex khi gọi mạng. Metadata giới hạn 2048 byte (P-020 **PROVISIONAL**).
- Module chỉ được gọi sau khi Cloud failover theo kiến trúc Firebase → Supabase → microSD; hiện chưa tự ghi SD trước Cloud (O-003 Durable Outbox vẫn OPEN).

## 4. Kết quả build và kiểm thử thực tế

| Lệnh | Kết quả | RAM / Flash | Log |
|---|---|---|---|
| `pio run -e esp32cam` | SUCCESS, exit 0; sinh `firmware.bin`, không upload | 22.284 / 327.680 byte (6,8%); 319.517 / 3.145.728 byte (10,2%) | `artifacts/build_logs/build_07_prompt03.log` |
| `pio run -e esp32cam_hw_test` | SUCCESS, exit 0; chỉ build | 22.556 / 327.680 byte (6,9%); 324.021 / 3.145.728 byte (10,3%) | `artifacts/build_logs/build_07_hw_test_profile.log` |
| `pio test -e native` | **42/42 PASSED**: 30 hồi quy Prompt 02 + 12 mới (Camera 4, Storage 8) | WinLibs GCC 16.2.0, không dùng board | `artifacts/test_logs/native_prompt03.log` |

Số RAM/Flash trên là của firmware **chưa nối Camera/SDStorage vào event pipeline**; linker có thể loại bỏ hàm chưa được gọi. Cần đo lại sau Prompt 04. Native test không xác nhận PSRAM, camera, SD, GPIO hoặc độ bền dữ liệu trên phần cứng thật.

## 5. Lỗi phát hiện và xử lý

- Khi review module mới, đã khóa getter trạng thái Camera bằng mutex và chặn hủy Camera khi còn lease để tránh đọc race/use-after-free; native test kiểm tra move, reset và release một lần.
- Đã đóng directory handle ở nhánh lỗi của `recover`/`nextReady`, và đặt `format_if_mount_failed=false` rõ ràng.
- Không phát hiện defect sản phẩm trên board vì chưa có lần chạy phần cứng. Test double chứng minh xử lý các lỗi giả lập: thiếu card, hết chỗ, ghi dở, rename lỗi, JSON/JPEG sai và file thiếu.

## 6. Rủi ro, test case và gate tiếp theo

- **HW BLOCKED:** xác minh pin camera, PSRAM, ảnh JPEG thật/mở được, 50 lần chụp và heap; mount/tháo/thẻ đầy/reboot SD, đồng thời GPIO12/GPIO13 với SD_MMC 1-bit, nguồn và driver còi. Mất điện giữa các bước `.tmp`/rename/`.ready` chưa được thử trên board. File dở được giữ lại; quy trình cleanup cần quyết định sau khi có bằng chứng.
- P-004, O-001, O-003, P-018, D-016 và các mục OPEN/PROVISIONAL khác **không được phê duyệt** bởi việc build/test. P-019/P-020 cũng chỉ là giới hạn phát triển tạm.
- **TC_CAM_001–003 và TC_SD_001–004: NOT RUN ở mức nghiệm thu**, như toàn bộ 49 test case Excel. Chỉ có bằng chứng NATIVE từng phần trong `native_prompt03.log`; không ghi PASS phần cứng hay sửa Expected Result.
- Gate mã nguồn Prompt 03 đạt: hai module thực đã biên dịch, 42/42 native test đạt, quyền sở hữu và giao dịch Pending có test lỗi. **Dừng tại gate Prompt 03**. Để bắt đầu Prompt 04 cần người dùng chấp thuận mốc mới; khi tích hợp phải đặt capture/SD vào worker riêng, queue hữu hạn, giữ sensor/alarm không chặn, tạo event_id duy nhất và đo lại RAM/Flash. Kiểm chứng phần cứng cần board/COM, checklist HW-01…HW-10 và quyền nạp riêng.
