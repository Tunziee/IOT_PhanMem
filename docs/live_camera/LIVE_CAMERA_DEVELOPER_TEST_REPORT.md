# Prompt 15.2 — Developer Test Live Camera

Ngày 05/12/2026, Windows/PlatformIO, workspace chính. **Chỉ BUILD/NATIVE/MOCK**, không nạp board/Cloud/App thật. Log dưới `artifacts/live_camera/prompt15_2/`.

## Lệnh và kết quả thực tế

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -d work/prompt15_2/feasibility -e esp32cam
& .\scripts\handover\run_checks.ps1 -LogDir 'artifacts/live_camera/prompt15_2/final_checks'
python -I release/SnapDoor_IoT_Firmware_Handover/09_Handover/verify_release.py --zip release/SnapDoor_IoT_Firmware_Handover.zip
```

`run_checks.ps1` chạy tuần tự `pio run -e esp32cam`, `pio run -e esp32cam_hw_test`, profile isolation, `pio test -e native`, `python -I -m unittest discover -s tools/mock_cloud/tests -v`, ba lệnh integration trong `tools/cloud_adapter_integration/`, `tools/sync_integration/`, `tools/remote_control_integration/`, traceability, QC compile/run. `pio` được script tìm ở user profile nếu không có trên PATH.

| Kiểm thử | PASS/FAIL | Bằng chứng |
|---|---:|---|
| Production build | SUCCESS / 0 lỗi | `final_checks/build_esp32cam.log` |
| HW test profile build | SUCCESS / 0 lỗi | `final_checks/build_hw_test.log` |
| Native V1.0 cũ | 122/0 | `final_checks/native_all.log`; 12 suite cũ, assertion không sửa |
| Native Live mới | 13/0 | `final_checks/native_all.log`, `test/test_native_live/test_main.cpp` |
| Mock Server localhost | 27/0 | `final_checks/mock_server.log` |
| Cloud Adapter localhost | 10/0 | `final_checks/cloud_adapter.log` |
| SyncManager localhost | 8/0 | `final_checks/sync_integration.log` |
| Remote Control localhost | 9/0 | `final_checks/remote_integration.log` |
| QC harness | 19/0 | `final_checks/qc_compile.log`, `final_checks/qc_faults.log` |
| Live Mock API | 0 bài | Chưa có endpoint/contract để test; không tạo mock PASS giả |

Tổng hồi quy V1.0 là **195/195 PASS** (122 Native cũ + 54 Mock/Integration + 19 QC); Live Native mới **13/13 PASS**, tách riêng. `final_checks/results.json` ghi exit 0 cho mọi gate bắt buộc. `handover_verify_old_snapshot` exit 1 vì assertion Prompt 12.1 về `SnapDoor_IoT_Bug_Report.xlsx` không còn đúng sau handover P13/P14; script đã chủ đích loại gate lịch sử này. Bộ verifier V1.0 riêng PASS manifest/source/workbook/evidence/ZIP CRC tại `v1_release_integrity.log`.

Native Live dùng public key và chữ ký fixture riêng: Windows CNG thực sự xác minh ECDSA P-256. Test gồm chữ ký hợp lệ/sai, signed wrong scope/permission, device/boot, trusted UTC, nbf/exp, revoke/stale/replay input, JTI ledger fail closed, duplicate/busy/Stop, UTC rollback/millis rollover, Wi-Fi/Disarm/disconnect/reboot, camera error, JPEG slot ownership/cancel/oversize/invalid/alloc fail, thứ tự ưu tiên và credit không tích lũy. Điều này không chứng minh mbedTLS chạy trên board, TLS socket hoặc API Live.

## Cập nhật Prompt 15.2A (05/12/2026)

Lệnh kiểm tra chính:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e esp32cam_live_test
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/handover/run_checks.ps1 -LogDir artifacts/live_camera/prompt15_2a/final_checks
python -I release/SnapDoor_IoT_Firmware_Handover/09_Handover/verify_release.py --zip release/SnapDoor_IoT_Firmware_Handover.zip
```

`artifacts/live_camera/prompt15_2a/build_live_stack_final.log`: Live test profile compile/link SUCCESS sau khi đặt stack HTTPD 8 KiB/task PROVISIONAL; `build_prod_stack_final.log` và `build_hw_stack_final.log` cũng SUCCESS. Không provision hoặc khởi động listener. `final_checks/results.json`: production/HW build, profile isolation, Native, Mock Server, Adapter/Sync/Remote integration, traceability, QC compile/run đều exit 0. Native **145/145** = 122 V1 + 13 Live cũ + 10 Live transport mới; chạy lại sau thay đổi `config.h` tại `native_after_stack_final.log`. Mock/Integration **54/54** = 27+10+8+9; QC **19/19**. Tổng **218/218 host PASS**, gồm **195/195 V1 baseline** và **23/23 Live Native**. Hai bài Live transport Native dùng mock socket/clock với chính `LiveSendPolicy` sản phẩm; HTTPD/TLS trên board và Live HTTP Mock E2E **NOT RUN**. 49 TC V1 và 32 TC Live nghiệm thu vẫn NOT RUN.

Verifier lịch sử Prompt 12.1 exit 1 tại `qc/prompt12_1/verify_handover.py:43`: assertion `assert not (final / "SnapDoor_IoT_Bug_Report.xlsx").exists()` không còn đúng vì Prompt 13/14 đã tạo workbook; log `final_checks/handover_verify_old_snapshot.log` ghi rõ AssertionError. Không sửa assertion/hash lịch sử. Verifier ZIP V1 riêng PASS tại `artifacts/live_camera/prompt15_2a/v1_release_integrity.log`; SHA-256 giữ nguyên `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`.

## Tài nguyên build so với V1.0 Prompt 14

| Profile | RAM tĩnh V1.0 → 15.2 | Flash V1.0 → 15.2 | Binary V1.0 → 15.2 |
|---|---:|---:|---:|
| `esp32cam` | 54.888 → 54.896 B (+8) | 1.133.577 → 1.134.617 B (+1.040) | 1.140.160 → 1.141.200 B (+1.040) |
| `esp32cam_hw_test` | 55.168 → 55.176 B (+8) | 1.137.293 → 1.138.345 B (+1.052) | 1.143.872 → 1.144.928 B (+1.056) |

Source Auth/Session/slot chưa được wiring production nên linker có thể loại mã không được gọi; các số nhỏ trên **không** là dự báo RAM/Flash khi HTTPS Live được bật. Không có số đo free heap, PSRAM, TLS handshake, FPS, frame/event latency, stack, Wi-Fi throughput, dòng/nhiệt hoặc stability trên board.

## Trạng thái nghiệm thu

49 TC gốc vẫn NOT RUN; workbook gốc SHA-256 `8C41E154B902788993CE3ADA8045F5BA2B8DCCCDF310E0A682C99691EEF21B96`. 32/32 `TC_LIVE_*` vẫn Actual trống/NOT RUN. Native test không tự động chuyển TC nghiệm thu sang PASS.

## Cập nhật Prompt 15.3 — Developer Testing & Regression (05/12/2026)

Đã rà 15 module/điểm cấu hình trong `LIVE_CAMERA_TEST_COVERAGE.md`, ghi defect trước sửa tại `LIVE_CAMERA_DEFECT_LIST.md`. `LIVE-DEF-001` có test đỏ thực tế trước sửa (`duplicate_claim_before.log`), sau sửa 17/17 Native Transport PASS. `LIVE-DEF-002` là defect source review vòng đời handler, đã thêm drain/cleanup; build ESP PASS, HW concurrency vẫn NOT RUN. Không gán PASS runtime từ source review.

Lượt cuối `artifacts/live_camera/prompt15_3/post_shutdown_checks/`: Native **152/152 PASS**, gồm 122 V1 + 13 Live 15.2 + 10 Live 15.2A + 7 mới; Mock/Integration **54/54 PASS**; QC **19/19 PASS**; tổng **225 PASS / 0 FAIL** trên host. Production/HW và Live test build SUCCESS; profile isolation, traceability, ZIP V1 verifier PASS. Historical verifier P12.1 vẫn exit 1 vì assertion cũ về Bug Report, không sửa log lịch sử. File kết quả riêng `testing/SnapDoor_IoT_V1.1_Software_Test_Results.xlsx` có 14 sheet, công thức Summary đọc 225 PASS/0 FAIL và 81 TC nghiệm thu NOT RUN, Actual trống.

`esp32cam_live_test` nay có provider hook test-only có điều kiện; repo không chứa provider/credential. Thiếu cert/key/issuer/revoke proof nên listener không mở. HTTPS/HTTPD, TLS, PSRAM, callback/Stop đồng thời và Cloud/App thật vẫn NOT RUN. Không xác nhận Live Camera operational hoặc production ready. Chi tiết 25 mục và gate ở `docs/reports/PROMPT15_3_LIVE_CAMERA_DEVELOPER_TESTING.md`.
