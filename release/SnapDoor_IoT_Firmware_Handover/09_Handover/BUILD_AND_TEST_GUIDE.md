# Build và test trên máy Windows khác

## Công cụ

1. Cài VS Code và extension PlatformIO IDE, Python 3.12 (hoặc bản tương thích với `openpyxl` khi chạy generator), WinLibs POSIX UCRT GCC/MinGW-w64 cho `native` (baseline đã chạy: GCC 16.2.0). Chạy `pio --version`, `python --version`, `gcc --version` trong PowerShell mới.
2. Nếu `pio` chưa nằm trong PATH phiên Terminal, dùng `& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"` thay `pio`; không dùng đường `C:\Users\tayb1` của máy Developer.
3. Nếu Native không tìm GCC/DLL, thêm **thư mục `mingw64\bin` của bộ WinLibs** vào PATH phiên Terminal: `$env:PATH="<duong-dan-WinLibs>\mingw64\bin;$env:PATH"`. Không chép DLL vào dự án hoặc sửa PATH hệ thống để vượt test. `scripts/handover/run_checks.ps1` cũng nhận `$env:SNAPDOOR_WINLIBS_BIN`.
4. PlatformIO tải dependency theo `platformio.ini`: `platformio/espressif32 @ 7.1.3`, Arduino ESP32 tương ứng, `ArduinoJson @ 7.4.3`, native platform `1.2.1` và Unity. Máy mới cần truy cập package registry lúc cài; không dùng file ngoài workspace ngoại trừ toolchain/SDK và secret cục bộ.

## Lệnh từ thư mục dự án

```powershell
pio run -e esp32cam
pio run -e esp32cam_hw_test
python -I scripts/handover/verify_profile_isolation.py
pio test -e native
python -I -m unittest discover -s tools/mock_cloud/tests -v
python -I tools/cloud_adapter_integration/test_adapter_mock.py
python -I tools/sync_integration/test_sync_mock.py
python -I tools/remote_control_integration/test_remote_mock.py
python -I scripts/gen_traceability.py
python -I qc/prompt12_1/verify_handover.py
python -I scripts/handover/make_manifest.py
```

QC harness độc lập: biên dịch `qc/prompt12/qc_faults.cpp` cùng `src/storage/PendingStore.cpp`, `src/hardware/CameraFrame.cpp`, `src/services/RemoteControl.cpp` và ArduinoJson native include. Script dưới đây thực hiện toàn bộ lệnh, biên dịch/chạy harness, lưu log/exit code tại `artifacts/handover/prompt13/`:

```powershell
& .\scripts\handover\run_checks.ps1
```

`qc/prompt12_1/verify_handover.py` cố ý đối chiếu **snapshot trước Prompt 13**; khi mã chẩn đoán thay đổi hợp lệ nó sẽ báo sai hash. Giữ log FAIL này, không sửa/nới assertion. Dùng manifest trước/sau Prompt 13 để xác nhận phạm vi thay đổi. `scripts/gen_traceability.py` ghi `docs/REQUIREMENTS_TRACEABILITY.md`; so hash trước/sau để bảo toàn thay đổi chưa commit.

## Đọc kết quả

- Build SUCCESS chỉ chứng minh biên dịch/link. RAM của PlatformIO là RAM tĩnh; heap/PSRAM/stack cần đo trên board.
- Native/Mock PASS chỉ chứng minh logic host và contract mock. Không chấm 49 TC HW/CLOUD/APP PASS.
- Lỗi cache quyền ở `%USERPROFILE%\.platformio\.cache` là môi trường. Mở Terminal với quyền truy cập cache/toolchain đã cài; không xóa cache hoặc reset repo để xử lý.
- `git status --short` trước/sau, `git diff --check` và hash file gốc để phát hiện thay đổi ngoài dự kiến. Không commit/push tự động.
