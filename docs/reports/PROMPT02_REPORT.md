# BÁO CÁO PROMPT 02 — Sensor & Alarm

Ngày: 03/12/2026. Workspace: `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT` (người dùng xác nhận). Không upload board, không dùng Cloud thật, không commit/push. `CLAUDE.md` được giữ nguyên; `AGENTS.md` kế thừa các quy tắc cho Codex. Các thay đổi PRE-01 chưa commit được giữ nguyên.

## 1. Tiếp nhận

- Đã đối chiếu Prompt Pack, thiết kế 14 mục, báo cáo bàn giao, Requirement Traceability, 49 test case, `CLAUDE.md`, mã nguồn, `platformio.ini`, Git status và log PRE-00/PRE-01.
- PRE-00/PRE-01 và gate Prompt 00/01 có bằng chứng build và 16/16 native test trước đó. Không làm lại các phần chuẩn bị.
- Người dùng cho phép dùng P-007…P-017 để phát triển Prompt 02; các thông số này vẫn PROVISIONAL. P-004 (Disarmed chụp ảnh) và O-001 (BOOT_OPEN) chưa được duyệt. P-018 (retrigger restart timer) là lựa chọn triển khai tạm, chưa duyệt. D-016 (ID cục bộ từ MAC) cũng PROVISIONAL, chưa phải `device_id` Cloud.

## 2. Mã đã triển khai

| Tệp | Nội dung |
|---|---|
| `AGENTS.md` | Quy tắc Codex kế thừa `CLAUDE.md`; ghi đường dẫn workspace mới và phạm vi phê duyệt tạm. |
| `src/hardware/DoorSensorCore.{h,cpp}`, `DoorSensor.{h,cpp}` | FSM đọc trạng thái đầu, debounce hai cạnh 50 ms, chỉ tạo cạnh mở sau CLOSED ổn định. GPIO13 INPUT_PULLUP, CHANGE ISR chỉ tăng counter trong critical section; vòng lặp đọc mức chân liên tục để tránh lost wakeup. Phép trừ unsigned xử lý rollover. |
| `src/hardware/BuzzerTimer.{h,cpp}`, `Buzzer.{h,cpp}` | Timer không chặn, duration 1–60 s, tự tắt, stop khi Disarm/disabled, retrigger restart timer theo P-018. GPIO12 không cấu hình OUTPUT khi `BUZZER_LEVEL_VERIFIED=false`; không thể bảo đảm mức strap trước boot bằng firmware. |
| `src/services/ConfigManager.{h,cpp}`, `NvsConfigStore.{h,cpp}` | JSON schema đúng 6 trường, kiểm tra device_id/kiểu/range/version; idempotent với cùng version/cùng nội dung, từ chối stale/conflict; lưu một payload NVS kèm checksum trước khi công bố version mới. Lỗi/mất cấu hình dùng factory default Disarmed, còi và thông báo tắt. Một control loop sở hữu trạng thái; ISR/worker không truy cập trực tiếp. |
| `src/main.cpp`, `platformio.ini`, `include/config.h` | Nối sensor, AlarmPolicy, buzzer và snapshot trong control loop; profile `esp32cam_hw_test` chỉ bật khi chọn rõ ràng, nhận JSON qua Serial có giới hạn độ dài. Không có camera/SD/HTTP trong đường xử lý cảm biến. |
| `test/test_native_sensor`, `test/test_native_buzzer`, `test/test_native_config_manager` | Kiểm thử debounce biên, bounce, giữ mở, inverse polarity, rollover, timer/retrigger/stop, JSON lỗi, version, NVS khôi phục/lỗi. |
| `docs/DECISIONS.md`, `docs/IMPLEMENTATION_STATUS.md` | Ghi quyết định và trạng thái mới, giữ các mục chưa duyệt. |

## 3. Kết quả thực chạy

| Lệnh | Kết quả | Bằng chứng |
|---|---|---|
| `pio run -e esp32cam` | SUCCESS, exit 0; RAM 22.268/327.680 byte (6,8%), Flash 305.917/3.145.728 byte (9,7%). Sinh `firmware.bin`, chưa upload. | `artifacts/build_logs/build_06_prompt02.log` |
| `pio run -e esp32cam_hw_test` | SUCCESS, exit 0; RAM 6,9%, Flash 9,9%. Chỉ xác minh profile biên dịch. | `artifacts/build_logs/build_06_hw_test_profile.log` |
| `pio test -e native` | 30/30 PASSED: 16 hồi quy PRE-01 + 14 test mới (sensor 5, buzzer 4, config 5). | `artifacts/test_logs/native_prompt02.log` |

Native test dùng WinLibs GCC 16.2.0 cài lại vì compiler không có ở phiên terminal đầu; không thay mã nguồn để né lỗi môi trường. Không có kết quả HW/Cloud/App mới. **49/49 test case Excel vẫn NOT RUN** vì các precondition nghiệm thu chưa đủ; không ghi PASS giả.

## 4. Hạn chế và lỗi còn tồn tại

- Chưa xác minh GPIO13/mức OPEN thực, GPIO12 active level/driver/strap boot, SD 1-bit, NVS trên board. Còi bị khóa ở firmware production khi `BUZZER_LEVEL_VERIFIED=false`.
- Chưa có kiểm thử gián đoạn ISR hoặc độ trễ bằng board; native test chỉ chứng minh FSM với mẫu mức logic giả lập. Xung ngắn hơn debounce không được cam kết bắt.
- Không có nguồn desired config Cloud trong Prompt 02. Profile test Serial chỉ để thử thủ công khi có xác nhận phần cứng; bản release không nhận cấu hình qua Serial. ID sinh từ MAC chỉ dùng cục bộ, chờ Cloud & App thống nhất provisioning.
- `DOOR_OPEN` hiện tạo intent và snapshot trong loop, chưa có event_id, hàng đợi bền vững, ảnh, lưu trữ hay upload. Những phần này thuộc Prompt 03–08. Không coi log Serial là event đã lưu.
- Chưa phát hiện defect sản phẩm bằng phần cứng; các mục trên là phụ thuộc hoặc phạm vi chưa triển khai, không phải bug đã xác nhận.

## 5. Điều kiện sang Prompt 03

Gate **mã nguồn + BUILD/NATIVE của Prompt 02 đạt**. Có thể triển khai phần logic camera/microSD của Prompt 03 mà không chờ Cloud. Trước khi chạy thiết bị hoặc kết luận test case nghiệm thu, nhóm phần cứng cần xác nhận checklist HW-01…HW-06 (đặc biệt GPIO12, GPIO13, SD 1-bit, nguồn và driver còi), cung cấp board/COM và cho phép nạp. Cần nhóm duyệt P-004, O-001, P-018 cùng các quyết định còn OPEN/PROVISIONAL trước khi coi hành vi tương ứng là sản phẩm đã chốt.
