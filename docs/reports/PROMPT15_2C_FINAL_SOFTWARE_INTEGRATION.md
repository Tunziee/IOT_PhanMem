# Prompt 15.2C — Final Software Integration & Compatibility

Ngày 06/12/2026 · Workspace `<WORKSPACE>` · HEAD lúc tiếp nhận `591fa6c`, branch `update/firmware-and-live-camera`. Working tree đã có thay đổi 15.2B; không reset/clean/commit/push. Snapshot trước sửa tại `artifacts/integration/prompt15_2c/prechange/` (163 file an toàn, manifest SHA-256, Git status/diff/log). ZIP V1 và nguồn HW f806b22 được giữ nguyên. Source firmware canonical vẫn tại root; Backend và DoorGuard ở `backend/`, `snapdoor_app/`. Hai file Supabase Edge không credential được sao chép nguyên văn từ cây tham chiếu vào `supabase_ingress/` dưới nhãn DRAFT; Firebase ingress sạch chưa có source (chỉ credential local, không đọc/sao chép).

## Thay đổi phần mềm

- Backend: `eventSchema.js` ánh xạ payload firmware ISO UTC, `door_status`, `buzzer`, `notify_requested`, string `boot_id`, `uptime_ms`, `config_version`; từ chối ID/door/timestamp sai. Local store không seed event/heartbeat giả mặc định. ACK metadata chỉ nhận ảnh cùng provider, fallback đến provider có ảnh, trả 409 nếu `image_status=OK` mà ảnh thiếu. `fcm_dispatched=false` khi chưa có sender. Xóa demo password/device token mặc định, từ chối login khi chưa cấu hình, bỏ query-token auth và không in password. Thêm API/contract tests. Đây là Backend staging, chưa phải auth/Cloud production.
- DoorGuard: khi chưa có heartbeat hiển thị offline/chưa có dữ liệu; local mirror có nhãn local. Sửa Live screen `dispose()` không `setState()`. Thêm unit/widget tests cho offline, desired vs applied, metadata-only, Live fail closed và local Cloud label. Live vẫn chưa có capability provider, certificate pin, session lifecycle/5 API client; raw URL không được mở ẩn danh.
- Firmware giữ source 15.2B, không đổi primary, GPIO hoặc gate. `CLOUD_INTEGRATION_ENABLED=false`, `LIVE_CAMERA_ENABLED=false`, `BUZZER_LEVEL_VERIFIED=false`. Không nạp board, gọi Cloud thật, gửi FCM thật hay chạy migration.

## Kết quả chạy thực tế

| Phần | Kết quả | Bằng chứng |
|---|---:|---|
| Firmware `esp32cam`, `esp32cam_hw_test`, `esp32cam_live_test` | 3/3 build SUCCESS | `firmware_checks/build_*.log`, `build_live_test_retest.log` |
| Native / Mock / Adapter / Sync / Remote / QC | 155 + 27 + 10 + 8 + 9 + 19 = **228 PASS, 0 FAIL** | `firmware_checks/` |
| Backend npm test, local store/localhost | **7 PASS, 0 FAIL** | `backend_npm_test_final_06.log` |
| Flutter unit/widget | **7 PASS, 0 FAIL** | `flutter_test_final_05.log` |
| Flutter analyze | **0 issue**, exit 0 | `flutter_analyze_final_03.log` |
| Tổng host rows, không cộng trùng | **242 PASS, 0 FAIL** | workbook 14 sheet, công thức Summary 242/242 |
| Flutter APK debug | **FAIL môi trường**, thiếu dung lượng C tại `:app:mergeDebugNativeLibs` | `flutter_build_apk_debug_01.log` |
| 49 TC V1 + 32 TC Live nghiệm thu | **81 NOT RUN** | workbook Acceptance V1/Live |

`npm ci --no-audit --no-fund` exit 0 sau khi môi trường có quyền npm registry (`npm_ci_02.log`); lượt sandbox DNS ENOTFOUND được giữ. `npm test` trong sandbox lỗi loopback EACCES; lượt được phép dùng 127.0.0.1 và xóa các biến Cloud credential. `flutter doctor -v`: Flutter/Dart/Android SDK/JDK có, Android licenses còn thiếu. `flutter pub get` exit 0; 5 package bị lock lại theo SDK, không nâng hàng loạt. Flutter test đã từng phát hiện Live `dispose` exception (4 PASS/1 FAIL), đã sửa và kết thúc 7/7, gồm ca fixture Backend→App. Lượt test trên C bị disk full lúc copy compiler output; lượt cuối dùng Temp riêng trên D và PASS, thư mục tạm rỗng đã dọn. Debug APK build thất bại sau Gradle do C đầy; chỉ thư mục `snapdoor_app/build` tạo trong lượt này được dọn sau khi xác minh absolute path, log được giữ; không có APK PASS.

Profile isolation và traceability exit 0. `secret_scan.log`: 1.156 tracked filenames, 0 tên secret bị track, 0 private-key marker ở source an toàn; không mở hai credential local. ZIP V1 sạch: verifier PASS 576 manifest files, 372 source, secret scan, workbook lịch sử 195/49, CRC 578 members (`v1_zip_clean_verify.log`); SHA ZIP bất biến `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`. Historical Prompt 12.1 verifier exit 1 do assertion Bug Report cũ, giữ log riêng. `git diff --check` không có whitespace error (có warning line ending cũ).

## Gate

| Gate | Kết luận 15.2C | Điều kiện còn thiếu |
|---|---|---|
| SOFTWARE HOST INTEGRATION READY | **PARTIAL**: firmware/Backend/Flutter host tests xanh, interface đã đối chiếu | APK debug chưa build do disk; Firebase ingress sạch thiếu; contract Cloud/Live còn OPEN |
| INTEGRATION HANDOVER READY | **PARTIAL**: root source, snapshot, 12 hồ sơ, Excel và log đã sẵn | Cần source Firebase ingress sạch, contract Cloud/App/Security, môi trường build APK |
| PRODUCTION READY | **NO** | HW GPIO12/GC2145/OV2640/SD/heap/TLS/latency, Cloud thật, App device, FCM, Live security và 81 TC nghiệm thu chưa có bằng chứng |

Không tự duyệt phương án C hoặc đổi Firebase primary. Chi tiết schema, ACK, FCM, tài nguyên và sáu defect có retest tại `docs/integration/prompt15_2c/`. Nhóm Cloud/App/Product cần quyết định primary/replication/ACK/schema migration; Security chốt Live issuer/pin/revoke; HW xác minh GPIO12/camera/SD/tài nguyên; môi trường cần đủ dung lượng và Android licenses trước APK. Dừng tại gate 15.2C, chưa bắt đầu Independent QC 15.4.
