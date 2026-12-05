# Nạp profile chẩn đoán lên ESP32-CAM — nhóm phần cứng thực hiện

**Chưa thực hiện trong Prompt 13.** Chỉ nhóm phần cứng thao tác khi đã xác nhận nguồn, dây, GPIO12/13, camera và SD theo `../HARDWARE_VERIFICATION_CHECKLIST.md`. Không cấp 5V vào GPIO; không ghi eFuse hoặc tắt Brownout/Watchdog. Tháo/lắp camera, thẻ SD khi đã tắt nguồn.

## Chuẩn bị và build

1. Cài VS Code, extension PlatformIO IDE; mở thư mục có `platformio.ini`. Chọn môi trường `esp32cam_hw_test` (kế thừa `board = esp32cam`, Arduino, `monitor_speed=115200`, `upload_speed=115200`). Không đổi board/pinout.
2. Dùng ESP32-CAM-MB hoặc USB-UART tương thích **mức UART 3,3V**, nguồn board 5V đủ tải và GND chung theo mạch đã duyệt. Với đế MB có mạch tự đưa vào bootloader, làm theo hướng dẫn của chính đế; với USB-UART thủ công, xác nhận cách kéo GPIO0 vào chế độ nạp và reset theo sơ đồ phần cứng trước khi thao tác. Không buộc GPIO12 sang mức trái kiểm chứng để ép boot.
3. Cắm cáp có truyền dữ liệu, xác định COM trong Device Manager và chạy:

```powershell
pio device list
pio run -e esp32cam_hw_test
```

4. Đóng Serial Monitor trước khi upload. Nếu PlatformIO chọn sai COM, chọn đúng `COMx` trong thiết lập môi trường/Upload Port rồi chạy:

```powershell
pio run -e esp32cam_hw_test -t upload
pio device monitor -b 115200
```

5. Sau upload, trả board về chế độ chạy theo đế nạp (với mạch manual: tháo trạng thái bootloader theo hướng dẫn), reset và mở monitor 115200. Ghi log `SnapDoor P02...`, `DIAG_PROFILE_READY`, `DIAG_STATUS`, `SD_RECOVERY` hoặc `SD_INIT_ERROR`, `WIFI_PHASE`/`TIME_VALID` nếu có. Log là **chuỗi dự kiến từ source**, không phải kết quả đo đã có.

## Xử lý lỗi

| Triệu chứng | Kiểm tra theo thứ tự |
|---|---|
| Không thấy COM | Cáp data, driver USB-UART của đế/chip, cổng USB/Device Manager, nguồn board. Không đoán COM. |
| Upload không kết nối | Đóng monitor khác đang giữ COM, kiểm tra đúng port, GND/UART và chế độ GPIO0/BOOT/reset của đế; thử lại khi dây/nguồn ổn định. |
| Boot loop/brownout | Dừng test còi/camera, đo 5V lúc khởi động, reset reason và GPIO12 strap; báo nhóm phần cứng. Không tắt Brownout. |
| Không có log | Baud 115200, đúng COM, reset board, TX/RX đúng và nguồn. |
| `DIAG_CAMERA_BEGIN result!=0` | Tắt nguồn trước khi kiểm cáp OV2640, PSRAM, nguồn và pin map AI-Thinker; ghi mã lỗi. |
| `SD_INIT_ERROR`/`DIAG_SD result!=0` | Tắt nguồn trước khi kiểm thẻ FAT32 8–16 GB, SD_MMC 1-bit, GPIO13 với DAT3 và 5V; giữ log. |

Sau boot, dùng [HARDWARE_TEST_GUIDE.md](../01_Source_Code/docs/handover/HARDWARE_TEST_GUIDE.md). Không gửi `DIAG CAMERA`/`DIAG CAM_SD` cho tới khi người vận hành đồng ý chụp cảnh test an toàn; firmware không tự chạy các lệnh này.
