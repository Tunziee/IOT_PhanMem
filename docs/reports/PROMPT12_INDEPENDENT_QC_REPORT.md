# Prompt 12 — Independent QC Testing SnapDoor IoT

Ngày 05/12/2026, Asia/Saigon. QC độc lập trên workspace `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`; không sửa mã sản phẩm, không upload board, không dùng Cloud/App thật. Bằng chứng và chi tiết ở `docs/testing/qc/`; log mới ở `artifacts/qc/prompt12/`.

1. **Phạm vi:** review yêu cầu, 49 TC, source, BUILD/NATIVE/MOCK, retest P09, fault injection QC, bảo mật tĩnh và release readiness. Backend/App chỉ đánh giá phụ thuộc.
2. **Phiên bản:** Git HEAD `c2e9b35300b376ad5626a937629b3b3bab9bc353` cộng working tree dirty trước QC; snapshot hash source `source_before.csv`. Không coi HEAD một mình là phiên bản đầy đủ.
3. **Môi trường:** Windows/PowerShell, PlatformIO 6.2.0, Python 3.12.10, WinLibs GCC 16.2.0; Mock localhost. PIO dùng executable trong user profile vì không có trên PATH. Lần chạy sandbox đầu bị cache permission, rerun hợp lệ thành công.
4. **Phương pháp:** đọc docx thiết kế (bản trích 14 mục), Excel gốc bằng typed reader, pptx bản trích bổ sung, mã/test/tài liệu; chạy lại suite và tạo harness QC riêng. Không dùng log P11 để xác nhận PASS.
5. **Yêu cầu:** 15/15 FR, 9/9 NFR có mapping source/TC trong `QC_REQUIREMENT_COVERAGE.md`; mức B/N/M chỉ là thành phần. FR14 phủ mỏng; NFR01/03/06/08 thiếu đo/kiểm thực.
6. **11 module:** DoorSensor, Buzzer, ConfigManager, Camera, SDStorage, EventManager, WiFiManager, FirebaseService, SupabaseService, SyncManager, CommandManager đều có source và build/link; Native/Mock phủ logic theo bảng coverage. Không module nào có HW/Cloud production verification. Các lớp hỗ trợ AlarmPolicy, DoorSensorCore, BuzzerTimer, CameraFrame, PendingStore/Codec/Repository, EventRuntime, CaptureWorker, NetworkRuntime, TimeService, HttpsTransport/TlsWire, NVS stores, `main.cpp`, `models.h`, `config.h` được rà đường thực thi và rủi ro trong `QC_DEFECT_LIST.md`.
7. **Build:** production và HW test profile đều exit 0; log `build_esp32cam.log`, `build_hw_test.log`.
8. **Native:** 122/122, exit 0; chạy riêng storage 17/17, sync 18/18, remote 16/16, event pipeline 14/14.
9. **Mock/Integration:** Server 27/27, Adapter 10/10, Sync 8/8, Remote 9/9 = 54/54, tất cả exit 0.
10. **Test QC mới:** harness `qc/prompt12/qc_faults.cpp` 19/19: marker quarantine hết 16 slot, payload không đổi, readback lỗi sau rename rồi reboot, conflict provider, expiry UTC/monotonic/rollover/rollback/device/policy/duplicate. Fake FS/ledger, không phải FAT/NVS thật.
11. **Negative/boundary:** giới hạn thực từ `config.h`: JPEG 512 KiB, metadata 2048 B, HTTP response 4096 B, còi 1–60 s, ledger/quarantine 16, queue event 8/remote 1. Suite Native hiện hữu phủ nhiều biên; QC mới xác nhận quarantine 16 và deadline. Chưa tái tạo độc lập mọi 0/1/60/61, 15/16/17, JSON/HTTP malformed hoặc queue concurrency, nên không tuyên bố phủ hết.
12. **Fault injection:** QC trực tiếp tạo corrupt `.ack`, lấp 16 slot, fail lần đọc sau rename; source/Native hiện hữu phủ partial temp, rename/full/readback. Không mô phỏng mọi reset cutpoint, lỗi lặp dài hạn hoặc power-loss vật lý.
13. **Security:** grep source không thấy gọi `setInsecure()` hoặc HTTP plaintext production; `TlsWire` dùng CA/host, `HttpsTransport` yêu cầu time/CA. `include/secrets.h` vắng và được ignore; không thấy service account/FCM admin/service_role trong firmware. Đây là static evidence, không chứng minh TLS ESP32/ACL/bucket/token rotation/App authorization.
14. **P09-DEF-01:** PASS retest NATIVE cho các cutpoint đã chạy; giữ RESOLVED, chưa CLOSED tổng thể. Chi tiết `QC_RETEST_REPORT.md`.
15. **P09-DEF-02:** PASS retest NATIVE cho decision/guard; giữ RESOLVED, chưa CLOSED tổng thể. Capture đã vào driver, quyền lúc Disarmed/O-007 chưa duyệt.
16. **Defect mới:** 0 product defect mới được xác nhận. `QC-DOC-01` Low/P3 OPEN: đường dẫn cũ `D:\DoAn_IoT` trong chỉ dẫn/tài liệu, trong khi workspace đã chuyển sang C:.
17. **Defect REOPENED:** 0; không có bằng chứng tái hiện P09-DEF-01/02 trong QC đã chạy.
18. **Rủi ro:** ledger/quarantine 16, `.blocked` corruption, Cloud-first power loss, raw pointer CloudEndpoint, duplicate xuyên Cloud, DNS/TLS blocking, queue/completion overflow, heartbeat starvation và Disarmed capture in-flight. Phân loại tại `QC_DEFECT_LIST.md`; chưa quy thành bug.
19. **49 TC:** workbook gốc có 49 ID duy nhất, đúng 7 cột; bản QC `QC_49_TC_RESULTS.md` giữ 5 cột định nghĩa, Actual trống, **49 NOT RUN**. Không có PASS nghiệm thu từ Native/Mock.
20. **Coverage:** `QC_REQUIREMENT_COVERAGE.md` đối chiếu từng FR/NFR, module, TC, bằng chứng, gap, điều kiện nghiệm thu; D-008/D15/D19/D20/D21/D22 còn OPEN/PROVISIONAL.
21. **Regression:** 11 lệnh yêu cầu đều exit 0 trong `results.json`, từng log riêng trong `artifacts/qc/prompt12/`; traceability generator chạy trên bản sao, hash output khớp tài liệu hiện tại.
22. **Tài nguyên:** RAM tĩnh/Flash/bin production 54.888/1.133.577/1.140.160 B; HW profile 55.152/1.133.997/1.140.576 B. Runtime heap/stack/PSRAM NOT VERIFIED.
23. **Blocker:** thiếu board/SD/UPS/GPIO verification; Cloud staging, CA/token/ID/schema và caller `configureCloud()`; FCM/App; báo cáo Cloud/App docx và mẫu `Bug_Report(5).xlsx` không có trong workspace.
24. **Release:** BUILD/NATIVE/MOCK VERIFIED trong phạm vi host; SOURCE/QC PROVISIONAL; HARDWARE/CLOUD/APP/E2E/PRODUCTION BLOCKED. Ma trận `QC_RELEASE_READINESS.md`.
25. **Bước tiếp:** dừng ở gate Prompt 12 để người dùng đánh giá. Nếu tiếp tục, chốt quyết định và contract còn mở, cung cấp mẫu Bug Report cho Prompt 12.1, rồi thực hiện HW/Cloud/App/E2E riêng khi được cho phép. Không tự sửa mã hoặc lập Excel theo mẫu chưa có.

## Bảo toàn hiện trạng

Trước QC: HEAD như trên; `git status --short` có 15 file tracked thay đổi (gồm rename test) và nhiều untracked từ P02–P11, `git diff --stat` 984 insertions/340 deletions. SHA-256 workbook `8c41e154b902788993ce3ada8045f5ba2b8dcccdf310e0a682c99691eef21b96`. Kết quả so sánh hash source/test sau QC và workbook được ghi trong `artifacts/qc/prompt12/integrity_after.txt`. QC chỉ thêm `qc/prompt12/`, `docs/testing/qc/`, báo cáo này, log/artifact và cập nhật trạng thái Prompt 12; không reset/clean/commit/push.
