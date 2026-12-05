# Prompt 12 — Regression BUILD/NATIVE/MOCK

Các lệnh chạy bằng `artifacts/qc/prompt12/run_regression.ps1`; lệnh PIO dùng đường dẫn executable đã xác minh thay cho `pio` không có trong PATH phiên Terminal. Script ghi từng log và `results.json`, không sửa Developer Test. Toàn bộ 11 lệnh yêu cầu đều exit 0 trong lần chạy hợp lệ.

| Lệnh | Actual | Bằng chứng |
|---|---|---|
| `pio run -e esp32cam` | SUCCESS; RAM 54.888 B, Flash 1.133.577 B | `build_esp32cam.log` |
| `pio run -e esp32cam_hw_test` | SUCCESS; RAM 55.152 B, Flash 1.133.997 B | `build_hw_test.log` |
| `pio test -e native` | 122/122 succeeded | `native_all.log` |
| `pio test -e native -f test_native_storage` | 17/17 succeeded | `native_storage.log` |
| `pio test -e native -f test_native_sync` | 18/18 succeeded | `native_sync.log` |
| `pio test -e native -f test_native_remote_control` | 16/16 succeeded | `native_remote.log` |
| `pio test -e native -f test_native_event_pipeline` | 14/14 succeeded | `native_pipeline.log` |
| `python -I -m unittest discover -s tools/mock_cloud/tests -v` | 27/27 OK | `mock_server.log` |
| `python -I tools/cloud_adapter_integration/test_adapter_mock.py` | 10/10 OK | `cloud_adapter.log` |
| `python -I tools/sync_integration/test_sync_mock.py` | 8/8 OK | `sync_integration.log` |
| `python -I tools/remote_control_integration/test_remote_mock.py` | 9/9 OK | `remote_integration.log` |

QC độc lập: `g++ -std=gnu++17 -Wall -Wextra -Iinclude -Isrc -I.pio/libdeps/native/ArduinoJson/src qc/prompt12/qc_faults.cpp src/storage/PendingStore.cpp src/hardware/CameraFrame.cpp src/services/RemoteControl.cpp -o artifacts/qc/prompt12/qc_faults.exe`, rồi chạy executable: 19/19 PASS. Harness dùng fake FS/ledger riêng, gọi mã sản phẩm thực; không mô phỏng FAT, NVS hoặc FreeRTOS. Không có FAIL hồi quy được xác nhận trong môi trường đã chạy.
