# Prompt 14 — Final Software Packaging & Handover

Ngày 05/12/2026 (Asia/Saigon). Kết luận: **SOFTWARE HANDOVER READY cho tích hợp**, **Production Release NOT READY**. Không upload board, không thử linh kiện/Cloud/App thật, không commit/push và không chuyển sang mốc tiếp theo.

## 1. Phiên bản nguồn đóng gói

- Workspace `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`; Git HEAD `c2e9b35300b376ad5626a937629b3b3bab9bc353` cộng working tree chưa commit đã được giữ nguyên. Không reset/clean.
- `09_Handover/SOURCE_SNAPSHOT_MANIFEST.csv`: 372 file trong `01_Source_Code`, SHA-256 của manifest `4EFE5ADA26301EF260845BB9AADAB2CC88FFAC3341B4EF9FDBBC3C54D4F52A69`. Đây là định danh snapshot thực tế; HEAD riêng không đủ vì worktree chưa commit.
- Bản sao có `platformio.ini` ngay root, `src/include/test/tools/scripts/qc/docs`, `README.md`, `AGENTS.md`, `CLAUDE.md`; tài liệu gốc không bị sửa. `.git`, `.pio`, executable QC, cache Python và `include/secrets.h` không đóng gói.

## 2. Build cuối ở workspace chính

| Profile | Exit | RAM tĩnh | Flash | Application bin | Log |
|---|---:|---:|---:|---:|---|
| `esp32cam` | 0 | 54.888 B | 1.133.577 B | 1.140.160 B | `artifacts/handover/prompt14/build_esp32cam.log` |
| `esp32cam_hw_test` | 0 | 55.168 B | 1.137.293 B | 1.143.872 B | `artifacts/handover/prompt14/build_hw_test.log` |

Board AI-Thinker ESP32-CAM, Arduino; PlatformIO `platformio/espressif32 @ 7.1.3`, ArduinoJson 7.4.3; toolchain Xtensa ESP32 `8.4.0+2021r2-patch5` từ package PlatformIO. Build từ cùng source snapshot; không có `include/secrets.h`, chưa provisioned. Hai binary, bootloader và partitions từ build thực tế nằm ở `02_Firmware/`; **nạp từ source bằng PlatformIO là đường hướng dẫn ưu tiên**, không suy đoán offset flash cho bin riêng. SHA-256 và size từng binary trong `02_Firmware/FIRMWARE_INFO.md`.

## 3. Native, Mock và QC Regression

| Bộ | PASS | FAIL | Exit | Bằng chứng Prompt 14 |
|---|---:|---:|---:|---|
| Native Unit Test | 122 | 0 | 0 | `native_all.log` |
| Mock Server localhost | 27 | 0 | 0 | `mock_server.log` |
| Cloud Adapter localhost | 10 | 0 | 0 | `cloud_adapter.log` |
| SyncManager localhost | 8 | 0 | 0 | `sync_integration.log` |
| Remote Control localhost | 9 | 0 | 0 | `remote_integration.log` |
| Independent QC harness | 19 | 0 | 0 | `qc_compile.log`, `qc_faults.log` |
| **Tổng không trùng Native suite** | **195** | **0** | | `results.json` |

Lệnh dùng ở workspace chính: `& .\scripts\handover\run_checks.ps1 -LogDir 'artifacts/handover/prompt14'`. Script chạy tuần tự `pio run -e esp32cam`, `pio run -e esp32cam_hw_test`, `python -I scripts/handover/verify_profile_isolation.py`, `pio test -e native`, `python -I -m unittest discover -s tools/mock_cloud/tests -v`, ba lệnh `python -I tools/{cloud_adapter_integration/test_adapter_mock.py,sync_integration/test_sync_mock.py,remote_control_integration/test_remote_mock.py}`, `python -I scripts/gen_traceability.py`, sau đó compile/run `qc/prompt12/qc_faults.cpp` bằng `g++`. GCC WinLibs `bin` được thêm vào PATH của phiên lệnh để DLL runtime được nạp đúng. Tất cả lệnh product ở bảng exit 0.

Lần chạy đầu trong sandbox bị từ chối PlatformIO lock/cache ở user profile và localhost socket, không phải lỗi sản phẩm; log bị ghi đè bằng lượt chạy có quyền phù hợp. `qc/prompt12_1/verify_handover.py` **exit 1** như P13 vì hash của snapshot lịch sử P12.1 khác sau bảy file source/config thay đổi hợp lệ ở P13. Không sửa old verifier; xem `handover_verify_old_snapshot.log` và `artifacts/handover/prompt13/change_manifest.csv`. Verifier mới Prompt 14 dùng manifest snapshot hiện tại. Không cộng các lần Native suite riêng vào 195.

## 4. Excel kết quả phần mềm

`docs/testing/qc/final/SnapDoor_IoT_Software_Test_Results.xlsx` gồm Summary công thức, 122 Native, 27 Mock Server, 10 Cloud Adapter, 8 SyncManager, 9 Remote Control, 19 Independent QC, 49 Acceptance Test, Traceability 24 FR/NFR và Defect Summary 3 dòng. Mỗi bài host có tên test, source/assertion hoặc điều kiện `check`, lệnh và log dòng cụ thể ở Actual. Kiểm tra workbook sau export: Summary công thức cho **195 PASS / 0 FAIL / 0 UNVERIFIED** ở software host; Acceptance 49 NOT RUN tách riêng. `artifacts/handover/prompt14/test_dataset.json` là dữ liệu trích log phục vụ kiểm tra; không đóng gói dữ liệu trung gian này.

Independent QC harness 19 bài đã chạy lại; phần DIAG mới chỉ được build/profile isolation, **chưa được QC độc lập trên board**. 195 PASS không thay thế nghiệm thu.

## 5. 49 Test Case nghiệm thu

`docs/reference/TestCase_SnapDoor_IoT.xlsx` và bản trong `05_Test_Cases/` có SHA-256 cùng bằng `8C41E154B902788993CE3ADA8045F5BA2B8DCCCDF310E0A682C99691EEF21B96`. Verifier so 49 hàng bảy cột, năm cột định nghĩa giữ nguyên, Actual trống, Status **49/49 NOT RUN**. Chưa có bằng chứng HW/CLOUD/APP thực.

## 6. Defect và Bug Report

`P09-DEF-01` và `P09-DEF-02`: Medium/P2/**RESOLVED** trong phạm vi BUILD/NATIVE/MOCK, chưa CLOSED. `QC-DOC-01`: Low/P3/**OPEN một phần** vì `CLAUDE.md` vẫn ghi D:, còn AGENTS/D-015 đã xác nhận C:; không tự sửa CLAUDE.md. Bug Report Excel chính thức đã điền ba dòng theo mẫu trống 7 cột `Bug_Report.xlsx` có sẵn tại Downloads, giữ Created by/Assigned to trống. File đích danh `Bug_Report(5).xlsx` vẫn thiếu; không khẳng định layout của hai mẫu giống nhau. Chi tiết trong `docs/testing/qc/final/PROMPT14_BUG_REPORT_UPDATE.md` và hồ sơ QC Markdown.

## 7. Danh sách gói bàn giao

`release/SnapDoor_IoT_Firmware_Handover/` gồm `START_HERE.md`, `01_Source_Code/`, `02_Firmware/`, `03_Hardware_Guide/`, `04_Cloud_App_Guide/`, `05_Test_Cases/`, `06_QC_Bug_Report/`, `07_Technical_Documents/`, `08_Test_Evidence/`, `09_Handover/`. Các bản sao Markdown theo nhóm có link được điều chỉnh tới bản canonical trong source; kiểm tra **0 broken Markdown links**. `09_Handover/SOFTWARE_HANDOVER_RECORD.md` có trường ký/xác nhận để trống.

## 8. Kiểm tra bí mật

`include/secrets.h` vắng cả workspace lúc build và package; `secrets.example.h` chỉ placeholder. Verifier loại `.git/.pio/.env/key/credentials` và quét private-key payload. Hai firmware chứa literal delimiter `BEGIN/END PRIVATE KEY` của thư viện TLS parser, **không chứa một khối PEM private key liền mạch** theo kiểm tra; không loại nhầm CA public hoặc placeholder. Không phát hiện credential thật bằng các phép quét đã chạy; quét tĩnh không thay cho kiểm định an ninh trên thiết bị/Cloud. Cloud production chưa được provisioned.

## 9. Manifest và toàn vẹn

`09_Handover/RELEASE_MANIFEST.csv` ghi relative path, size, SHA-256, file type và role cho **576 file dữ liệu**. `SHA256SUMS.txt` cùng danh sách/hash. Hai file manifest tự tham chiếu được loại khỏi chính bảng hash, có quy tắc rõ trong verifier; tổng ZIP **578 file**. Verifier kiểm toàn bộ source 372 file, file set, kích thước/hash, Excel, log/exit, profile isolation, secret scan. Kết quả `artifacts/handover/prompt14/release_verify.log`: PASS trên thư mục release và bản giải nén.

## 10. Build staging và portability

Tạo `work/prompt14/staging_source/` bằng bản sao `01_Source_Code`, mở trực tiếp có `platformio.ini`. Lệnh `pio run -d work/prompt14/staging_source -e esp32cam` và `-e esp32cam_hw_test` đều SUCCESS; RAM/Flash/bin size trùng build chính. `pio test -e native` tại staging **122/122**; `python -I -m unittest discover -s tools/mock_cloud/tests -v` **27/27**. Log `staging_build_esp32cam.log`, `staging_build_hw_test.log`, `staging_native_all.log`, `staging_mock_server.log` trong Prompt 14. Không có dependency path tuyệt đối máy developer trong source/config cần để build; tài liệu tham chiếu có thể mở. **Chỉ kiểm cùng máy Windows hiện tại**, chưa kiểm máy Windows thứ hai.

Binary staging có cùng size và chỉ khác vùng offset 176–207 cùng cuối image so với binary đóng gói (production 65 byte, HW 64 byte khác). SHA-256 không trùng; các vùng còn lại trùng. Không tuyên bố byte-for-byte reproducible, không tráo binary staging vào gói. Binary bàn giao khớp hash ở FIRMWARE_INFO và build log workspace chính.

## 11. ZIP và giải nén

Lệnh `python -I scripts/handover/package_prompt14.py finalize` tạo ZIP sau khi chuẩn bị/staging. `python -I release/SnapDoor_IoT_Firmware_Handover/09_Handover/verify_release.py --zip release/SnapDoor_IoT_Firmware_Handover.zip --extract-to work/prompt14/zip_extract_final` exit 0. CRC PASS, danh sách 578 member khớp, giải nén vào thư mục riêng và kiểm manifest/hash/workbook/source/binary lần hai đều PASS. ZIP không nằm trong chính thư mục được nén.

## 12. Đường dẫn, dung lượng, SHA-256

- ZIP: `release/SnapDoor_IoT_Firmware_Handover.zip` — **13.130.039 byte**, SHA-256 **`11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`**.
- Thư mục: `release/SnapDoor_IoT_Firmware_Handover/`; manifest và hướng dẫn kiểm tại `09_Handover/`.

## 13. Giới hạn và blocker

Chưa kiểm trên board GPIO12/13, nguồn/UPS, camera/PSRAM/SD_MMC/NVS, Wi-Fi/NTP/TLS thật, FreeRTOS timing hoặc DIAG. GPIO12 vẫn khóa (`BUZZER_LEVEL_VERIFIED=false`), không tự chụp ảnh khi boot, DIAG nằm riêng HW profile; `DIAG BUZZER` còn cần hardware level verified **và** applied config Armed + buzzer_enabled sau khi nhóm HW/phụ trách cho phép. Không dùng Cloud thật, không triển khai backend/App. API Contract **DRAFT**, 28 mục Cloud request chờ trả lời; `NetworkRuntime::configureCloud()` chưa có caller production. Identity, lifetime `CloudEndpoint`, Firebase/Supabase ACK, desired/applied, remote deadline/ACK, heartbeat, cross-cloud dedup, FCM và private image access nằm trong `04_Cloud_App_Guide/`. Durable Outbox không bật. Các OPEN/PROVISIONAL giữ nguyên.

## 14. Trách nhiệm tiếp nhận

- Nhóm phần mềm: duy trì snapshot/source, tiếp nhận bug có bước tái hiện/hash/log, hồi quy khi sửa.
- Nhóm phần cứng: xác minh pinout/nguồn/GPIO, nạp HW profile theo hướng dẫn và lưu log/đo; không tự đổi GPIO.
- Nhóm Cloud & App: chốt 28 mục, identity/ingress/CA/token/schema/ACK/FCM và tích hợp backend/DoorGuard.
- QC: thực hiện 49 TC khi có môi trường thật, ghi Actual riêng; retest defect và chỉ CLOSED khi đủ bằng chứng.

## 15. File thay đổi trong Prompt 14

Thêm `scripts/handover/build_test_dataset.py`, `build_workbooks.mjs`, `package_prompt14.py`; `docs/testing/qc/final/SnapDoor_IoT_Software_Test_Results.xlsx`, `SnapDoor_IoT_Bug_Report.xlsx`, `PROMPT14_BUG_REPORT_UPDATE.md`; cập nhật `docs/IMPLEMENTATION_STATUS.md`; thêm báo cáo này, log ở `artifacts/handover/prompt14/`, gói `release/`. Verifier mới ở `release/.../09_Handover/verify_release.py`. Không sửa firmware source, Developer Test, Excel 49 TC gốc, `CLAUDE.md` hay verifier lịch sử.

## 16. Kết luận

**SOFTWARE HANDOVER READY** cho nhóm phần cứng, Cloud & App và QC tiếp tục tích hợp/kiểm thử theo hướng dẫn và blocker công bố. **Production Release NOT READY** cho tới khi HW/Cloud/App và 49 TC nghiệm thu có minh chứng và quyết định OPEN/PROVISIONAL được chốt. Dừng tại Prompt 14.
