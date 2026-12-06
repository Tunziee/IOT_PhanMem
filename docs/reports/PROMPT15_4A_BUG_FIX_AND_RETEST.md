# Prompt 15.4A — Independent QC defect fix and retest

**Ngày:** 06/12/2026. **Workspace:** `<WORKSPACE>`. **HEAD lúc nhận:** `591fa6c` trên branch `update/firmware-and-live-camera`; worktree đã có thay đổi từ các mốc trước, không reset/clean/commit/push. Snapshot an toàn và source/hash trước sửa tại `artifacts/qc/prompt15_4a/prechange/`.

## 1. Hai defect và source thay đổi

| Defect | Root cause | Before | After | State |
|---|---|---|---|---|
| QC-V11-001 High/P1 | `backend/src/app.js` dùng token toàn cục, không ánh xạ principal/device và không kiểm quyền URL/body | token A ghi heartbeat B: HTTP 200 | HTTP 403; QC gốc PASS | RESOLVED HOST |
| QC-V11-002 Medium/P2 | `backend/src/eventSchema.js` dùng regex + `Date.parse`, ngày 30/02 được normalize | HTTP 200 | HTTP 400; QC gốc PASS | RESOLVED HOST |

Trong rà tương thích xác nhận thêm **QC15A-001 Medium/P2**: Backend heartbeat thiếu `received_at` UTC, config trả bảy trường App thay vì đúng sáu trường firmware, command poll/ACK thiếu wire fields. Ba test contract đã FAIL riêng trước sửa (`heartbeat_contract_before.log`, `config_contract_before.log`, `command_contract_before.log`), sau sửa PASS. Endpoint device chuyển sang schema firmware nhưng App endpoints và ACK staging legacy được giữ; source `RemoteControlClient`/`ConfigManager` là chuẩn đối chiếu. State **RESOLVED HOST**, HTTPS/board/Cloud thật chưa kiểm.

File source sửa trong 15.4A: `backend/src/app.js`, `backend/src/eventSchema.js`. `backend/test/api.test.js` chỉ sửa fixture event ID sang tiền tố `esp32-door-01-` đúng API Contract; `backend/test/securityRegression.test.js` thêm 13 bài nghiệp vụ (7 auth, 3 timestamp, 3 wire contract). Hai script tạo workbook mới tại `qc/prompt15_4a/build_results_data.py`, `qc/prompt15_4/build_final_workbooks_15_4a.mjs`; không sửa harness QC gốc. Source firmware/App không thay trong 15.4A.

Auth: credential → device principal, 401 nếu thiếu/sai/chưa provision, 403 khi principal không sở hữu route/body/event/command; kiểm trước mọi write. Rà config, heartbeat, event image/metadata, poll/ACK, user overview/history/status, FCM registration và helper sync. Backend không có endpoint device registration. Timestamp: kiểm ngày lịch/năm nhuận/clock/offset/fraction trước UTC conversion; giữ `time_valid=false` → null và `created_at` riêng. Xem `docs/integration/qc/prompt15_4a/QC_V11_001_SECURITY_FIX.md` và `QC_V11_002_TIMESTAMP_FIX.md`.

## 2. Before/after evidence và lệnh chính

- Trước sửa: `node --test --test-name-pattern="QC backend: device token cannot post heartbeat for another device" qc/prompt15_4/backend_independent.test.js` → 1 FAIL, actual 200/expected 403 (`qc_v11_001_before.log`). Tương tự pattern `QC backend: impossible ISO calendar date is rejected` → 1 FAIL, actual 200/expected 400 (`qc_v11_002_before.log`).
- Sau sửa: `node --test qc/prompt15_4/backend_independent.test.js` → **4 PASS, 0 FAIL** (`backend_independent_final.log`); harness SHA-256 trước/sau `60CE1F0A8ABE2A73F1AE1E77D714A0E2FE581105703EE6CFCB3335CB6C61A588`.
- `cd backend; npm test` → **20 PASS, 0 FAIL** (7 baseline + 13 mới) (`backend_npm_test_final.log`). Mọi lệnh Backend dùng localhost và `allowRealProviders:false`; không gọi Cloud thật.

Đường dẫn log trong mục này nằm dưới `artifacts/qc/prompt15_4a/`.

## 3. Full regression và build

| Hạng mục | Kết quả thực tế |
|---|---:|
| Firmware Native / Mock / Adapter / Sync / Remote / QC V1 | 155 + 27 + 10 + 8 + 9 + 19 = **228 PASS** |
| Backend baseline / Flutter baseline | 7 + 7 = **14 PASS** |
| Independent QC firmware/live / Backend / Flutter | 16 + 4 + 3 = **23 PASS** |
| Test mới Backend auth / timestamp / wire | 7 + 3 + 3 = **13 PASS** |
| Tổng host không trùng | **278 PASS, 0 FAIL** |

Baseline 242/242 PASS; Independent QC 23/23 PASS (21 bài cũ tiếp tục PASS và 2 bài trước FAIL chuyển PASS). Ba build `pio run -e esp32cam`, `esp32cam_hw_test`, `esp32cam_live_test` **SUCCESS**. Profile isolation và traceability PASS. `flutter analyze --no-pub` **0 issue**; baseline `flutter test --no-pub test/model_contract_test.dart test/widget_test.dart` **7/7**; QC `flutter test --no-pub test/qc_prompt15_4_test.dart` **3/3**. `flutter build apk --debug --no-pub` **SUCCESS**. APK `snapdoor_app/build/app/outputs/flutter-apk/app-debug.apk`: **149,508,662 B**, SHA-256 `4D693DE32C959CCF29C53B20F699E07E96BC1663E8EF1A53367A5CCDEE9F4689`. 17 file source App trong prechange manifest không đổi; APK hash trùng Prompt 15.4. Log tại `artifacts/qc/prompt15_4a/firmware_regression/`, `build_live_test.log`, `flutter_*.log`.

Verifier snapshot lịch sử `qc/prompt12_1/verify_handover.py` exit 1 vì còn assert Bug Report phải vắng mặt, trong khi đã tạo từ Prompt 14. `run_checks.ps1` exit 0 theo chính sách hiện hữu; không sửa verifier cũ và không tính thành functional FAIL mới. `firmware_regression/handover_verify_old_snapshot.log` ghi nguyên nhân.

## 4. Excel, bảo toàn và gate

- `docs/integration/testing/SnapDoor_IoT_V1.1_Final_Software_Test_Results.xlsx`: đúng **17 sheet**, 278 host test ID duy nhất, Summary dùng công thức Excel; 49 TC V1 + 32 TC Live vẫn **NOT RUN**. Mở kiểm bằng openpyxl read-only: sheet/header/formula/81 status hợp lệ.
- `docs/integration/testing/SnapDoor_IoT_V1.1_Bug_Report.xlsx`: 12 hồ sơ gồm 9 defect lịch sử, 2 defect QC Prompt 15.4 và QC15A-001 với root cause, file, before/after, retest, residual risk. Hai workbook lịch sử không sửa.
- V1.0 ZIP SHA-256 trước/sau `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`.
- `BUZZER_LEVEL_VERIFIED=false`, `CLOUD_INTEGRATION_ENABLED=false`, `LIVE_CAMERA_ENABLED=false`; không nạp board, gọi Cloud thật hoặc đóng gói V1.1.

**BUG FIX COMPLETE: ĐẠT trong phạm vi host. SOFTWARE QUALITY GATE: ĐẠT trong phạm vi host. INTEGRATION HANDOVER READY: PARTIAL. PRODUCTION READY: KHÔNG.** Chưa đủ điều kiện đóng gói/production; Prompt 15.5 cần người dùng đánh giá hồ sơ này và nhóm Cloud/HW/App cung cấp Firebase ingress, duyệt authority/ACK, provisioning/rotation/revocation/cert, FCM, bằng chứng GPIO12/camera/SD/runtime và thực hiện 81 nghiệm thu. Chi tiết tại 10 báo cáo `docs/integration/qc/prompt15_4a/`.
