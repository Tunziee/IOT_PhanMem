# Prompt 15.2B — Firmware, Hardware, Cloud & App Integration Merge

Ngày 05/12/2026 · Workspace chính `<WORKSPACE>` · Kết luận **SAFE MERGE PARTIAL; SOFTWARE INTEGRATION MERGE COMPLETE chưa đạt** do hợp đồng Cloud/App và bằng chứng HW còn thiếu. Giữ Live production, GPIO12 và Cloud provisioning mặc định khóa. Prompt 15.3 host đã được thực hiện trước khi nhận prompt 15.2B; workbook 15.3 là hồ sơ lịch sử, lượt merge có log riêng.

## Tiếp nhận và bảo toàn

Git ban đầu: HEAD `591fa6c`, branch `update/firmware-and-live-camera`; remote `origin` `iathinh123/IoT_Project`, `tunziee` `Tunziee/IOT_PhanMem`, HW commit tham chiếu `f806b22`. Đường `D:\IOT\KLTN_iot\...` không tồn tại; bản C dưới `IOT_PhanMem-main/.../01_Source_Code/` trong root. Snapshot trước sửa `artifacts/integration/prompt15_2b/prechange/` gồm Git status/diff/log/remote, manifest SHA-256 và ZIP 127 source/docs file đã loại tên secret/key/credential. Không reset/clean/commit/push, không sửa nguồn C hoặc V1 ZIP.

ZIP V1 SHA-256 bất biến `11DDE5C273C149CFAC50A445360F7C26F1F56A4D0EEA97A7D1CB1B9257355B06`. Thư mục release local có thêm hai file secret bị ignore ngoài manifest; verifier trực tiếp exit 1. Không đọc/xóa/copy chúng. Verifier trên bản giải nén sạch từ ZIP gốc PASS 576 data manifest, 372 source, workbook 195+49 NOT RUN, evidence, secret scan và CRC 578 members. Xem `SECURITY_REVIEW.md` và log `v1_release_clean_verify.log`.

## Đối chiếu ba chiều và merge firmware

Đã đối chiếu đủ **13/13 file** A=V1 release, B=root V1.1, C=HW f806b22. `FIRMWARE_THREE_WAY_DIFF.md`, `three_way_hashes.csv` và từng `diff_*.txt` ghi xung đột logic, không dùng kết quả Git merge làm quyết định nghiệp vụ. Root tiếp tục là firmware canonical.

- Camera: giữ OV2640 JPEG; thêm fallback GC2145 RGB565→`frame2jpg` quality80 PROVISIONAL. Driver framebuffer trả trước khi sender thấy JPEG software; JPEG malloc được `CameraFrame` free một lần. EventRuntime vẫn owner duy nhất, Door→Remote→Live giữ nguyên. HW GC2145/heap/latency NOT RUN.
- MH-FMD: nhận Active-LOW, High-Z khi off/boot, OUTPUT LOW khi on, nhưng `BUZZER_LEVEL_VERIFIED=false`; không tự phát còi, không auto Armed, không coi rút/cắm GPIO12 là giải pháp. GPIO13/12 không đổi.
- Cloud: `CloudEndpoint.base_path`, parser chỉ HTTPS port443 với host/path sạch, prefix cho event image/metadata/config/command/ACK/heartbeat, static host/path lifetime và identity match. Caller `configureCloud()` có điều kiện, **`CLOUD_INTEGRATION_ENABLED=false`** cho tới khi contract primary/secondary, CA/token/device ID và ACK được duyệt. Không dùng Cloud thật.
- NTP: thêm hai server dự phòng; giữ trusted UTC. Không nhận bản HW gán `tls_time_valid=wifi_connected`, không tăng TLS handshake timeout/header/network stack chưa đo, không `setInsecure()`.
- Hardware test: giữ DIAG HELP/STATUS/SD/CAMERA/CAM_SD/BUZZER_TIMER/BUZZER; không nhận DIAG Cloud upload và Serial base64 ảnh thiếu gate. SD_MMC 1-bit/Pending/ACK/quarantine/replay giữ nguyên dù thẻ chưa gắn.

Chi tiết thay đổi file và phần C bị từ chối ở `FIRMWARE_MERGE_MANIFEST.md`, `HARDWARE_GC2145_INTEGRATION.md`, `BUZZER_GPIO12_SAFETY_REVIEW.md`.

## Cloud, schema và DoorGuard

Supabase Edge C ghi bucket `door-images`/table `snapdoor_events`, trả `provider=supabase` 200 rồi `EdgeRuntime.waitUntil()` chuyển Firebase. ACK đó **không** chứng minh Firebase durable; forward thất bại có thể không được ESP biết. Root giữ Firebase→Supabase→microSD và yêu cầu ACK đúng provider/ID/ảnh+metadata. Root Backend đọc bảng `events` và gộp theo event ID, trong khi C schema `snapdoor_events` khác; `boot_id` string firmware thành null trong C bigint, timestamp string↔number, `door_status`/`buzzer`/`image_path` khác tên/ý nghĩa. Đây là DRAFT quyết định I-05, không sửa database/Edge thật. Xem `CLOUD_ARCHITECTURE_COMPARISON.md`, `API_SCHEMA_COMPATIBILITY.md`.

DoorGuard Live screen C nhận `stream_url`, mặc định HTTP, tự GET không capability/Auth/pin/Start/Stop. Root App đã bỏ autostart/default HTTP và fail closed raw URL flow; không tuyên bố đã tích hợp Live. Cần Cloud/App/Security cấp issuer, quyền, pin/rotation, revoke proof và nối 5 HTTPS local API cùng multipart parsing. Xem `DOORGUARD_LIVE_INTEGRATION.md`.

## Build, test, defect

Lệnh hồi quy cuối:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/handover/run_checks.ps1 -LogDir artifacts/integration/prompt15_2b/final_verified_checks
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e esp32cam_live_test
```

Ba profile **SUCCESS**. Native **155/155 PASS** (152 của P15.3 + 3 test URL/base_path/Remote mới); Mock Cloud27, Adapter10, Sync8, Remote9 = **54/54 PASS**; QC19/19; tổng **228/228 host PASS, 0 FAIL**. Profile isolation/traceability exit0. Historical verifier P12.1 exit1 ở assertion Bug Report cũ, log giữ nguyên; V1 ZIP clean verifier PASS. Lượt đầu merge build ESP lỗi cú pháp aggregate C++11; đã sửa và lưu before/after logs. `INTEGRATION_TEST_REPORT.md` ghi lệnh, số và resource: RAM tĩnh tăng **8.032 B** ở cả ba profile; Flash/bin tăng khoảng 11–12 KiB. Không suy FPS/heap/latency từ số linker.

`backend` node syntax check exit0, nhưng `npm test` exit1 do thiếu local `express`, 0 PASS. Flutter SDK có nhưng thiếu `.dart_tool/package_config.json`/deps, `flutter analyze/pub get --offline` không hoàn tất trong sandbox; `dart analyze` fail resolve Flutter/http. **Không có Backend/Flutter test PASS** trong phiên này. Board GC2145, điện áp GPIO12, SD, Cloud/App và 81 TC nghiệm thu **NOT RUN**. Defect/bằng chứng ở `INTEGRATION_DEFECTS.md`; đây không phải kết quả giả.

## Gate và việc cần nhóm xác nhận

`SOFTWARE INTEGRATION MERGE COMPLETE` **chưa đạt**: cần Cloud/App thống nhất primary/secondary/ACK thật, schema/migration/historical dedup, device identity/URL/CA/token, Live capability+pin+revoke; HW kiểm GC2145/OV2640, GPIO12 driver/boot/5 V, microSD, PSRAM/CPU/heap/stack/event latency/TLS; Backend/Flutter CI chạy đủ dependency. `CLOUD_INTEGRATION_ENABLED`, `LIVE_CAMERA_ENABLED`, `BUZZER_LEVEL_VERIFIED` giữ false. Sau khi có contract và bằng chứng, chạy lại ba build, toàn bộ 228 host test và test tích hợp/HW liên quan trên firmware sau merge, rồi nhóm đánh giá gate. Không chuyển 49 TC V1 hoặc 32 TC Live sang PASS. Dừng tại gate 15.2B; không tự bắt đầu Independent QC 15.4.
