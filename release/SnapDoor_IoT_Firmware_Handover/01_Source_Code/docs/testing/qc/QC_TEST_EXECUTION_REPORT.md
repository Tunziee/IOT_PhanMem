# Prompt 12 — Kết quả thực chạy QC

Phiên bản: HEAD `c2e9b35300b376ad5626a937629b3b3bab9bc353` + working tree dirty đã ghi ở `artifacts/qc/prompt12/source_before.csv`. Tất cả log dưới `artifacts/qc/prompt12/`; exit code chi tiết ở `results.json`. Bộ chạy QC nằm tại `qc/prompt12/`.

| Kiểm tra | Kết quả | Mức bằng chứng | Log |
|---|---:|---|---|
| `pio run -e esp32cam` | PASS, exit 0 | BUILD | `build_esp32cam.log` |
| `pio run -e esp32cam_hw_test` | PASS, exit 0 | BUILD | `build_hw_test.log` |
| `pio test -e native` | PASS 122/122 | NATIVE | `native_all.log` |
| Native storage / sync / remote / event pipeline riêng | PASS 17/17, 18/18, 16/16, 14/14 | NATIVE | `native_storage.log`, `native_sync.log`, `native_remote.log`, `native_pipeline.log` |
| Mock Cloud server / Adapter / Sync / Remote | PASS 27/27, 10/10, 8/8, 9/9 = 54/54 | MOCK | `mock_server.log`, `cloud_adapter.log`, `sync_integration.log`, `remote_integration.log` |
| QC fault harness độc lập | PASS 19/19, exit 0 | NATIVE | `qc_faults.log`, `qc_compile.log` |
| Generator traceability trên bản sao riêng | PASS, exit 0, hash đầu ra khớp file hiện tại `f0115cb23cc29b22c5c5862bea9ec35f1f722e65d857114e5c1a1a4258ff5361` | tài liệu | `traceability_probe.log` |
| 49 TC nghiệm thu gốc | 49 NOT RUN, 0 PASS/FAIL | HW/CLOUD/APP chưa có | `QC_49_TC_RESULTS.md` |

Lần chạy PlatformIO đầu trong sandbox trả exit 1 trước test do không có quyền ghi cache `%USERPROFILE%\.platformio\.cache`. Chạy lại với quyền truy cập cache hiện có thành công; log/`results.json` lưu **lần chạy lại**. Đây là lỗi môi trường của lần đầu, không được tính là product FAIL.

Build production dùng RAM tĩnh 54.888 B, Flash 1.133.577 B, `firmware.bin` 1.140.160 B; HW test profile lần lượt 55.152 B, 1.133.997 B, 1.140.576 B. Không có đo runtime heap/PSRAM/stack. Không có ảnh, log Serial hoặc số đo board thật.

Kiểm tra trực tiếp workbook: sheet `49_TestCase_SnapDoor`, hàng 10 có đúng bảy tiêu đề; hàng 11–59 có 49 TC-ID duy nhất và Status đều `NOT RUN`. 5 cột định nghĩa được chép nguyên nội dung sang bản QC riêng; Actual để trống vì chưa thực hiện đầy đủ Steps.

Sau QC, hash của cả 85 file source/test/script/config trong snapshot trước vẫn khớp (0 thay đổi); workbook SHA-256 vẫn `8c41e154b902788993ce3ada8045f5ba2b8dcccdf310e0a682c99691eef21b96`. `git diff --check` exit 0. Bằng chứng: `integrity_after.txt`, `git_diff_check.log`.

Chi tiết retest, hạn chế và phân loại: `QC_RETEST_REPORT.md`, `QC_DEFECT_LIST.md`, `QC_RELEASE_READINESS.md`.
