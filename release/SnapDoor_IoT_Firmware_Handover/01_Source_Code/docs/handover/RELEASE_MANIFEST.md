# Danh mục bàn giao để đóng gói ở Prompt 14

**Đây là manifest chuẩn bị, chưa phải gói release.** Root portable là thư mục chứa `platformio.ini`; không dùng đường dẫn workspace cá nhân trong lệnh. Chỉ đưa file đã được chủ sở hữu xác nhận vào gói ở mốc sau. Bản Prompt 13 chưa nạp board và chưa kết nối Cloud thật.

| Nhóm | Đưa vào gói sau khi duyệt | Ghi chú |
|---|---|---|
| Firmware | `src/`, `include/config.h`, `include/models.h`, `include/secrets.example.h`, `platformio.ini`, `README.md` | Giữ cấu trúc module; `secrets.example.h` chỉ placeholder. |
| Test logic | `test/`, `qc/prompt12/qc_faults.cpp` | Native 122 test và QC 19 test cần toolchain host. |
| Mock/integration | `tools/mock_cloud/`, `tools/cloud_adapter_integration/`, `tools/sync_integration/`, `tools/remote_control_integration/` | Chỉ localhost/mock, không production backend. |
| Script | `scripts/gen_traceability.py`, `scripts/gen_prompt09_evidence.py`, `scripts/handover/{run_checks.ps1,verify_profile_isolation.py,make_manifest.py}` và script nguồn liên quan | Chạy từ root; WinLibs/Python/PIO cài riêng. |
| Đặc tả và quyết định | `docs/requirements/`, `docs/architecture/`, `docs/API_CONTRACT.md`, `docs/DECISIONS.md`, `docs/RISK_REGISTER.md`, `docs/CLOUD_INTEGRATION_REQUEST.md`, `docs/HARDWARE_VERIFICATION_CHECKLIST.md`, `docs/REQUIREMENTS_TRACEABILITY.md` | DRAFT/PROVISIONAL/OPEN phải giữ nhãn. |
| QC và test case | `docs/testing/`, `qc/prompt12_1/verify_handover.py`, `docs/reports/PROMPT09_REPORT.md`…`PROMPT13_SOFTWARE_HANDOVER_PREPARATION.md` | Old verifier dùng snapshot cũ, sẽ FAIL sau P13 source change hợp lệ; kèm manifest mới. |
| Tài liệu bàn giao | Toàn bộ 9 file trong `docs/handover/` | Hướng dẫn cho SW, HW, Cloud/App; Prompt 13 report ở `docs/reports/`. |
| Tài liệu tham chiếu | `docs/reference/` và file gốc root nếu chủ dự án cho phép phân phối | Giữ nguyên byte, không biên tập Word/PPTX/Excel. |
| Bằng chứng máy tính | `artifacts/handover/prompt13/` gồm log, results.json, hash trước/sau | Có thể bàn giao riêng khỏi source; không coi là HW/Cloud PASS. |

**Không đóng gói:** `include/secrets.h`, `.pio/`, `.git/`, token/mật khẩu/CA private key, service account, FCM admin key, Supabase service_role, file cache/toolchain cục bộ, log có thông tin nhạy cảm. Không tạo firmware đã provision hoặc tự upload. Kiểm nội dung log trước khi chia sẻ.

## Đối chiếu tính toàn vẹn

- Snapshot trước sửa ở `artifacts/handover/prompt13/before.csv` ghi SHA-256 của các file nguồn/đặc tả chính trước Prompt 13. Báo cáo Prompt 13 liệt kê file thay đổi có chủ đích và hash các tài liệu gốc không đổi.
- Sau hồi quy tạo `artifacts/handover/prompt13/after.csv` và `change_manifest.csv` riêng cho Prompt 13. `qc/prompt12_1/verify_handover.py` giữ nguyên assertion snapshot Prompt 12.1; kết quả FAIL vì các file P13 đã thay đổi được lưu, không dùng làm lý do nới test.
- Trước Prompt 14, chạy lại `scripts/handover/run_checks.ps1`, xem exit code từng bộ, quét secret, kiểm 49 TC, quyết định có đưa firmware.bin vào gói hay không sau người dùng duyệt. `firmware.bin` build hiện tại **chưa được nạp hoặc xác minh trên thiết bị**.
