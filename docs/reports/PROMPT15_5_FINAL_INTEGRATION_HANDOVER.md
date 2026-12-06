# Prompt 15.5 — SnapDoor IoT V1.1 IC1 final integration handover

Ngày 06/12/2026. Đây là **Integration Candidate 1 (IC1)** để nhóm Phần cứng, Cloud Backend, Mobile App và QC tiếp tục tích hợp; không phải Production Release. Không thay đổi mã sản phẩm, nạp board, gọi Cloud thật, deploy hay commit trong mốc này.

## 1. Snapshot đóng gói

- Workspace chính: `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`; Git branch `update/firmware-and-live-camera`, HEAD `591fa6c1425994d860199fdd88a51dc080adbd12`. Working tree đã có thay đổi trước Prompt 15.5; lưu HEAD, branch, status, tracked diff và manifest tại `artifacts/handover/prompt15_5/prepackage/`, không reset/clean.
- Manifest đối chiếu original→package: 212/212 file nguồn khớp SHA-256 tại lúc đóng gói; SHA-256 của `source_manifest.csv` là `C8D57D3E882162CA1E2FB3F9CC9E8A4159054BE396AF77A170EC3DA4B62D36B8`. Manifest source nằm trong gói có 219 file của bốn cây nguồn, bao gồm tài liệu/API và template đã chuẩn bị riêng.
- ZIP V1.0 `release/SnapDoor_IoT_Firmware_Handover.zip` trước/sau giữ `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`; không đụng source/hồ sơ V1.0 hay firmware HW `f806b22`.

## 2. Phạm vi bàn giao

Thư mục `release/SnapDoor_IoT_V1.1_Integration_Candidate/` có `START_HERE.md` và 14 nhóm: firmware source/binary, Backend, Cloud ingress, DoorGuard source/APK, hướng dẫn HW/Cloud/App, test case, Bug Report, tài liệu kỹ thuật, log, báo cáo Word/Markdown và manifest/verifier. `START_HERE.md` chỉ rõ đường đọc theo vai trò, trạng thái gate, giới hạn an toàn và cách báo lỗi. Không sao chép cache, `node_modules`, `.pio`, `.dart_tool`, `.git`, `.env` hoặc key.

## 3. Firmware source

`01_Firmware_Source/` là PlatformIO root canonical: `platformio.ini`, `src/`, `include/`, `test/`, công cụ/scripts/QC cần thiết, `README.md`, `AGENTS.md`, `CLAUDE.md` và tài liệu kỹ thuật. `BUZZER_LEVEL_VERIFIED=false`, `CLOUD_INTEGRATION_ENABLED=false`, `LIVE_CAMERA_ENABLED=false` được verifier kiểm trực tiếp từ `include/config.h`. GPIO13/12, SD_MMC 1-bit và failover Firebase→Supabase→microSD giữ nguyên. Source không chứa `secrets.h`.

## 4. Ba firmware profile

Build root và build lại từ bản sao source trong gói đều `SUCCESS` cho `esp32cam`, `esp32cam_hw_test`, `esp32cam_live_test`. Native staging **155/155 PASS**. Ba application bin trùng SHA-256 với build root tương ứng:

| Profile | Application bin (byte) | SHA-256 |
|---|---:|---|
| production | 1,155,392 | `58C385AB47698C38ED63190FCE1C49A1C8F2858CB23D8A67185B6FB50C6CB5DA` |
| hardware_test | 1,159,312 | `7B55F89FA526236DE03CBA22CC3E7F180AD00B99FE50542B7A753B68DF9F07A9` |
| live_test | 1,212,912 | `D3B411189759F3CDEA988B00491306CB123B789003FEDD6F936D52A5B1820845` |

`02_Firmware_Binaries/FIRMWARE_INFO.md` có RAM, Flash, toolchain, hash, lệnh và giới hạn profile. `.bin` là application image, không phải full flash image; nhóm HW dùng PlatformIO source và port thực sau khi được phép thử.

## 5. Backend

`03_Backend_Source/` có `package.json`, lockfile, `src/`, `test/`, migration, API Contract, README và `.env.example` không chứa giá trị credential. Các bản sửa principal theo device, cross-device 401/403, ngày ISO, `received_at`, sáu trường config, poll/ACK command đều có trong source. `npm test` staging localhost **20/20 PASS** với `NODE_PATH` trỏ đến dependency đã cài ở workspace và lockfile SHA-256 giống hệt. `npm ci --offline` **FAIL do cache npm thiếu `yallist-4.0.0.tgz`**, nên chưa có bằng chứng cài đặt sạch từ gói trong môi trường offline. Không deploy Backend.

## 6. Supabase Ingress

`04_Cloud_Ingress/Supabase/` chứa Edge Function và `schema.sql` hiện có, kèm guide và environment template rỗng, trạng thái **DRAFT**. Schema `snapdoor_events`/base64 và Backend `events`/storage chưa thống nhất; không chạy migration hay service role từ gói. ACK Supabase không đồng nghĩa Firebase commit.

## 7. Firebase Ingress

Không có source Firebase Ingress sạch, deployable. `04_Cloud_Ingress/FIREBASE_INGRESS_MISSING.md` nêu mã nguồn, auth, schema, migration, ACK và runbook mà nhóm Cloud phải cung cấp. Không dựng source giả hoặc trích từ credential.

## 8. Flutter

`05_DoorGuard_App_Source/` có `lib/`, `test/`, `pubspec.yaml`, lockfile, `android/`, assets, README/guide; không có cache/signing key. Staging `flutter pub get --offline` exit 0, `flutter analyze --no-pub` **0 issue**, `flutter test --no-pub` **10/10 PASS** (7 baseline + 3 Independent QC, là tập con của 278, không cộng thêm). Offline/desired-applied/metadata-only/command/local mirror/Live fail-closed/lifecycle nằm trong source; chưa có phone E2E.

## 9. APK

`06_Android_APK/DoorGuard_V1.1_IC1_Debug.apk`: **149,508,662 byte**, SHA-256 `4D693DE32C959CCF29C53B20F699E07E96BC1663E8EF1A53367A5CCDEE9F4689`, đúng Prompt 15.4A và source App không đổi. Đây là debug APK; chưa ký release, chưa nghiệm thu điện thoại, Live/FCM còn phụ thuộc tích hợp.

## 10. Live Camera

Guide riêng trong `07_Hardware_Guide/LIVE_CAMERA_IC1_GUIDE.md` đối chiếu provisioning, certificate/key, issuer, device/boot identity, trusted UTC, revocation, pinning, HTTPS control/stream, MJPEG, một viewer, expiry và Event→Remote→Live. Các cổng/buffer/thời lượng đều ghi theo source hiện tại với trạng thái PROVISIONAL. Transport được build/test host nhưng thiếu production provisioning caller, certificate/capability/pin/revocation và App Live API; `LIVE_CAMERA_ENABLED=false`.

## 11. Excel test

`09_Test_Cases/SnapDoor_IoT_V1.1_Final_Software_Test_Results.xlsx` giữ đúng bản 15.4A: **17 sheet**, **278 host test ID duy nhất PASS**, Summary có công thức. 49 TC V1 và 32 TC Live giữ **NOT RUN**, Actual trống. Excel gốc V1, TC Live và Requirement Traceability cũng có trong thư mục. Không sửa workbook lịch sử hoặc đổi TC-ID/Expected.

## 12. Bug Report

`10_QC_Bug_Report/SnapDoor_IoT_V1.1_Bug_Report.xlsx` có **12 defect record** và báo cáo QC/before/after/retest. `QC-V11-001`, `QC-V11-002`, `QC15A-001` là **RESOLVED HOST**, chưa CLOSED Cloud/board; các log FAIL trước sửa vẫn giữ trong `12_Test_Evidence/`.

## 13. Báo cáo Word

`13_Handover_Report/SnapDoor_IoT_V1.1_Bao_Cao_Ban_Giao_Va_Huong_Dan_Tich_Hop.docx` và `.md` có 10 chương theo vai trò, bảng luồng hệ thống, kiểm thử, blocker, troubleshooting và trang ký nhận. Word A4, Times New Roman, mục lục tự động đã cập nhật, đánh số trang; xuất PDF kiểm nội bộ và xem trực quan đủ **8 trang**, không đưa PDF kiểm nội bộ vào ZIP.

## 14. Build và test staging

Staging copy nằm tại `artifacts/handover/prompt15_5/staging/`, lấy từ payload IC1. Lệnh đã dùng:

```powershell
pio run -e esp32cam
pio run -e esp32cam_hw_test
pio run -e esp32cam_live_test
pio test -e native
npm ci --offline
$env:NODE_PATH=(Resolve-Path 'C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT\backend\node_modules').Path; npm test
flutter pub get --offline
flutter analyze --no-pub
flutter test --no-pub
```

Các lệnh PIO chạy trong staging firmware; npm trong staging Backend, Flutter trong staging App. Backend test localhost cần quyền bind/connect localhost của host; không gọi Cloud thật. Kết quả: build **3/3 SUCCESS**, Native **155/155**, Backend **20/20**, Flutter **10/10**, Analyze **0 issue**. Test staging xác nhận tập con baseline 278, không phải 463 test độc lập. `npm ci --offline` thất bại do cache, không che giấu trong log. Log ở `12_Test_Evidence/prompt15_5_staging/` và bản gốc `artifacts/handover/prompt15_5/staging/`.

## 15. Secret scan

`12_Test_Evidence/secret_scan.log` ghi scan **PASS** của 331 file payload ở thời điểm trước khi thêm log/control, sau đó verifier quét lại toàn bộ **335 file** cả bản gốc và giải nén. Kiểm tên file/thư mục cấm, text UTF-8 cho PEM/JWT/AWS/personal path và binary cho PEM private key hoàn chỉnh. Firmware có chuỗi delimiter parser TLS chung, không có PEM key body tương ứng. Scanner theo mẫu không chứng minh vắng mọi secret ẩn; không đóng gói credential có chủ đích. Template `.env.example` để trống credential. Không ghi giá trị nhạy cảm vào log.

## 16. Manifest

`14_Release_Manifest/` có `RELEASE_MANIFEST.csv` (**328 payload file**), `SOURCE_SNAPSHOT_MANIFEST.csv` (**219 source-tree file**), `SHA256SUMS.txt` (**334 dòng**), release/toolchain/verification notes và `verify_release.py`. Manifest ghi relative path, size, SHA-256, type, role. Quy tắc tự tham chiếu: RELEASE_MANIFEST loại cả thư mục control; SOURCE manifest chỉ liệt kê bốn cây nguồn; SHA256SUMS loại chính nó. Verifier kiểm file set chính xác, hash, profile, Excel, Word, evidence và secret patterns.

## 17. ZIP verification

`release/SnapDoor_IoT_V1.1_Integration_Candidate.zip` có **335 file**, **74,688,397 byte**, SHA-256 **`99AF1FF9EAEDD5E54025CA122B1CEA8245AA4C790573E7A968933C04A5826106`**. ZIP CRC **PASS**; giải nén độc lập ở `artifacts/handover/prompt15_5/zip_extract/` và chạy cùng verifier **PASS**. `artifacts/handover/prompt15_5/final_verification.txt` lưu kết quả; ZIP không chứa chính nó hoặc dự án/cache lồng dư thừa. Chưa thử trên máy thứ hai và không tuyên bố byte-for-byte reproducible khi build lại.

## 18. Remaining blockers

Firebase ingress sạch thiếu; Cloud primary/secondary/ACK/replication/dedup/schema migration chưa được duyệt; Cloud provisioning/TLS/device identity còn thiếu. Live capability/pin/revocation và DoorGuard Live API chưa tích hợp; FCM sender/delivery chưa chứng minh. GPIO12 mạch/boot/active level, OV2640/GC2145 trên firmware hợp nhất, microSD, runtime heap/PSRAM/TLS/latency chưa có bằng chứng board IC1. Debug APK chưa phone acceptance; **81 TC nghiệm thu NOT RUN**. `npm ci` sạch offline chưa chứng minh portability. Bằng chứng phần cứng `f806b22` không thay thế IC1.

## 19. Phân công tiếp nhận

Nhóm HW đọc thư mục `07`, kiểm nguồn/UPS/GPIO12/13/camera/SD, sau quyền nạp mới thử DIAG và thu log/ảnh/số đo thật. Nhóm Cloud/Product đọc `03`, `04`, `08`, duyệt kiến trúc, ingress, ACK/schema, provisioning, security và staging E2E. Nhóm App đọc `05`, `06`, `08`, kết nối Backend staging, Live/FCM và thử trên điện thoại. QC đọc `09`, `10`, `12`, xác minh hash, gắn defect với snapshot rồi chạy 81 TC và regression theo bằng chứng. Nhóm Release giữ manifest/ZIP và phát hành IC tiếp theo khi blocker được giải quyết.

## 20. Kết luận gate và đường dẫn bàn giao

**INTEGRATION CANDIDATE PACKAGING COMPLETE. SOFTWARE QUALITY GATE: PASS ở phạm vi host đã xác minh. FULL INTEGRATION HANDOVER READY: PARTIAL. PRODUCTION READY: NOT READY.** Ba cờ production vẫn false. Không tự duyệt OPEN/PROVISIONAL.

| Sản phẩm | Đường dẫn từ workspace |
|---|---|
| ZIP IC1 | `release/SnapDoor_IoT_V1.1_Integration_Candidate.zip` |
| Thư mục IC1 | `release/SnapDoor_IoT_V1.1_Integration_Candidate/` |
| Báo cáo Word | `release/SnapDoor_IoT_V1.1_Integration_Candidate/13_Handover_Report/SnapDoor_IoT_V1.1_Bao_Cao_Ban_Giao_Va_Huong_Dan_Tich_Hop.docx` |
| Debug APK | `release/SnapDoor_IoT_V1.1_Integration_Candidate/06_Android_APK/DoorGuard_V1.1_IC1_Debug.apk` |
| Excel test | `release/SnapDoor_IoT_V1.1_Integration_Candidate/09_Test_Cases/SnapDoor_IoT_V1.1_Final_Software_Test_Results.xlsx` |
| Bug Report | `release/SnapDoor_IoT_V1.1_Integration_Candidate/10_QC_Bug_Report/SnapDoor_IoT_V1.1_Bug_Report.xlsx` |
| Manifest/verifier | `release/SnapDoor_IoT_V1.1_Integration_Candidate/14_Release_Manifest/` |
| Báo cáo này | `docs/reports/PROMPT15_5_FINAL_INTEGRATION_HANDOVER.md` |
