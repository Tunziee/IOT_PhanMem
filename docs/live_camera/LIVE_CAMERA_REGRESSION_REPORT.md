# Prompt 15.3 — Regression V1.0 và Live

Ngày 05/12/2026. Lệnh chính sau sửa shutdown:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/handover/run_checks.ps1 -LogDir artifacts/live_camera/prompt15_3/post_shutdown_checks
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e esp32cam_live_test
python -I release/SnapDoor_IoT_Firmware_Handover/09_Handover/verify_release.py --zip release/SnapDoor_IoT_Firmware_Handover.zip
```

`run_checks.ps1` chạy build production/HW, profile isolation, Native, 4 bộ Mock/Integration, traceability và QC harness. Lệnh Live profile lưu log riêng trong `artifacts/live_camera/prompt15_3/`. `post_shutdown_checks/results.json` chứa exit code từng bước.

| Suite | Baseline 15.2A | Prompt 15.3 sau sửa | Bằng chứng |
|---|---:|---:|---|
| Native V1 | 122 | 122 PASS, 0 FAIL | `post_shutdown_checks/native_all.log` |
| Native Live 15.2 | 13 | 13 PASS, 0 FAIL | cùng log |
| Native Live Transport 15.2A | 10 | 10 PASS, 0 FAIL | cùng log |
| Native Live bổ sung 15.3 | 0 | 7 PASS, 0 FAIL | cùng log; `duplicate_claim_after_01.log` |
| Mock Cloud localhost | 27 | 27 PASS, 0 FAIL | `post_shutdown_checks/mock_server.log` |
| Cloud Adapter localhost | 10 | 10 PASS, 0 FAIL | `post_shutdown_checks/cloud_adapter.log` |
| SyncManager localhost | 8 | 8 PASS, 0 FAIL | `post_shutdown_checks/sync_integration.log` |
| Remote Control localhost | 9 | 9 PASS, 0 FAIL | `post_shutdown_checks/remote_integration.log` |
| QC V1 harness | 19 | 19 PASS, 0 FAIL | `post_shutdown_checks/qc_faults.log` |

Tổng host **225 PASS / 0 FAIL** = 195 V1 + 23 Live baseline + 7 Live mới. Hai test socket/clock nằm trong 17 Native Transport, không cộng lần hai. `pio run -e esp32cam`, `esp32cam_hw_test`, `esp32cam_live_test` đều SUCCESS; profile isolation và traceability exit 0. Không phát hiện hồi quy V1 trong phạm vi host.

`handover_verify_old_snapshot` exit 1 theo assertion lịch sử tại `qc/prompt12_1/verify_handover.py:43` vì Bug Report đã tồn tại hợp lệ từ P13/P14. Đây là mismatch của verifier cũ, không phải build/test firmware FAIL; giữ nguyên log. Verifier release V1 riêng PASS với SHA-256 ZIP `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`. 49 V1 + 32 Live TC nghiệm thu **NOT RUN**, HTTPD/TLS trên board và Cloud/App thật NOT RUN.
