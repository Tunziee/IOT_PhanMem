# PREPARATION REPORT — SnapDoor IoT (mốc PRE-00)

Ngày: 2026-12-01 | Người thực hiện: agent AI | Phạm vi: chuẩn bị môi trường, **chưa** triển khai module nghiệp vụ, **chưa** nạp board.

Nhãn trạng thái: **READY** (đã xác nhận bằng lệnh/log thực tế) · **FAILED** · **BLOCKED** (thiếu điều kiện bên ngoài) · **NOT CHECKED** (chưa thể kiểm tra).

## 1. Đường dẫn workspace
`D:\DoAn_IoT` — dùng chính workspace hiện tại làm thư mục gốc dự án (D-001). Không tạo `D:\IoT\SnapDoor_IoT`, không tạo project trùng. Trước PRE-00 workspace **không** phải Git repo và không có mã nguồn; chỉ có tài liệu gốc. Đã `git init` (chưa commit).

## 2. Phiên bản công cụ (log: `artifacts/build_logs/env_check.log`)

| Thành phần | Phiên bản / kết quả | Trạng thái |
|---|---|---|
| Windows | Windows 11 Home Single Language 10.0.26300 | READY |
| PowerShell | 5.1.26100.9818 | READY |
| Visual Studio Code | 1.148.0 | READY |
| PlatformIO IDE (extension) | platformio.platformio-ide 3.3.4 | READY |
| PlatformIO Core | 6.2.0 tại `%USERPROFILE%\.platformio\penv\Scripts\pio.exe`; ban đầu không có trên PATH → đã thêm vào PATH user (phụ lục A) | READY |
| GCC host (test native) | Ban đầu không có → đã cài WinLibs GCC 16.2.0 (phụ lục A) | READY |
| C/C++ extension | ms-vscode.cpptools 1.35.6 | READY |
| Python / pip | 3.11.9 / 26.2.1 (python-docx 1.2.0, python-pptx 1.0.2, openpyxl 3.1.5) | READY |
| Git | 2.51.0.windows.2 | READY |
| Platform espressif32 | 7.1.3 | READY |
| Arduino Framework ESP32 | framework-arduinoespressif32 4.20017.260907 (Arduino-ESP32 2.0.17) | READY |
| Toolchain | toolchain-xtensa-esp32 8.4.0+2021r2-patch5 | READY |
| esptool | tool-esptoolpy 2.41100.260830 (esptool.py v4.11.0) | READY (chỉ kiểm phiên bản, chưa giao tiếp board) |
| Driver USB-to-Serial | Không có thiết bị USB-UART nào cắm vào máy → không xác định được driver | NOT CHECKED |
| Cổng COM | `pio device list` rỗng; .NET `GetPortNames()` rỗng | BLOCKED (chưa cắm board) |
| Internet | registry.platformio.org HTTP 200; tải ArduinoJson thành công | READY |
| Dung lượng | C: 44.3 GB trống; D: 71.5 GB trống | READY |
| Quyền đọc/ghi/thực thi workspace | Tạo/xóa file, chạy script Python và build thành công | READY |

Không cài mới, không cập nhật, không gỡ phần mềm nào. Không cần quyền Administrator.

## 3. Tài liệu đã tìm thấy (đã sao chép vào `docs/reference/`, SHA256 trùng bản gốc)
1. `iot.pptx` — 24 slide; slide 11, 17–22 là ảnh → đã render PNG để đọc.
2. `SnapDoor_IoT_Thiet_Ke_Phan_Mem.docx` — 14 mục, 2 ảnh.
3. `TestCase_SnapDoor_IoT.xlsx` — 1 sheet, 49 test case, 7 cột.
4. Prompt pack (chỉ lưu cục bộ, không đưa lên git) — Prompt 00–11.
5. Sơ đồ kiến trúc — `Pics/1.jpg`.
6. Sơ đồ đấu nối — `Pics/2.jpg` (sơ đồ khối có nhãn GPIO/nguồn) và `Pics/1.jpg` (có vẽ dây).
7. Bảng pinout — `Pics/3.jpg`.

Đã đọc toàn bộ nội dung (không chỉ tên file). Bản trích văn bản: `docs/reference/extracted/`. Chi tiết: `docs/reference/README.md`.

File khác có trong workspace nhưng không thuộc danh sách đầu vào, không sao chép: `# VAI TRÒ.txt` (prompt PRE-00 này), `# 1. VAI TRÒ VÀ NHIỆM VỤ.txt` (chưa đọc).

## 4. Tài liệu còn thiếu
- **#8 Hình ảnh phân công nhiệm vụ nhóm** — không tìm thấy trong workspace. Không tạo tài liệu thay thế. Phân công phần mềm trong docx 12.2 (Người 1/2/3) vẫn dùng được làm tham chiếu.

## 5. Cấu trúc thư mục thực tế
```text
D:\DoAn_IoT\
├── .gitignore  README.md  platformio.ini
├── include/   config.h  models.h  secrets.example.h
├── src/       main.cpp  hardware/ network/ cloud/ storage/ services/   (rỗng, .gitkeep)
├── lib/  test/                                                         (rỗng, .gitkeep)
├── scripts/   extract_reference.py
├── docs/
│   ├── reference/      4 tài liệu gốc + Pics/1-3.jpg + README.md + extracted/ (txt, slide_png/)
│   ├── architecture/   (rỗng)
│   ├── requirements/   REQUIREMENTS.md  SOURCE_CONFLICTS.md
│   ├── testing/        TEST_CASES.md
│   ├── reports/        PREPARATION_REPORT.md
│   ├── API_CONTRACT.md  PINOUT.md  DECISIONS.md  RISK_REGISTER.md
│   └── REQUIREMENTS_TRACEABILITY.md  IMPLEMENTATION_STATUS.md
├── artifacts/  firmware/ (rỗng)  build_logs/ (4 log)  test_logs/ (rỗng)
└── [tài liệu gốc giữ nguyên tại chỗ: iot.pptx, *.docx, *.xlsx, *.md, Pics/, # *.txt — bị .gitignore]
```

## 6. Cấu hình PlatformIO
```ini
[platformio]
default_envs = esp32cam

[env:esp32cam]
platform = platformio/espressif32 @ 7.1.3
board = esp32cam
framework = arduino
monitor_speed = 115200
upload_speed = 115200
board_build.partitions = huge_app.csv
lib_deps =
    bblanchon/ArduinoJson @ 7.4.3
```
Phiên bản được cố định **sau** khi build thật thành công (D-003).

**Kiểm tra tương thích**

| Hạng mục | Kết quả | Trạng thái |
|---|---|---|
| PlatformIO ↔ platform espressif32 7.1.3 | Build exit 0 | READY |
| ESP32 Arduino Framework 2.0.17 | Build exit 0 | READY |
| ESP32 Camera Driver (esp32-camera trong SDK) | `esp_camera_init/fb_get/fb_return` biên dịch + link OK (probe) | READY (biên dịch); chạy thật NOT CHECKED |
| ArduinoJson 7.4.3 | `JsonDocument` link OK | READY |
| SD_MMC | `SD_MMC.begin("/sdcard", true)` link OK | READY (biên dịch); thẻ thật NOT CHECKED |
| PSRAM | Board define `-DBOARD_HAS_PSRAM -mfix-esp32-psram-cache-issue`; `psramFound()` link OK | Cấu hình READY; PSRAM trên board NOT CHECKED |
| Flash / partition | 4 MB; huge_app.csv: app0 3 MB (0x300000), không OTA; bản tối thiểu dùng 8.9%, probe đủ thư viện dùng 23.3% | READY |
| FreeRTOS | `xQueueCreate`, `xSemaphoreCreateMutex` link OK | READY |
| WiFiClientSecure / HTTPClient | `setCACert`, `HTTPClient::begin(client,url)` link OK | READY (biên dịch); TLS thật NOT CHECKED |
| Preferences (NVS), time/NTP (`configTime`) | link OK | READY (biên dịch) |

Probe tương thích nằm ở `scripts/compat_probe/` (project PlatformIO riêng, không phải firmware; ban đầu tạo trong thư mục tạm, đã chuyển vào repo — phụ lục A). Nhánh gọi hàm được chặn bằng cờ `volatile` nên chỉ link mà không chạy. Mã nguồn probe in trong `artifacts/build_logs/compat_probe.log`.

## 7. Kết quả build thực tế

| Lần | Lệnh | Exit | RAM | Flash | Log |
|---|---|---|---|---|---|
| 1 | `pio run -e esp32cam` (chưa cố định) | 0 — SUCCESS | 6.6% (21536 / 327680 B) | 8.9% (279133 / 3145728 B) | `artifacts/build_logs/build_01_unpinned.log` |
| 2 | `pio run -e esp32cam` (đã cố định) | 0 — SUCCESS | 6.6% | 8.9% | `artifacts/build_logs/build_02_pinned.log` |
| probe | `pio run -d scripts/compat_probe` | 0 — SUCCESS | 9.9% | 23.3% | `artifacts/build_logs/compat_probe.log` |

Firmware binary đã sinh: `.pio/build/esp32cam/firmware.bin`, 279504 B, SHA256 `32D87EBD2A9C8A61D81B4CF6306089B349FB815C2D4B6B3BD6651E199BFB519D` (kèm `bootloader.bin`, `partitions.bin`). Đây là chương trình tối thiểu "SnapDoor IoT - Environment Ready", **không phải firmware nghiệp vụ**. Không có lỗi biên dịch tồn đọng. **Không nạp lên thiết bị** (đúng yêu cầu).

## 8. Trạng thái phát hiện cổng COM
**BLOCKED** — không có cổng serial nào (`pio device list` rỗng; không có thiết bị CH340/CP210x/FTDI trong PnP). Khi cắm ESP32-CAM qua đế ESP32-CAM-MB, chạy lại:
```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" device list
```
Nếu không hiện COM: kiểm tra cáp có truyền dữ liệu và Device Manager. Cài driver CH340 nếu cần (driver cần quyền Administrator, người dùng tự cài).

## 9. Yêu cầu đã trích xuất
`docs/requirements/REQUIREMENTS.md`:
- 15 yêu cầu chức năng FR01–FR15 (nguyên văn docx 2.1).
- 9 yêu cầu phi chức năng NFR01–NFR09.
- 10 module + module hỗ trợ, kèm 5 FreeRTOS task đề xuất.
- Quy tắc bất biến.
- 15 thông số kỹ thuật.
- 8 phụ thuộc nhóm phần cứng và 8 phụ thuộc nhóm Cloud & App.
- Vấn đề chưa thống nhất.

Mâu thuẫn nguồn: 15 mục C-01…C-15 trong `docs/requirements/SOURCE_CONFLICTS.md`, mỗi mục ghi nguồn, vị trí và đề xuất tạm. Chưa thay đổi yêu cầu nào.

## 10. Test case đã trích xuất
`docs/testing/TEST_CASES.md`: 49/49 test case nguyên văn 7 cột, sinh bằng `scripts/extract_reference.py`. Script kiểm tra không trùng ID và đủ 7 cột. Không sửa Expected Result.

| Nhóm | Số TC | Nhóm | Số TC |
|---|---|---|---|
| ENV | 1 | SYNC | 4 |
| SEN | 7 | EVT | 3 |
| ALM | 6 | CFG | 3 |
| CAM | 3 | CMD | 2 |
| SD | 4 | APP | 2 |
| NET | 4 | PWR | 1 |
| CLOUD | 6 | PERF | 2 |
| SEC | 1 | | |

Traceability `docs/REQUIREMENTS_TRACEABILITY.md`:
- 15/15 FR đều có test case.
- 49/49 TC có ít nhất một FR/NFR (44 TC map tới FR; 5 TC chỉ NFR: ENV, PWR, PERF ×2, SEC).
- Có bảng đối chiếu TC01–TC20 của docx 13.1.
- Mapping FR↔TC do agent lập, **cần nhóm review**.
- Mọi TC đang **NOT RUN**.

## 11. Rủi ro kỹ thuật (`docs/RISK_REGISTER.md`)
Ưu tiên cao:
- **R-01** GPIO12 strapping: board có thể không boot nếu module còi kéo chân này lên.
- **R-02** Còi có thể hú khi boot.
- **R-03** GPIO13 cũng là SD D3. Khi cửa đóng, chân này bị kéo xuống GND, nên SD_MMC 1-bit có thể init thất bại. Rủi ro này suy ra từ tài liệu, chưa thấy nêu rõ trong docx.
- **R-05** Driver còi 3,3V/5V.
- **R-06** Cấp 5V nhầm vào GPIO.
- **R-07** Brownout.
- **R-22** Chưa có endpoint Cloud thật.

Tổng cộng 16 rủi ro phần cứng và 8 rủi ro phần mềm/tích hợp. Không tự sửa sơ đồ đấu nối.

## 12. Phụ thuộc chưa được giải quyết

| Phụ thuộc | Bên | Trạng thái |
|---|---|---|
| Cắm board, cổng COM, driver USB-UART | Người dùng | BLOCKED |
| Xác nhận GPIO12 khi boot, active level còi, driver 3,3V | Phần cứng | BLOCKED |
| Mức logic MC-38, SD 1-bit cùng GPIO13 | Phần cứng (+ phần mềm khi có board) | BLOCKED |
| UPS: có tín hiệu báo nguồn không, thử ngắt adapter an toàn | Phần cứng | BLOCKED |
| URL ingress Firebase/Supabase, token thiết bị, Root CA, schema | Cloud & App | BLOCKED |
| FCM backend, App hợp nhất hai Cloud, ngưỡng offline, thời hạn lệnh | Cloud & App | BLOCKED |
| Chính sách Disarmed (P-004), BOOT_OPEN (O-001), REST/MQTT (C-01), ImgBB (C-02), public/private (C-03), Wi-Fi thường trực (C-07) | Cả nhóm | Chờ quyết định |
| Ảnh phân công nhiệm vụ nhóm | Người dùng | Thiếu |

## 13. File đã tạo hoặc thay đổi
**Không sửa, ghi đè, xóa hay di chuyển file nào có sẵn.** Không cần sao lưu. Toàn bộ file dưới đây là file mới:
- Gốc: `.gitignore`, `README.md`, `platformio.ini`, `.git/` (git init)
- `include/config.h`, `include/models.h`, `include/secrets.example.h`
- `src/main.cpp` (chương trình tối thiểu); `.gitkeep` trong `src/*`, `lib/`, `test/`, `scripts/`, `docs/architecture/`, `artifacts/*`
- `scripts/extract_reference.py`
- `docs/reference/`: bản sao 4 tài liệu + `Pics/1-3.jpg`, `README.md`, `extracted/*.txt`, `extracted/slide_png/slide11,17-22.png`
- `docs/requirements/REQUIREMENTS.md`, `docs/requirements/SOURCE_CONFLICTS.md`, `docs/testing/TEST_CASES.md`
- `docs/API_CONTRACT.md`, `PINOUT.md`, `DECISIONS.md`, `RISK_REGISTER.md`, `REQUIREMENTS_TRACEABILITY.md`, `IMPLEMENTATION_STATUS.md`
- `docs/reports/PREPARATION_REPORT.md` (file này)
- `artifacts/build_logs/`: `env_check.log`, `build_01_unpinned.log`, `build_02_pinned.log`, `compat_probe.log`
- Sinh bởi PlatformIO (bị .gitignore): `.pio/`

## 14. Điều kiện hoàn thành PRE-00

| Điều kiện | Trạng thái | Căn cứ |
|---|---|---|
| Workspace thiết lập đúng | READY | Mục 1, 5 |
| Công cụ phát triển hoạt động | READY (trừ COM/driver: BLOCKED / NOT CHECKED) | Mục 2 |
| Tài liệu đầu vào kiểm tra và quản lý | READY — 7/8; thiếu #8 | Mục 3, 4 |
| Cấu trúc thư mục | READY | Mục 5 |
| Build thành công chương trình tối thiểu | READY | Mục 7 |
| File quy tắc agent (cục bộ) đủ quy tắc | READY — đủ 17 quy tắc của VAI TRÒ mục 10 | file cục bộ, không đưa lên git |
| Yêu cầu và Test Case trích xuất | READY | Mục 9, 10 |
| Rủi ro và phụ thuộc ghi nhận | READY | Mục 11, 12 |
| Báo cáo chuẩn bị | READY | File này |
| Nạp/chạy thử trên board (TC_ENV_001 phần upload) | BLOCKED — không có COM | Mục 8 |

## 15. Công việc giai đoạn tiếp theo
1. **Người dùng kiểm tra PRE-00** (báo cáo này, file quy tắc, traceability, conflicts). Dừng tại đây.
2. Cắm ESP32-CAM, xác nhận COM. Sau khi người dùng cho phép, nạp chương trình tối thiểu và mở Serial để hoàn tất TC_ENV_001.
3. Gửi danh sách R-01/R-02/R-03/R-05 và phụ thuộc phần cứng cho nhóm phần cứng. Gửi API_CONTRACT (nháp) và phụ thuộc Cloud cho nhóm Cloud & App.
4. Nhóm chốt các mục PROVISIONAL/OPEN trong `DECISIONS.md` và các mâu thuẫn C-01…C-15.
5. Bắt đầu **Master Prompt 00** rồi Prompt 01 (một phần khung đã có).
6. ~~Thêm pio vào PATH~~ — đã làm ở phụ lục A.

## Phụ lục A — Bổ sung sau review (2026-12-01, theo yêu cầu người dùng)

| Hạng mục | Việc đã làm | Trạng thái | Bằng chứng |
|---|---|---|---|
| B1 Test native | Cài WinLibs GCC 16.2.0 (POSIX, UCRT) bằng `winget --scope user` (installer tự thêm `mingw64\bin` vào PATH user); cài `platformio/native @ 1.2.1`; thêm `[env:native]` + Unity; test sanity `test/test_native_sanity` | READY — 2/2 PASSED | `artifacts/test_logs/native_sanity.log`; D-010 |
| B7 PATH | Thêm `%USERPROFILE%\.platformio\penv\Scripts` vào PATH **user** (không sửa PATH máy) | READY — `pio --version` chạy trực tiếp sau khi nạp lại PATH | — |
| Hồi quy build | `pio run -e esp32cam` sau khi đổi `platformio.ini` | READY — exit 0 | `artifacts/build_logs/build_03_with_native_env.log` |
| B6 Kiến trúc | `docs/architecture/ARCHITECTURE.md` (bản nháp từ docx) | READY (DRAFT, chờ duyệt) | — |
| A3 Kết quả test | `docs/testing/TEST_RESULTS_TEMPLATE.md`; Status theo data validation Excel | READY | D-009 |
| A2, A7, A8 | Thứ tự ưu tiên nguồn (D-008), gate duyệt tham số (D-011); cập nhật file quy tắc agent | READY | `docs/DECISIONS.md` |
| B9 Commit | Commit nền đầu tiên, đã push lên `origin/main` | READY | `bcade62` |

Lưu ý: terminal/VS Code đã mở từ trước cần mở lại để nhận PATH mới. Gỡ GCC nếu cần: `winget uninstall --id BrechtSanders.WinLibs.POSIX.UCRT`.

## Phụ lục B — Sửa nhỏ sau review lần 2 (2026-12-01)

| Hạng mục | Việc đã làm | Trạng thái | Bằng chứng |
|---|---|---|---|
| `pio test` nhầm board | Thêm `test_ignore = test_native_*` vào `[env:esp32cam]` | READY — env esp32cam: 0 test, không upload | `artifacts/test_logs/test_ignore_check.log` |
| Line ending | Thêm `.gitattributes` (LF cho mã nguồn/tài liệu, CRLF cho .ps1/.bat/.cmd, binary cho Office/ảnh/.bin); renormalize | READY | `.gitattributes` |
| Mã commit B9 | Ghi `bcade62` ở phụ lục A | READY | — |
| Probe tái lập được | Chuyển probe vào `scripts/compat_probe/`; build lại: exit 0, Flash 23.3% | READY | `artifacts/build_logs/compat_probe.log` |
| Gợi ý extension VS Code | `.vscode/extensions.json`: PlatformIO IDE, C/C++ | READY | — |
| Hồi quy | `pio run -e esp32cam` exit 0; `pio test -e native` 2/2 PASSED | READY | `artifacts/build_logs/build_04_test_ignore.log`, `artifacts/test_logs/native_sanity.log` |
