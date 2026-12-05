# Biên bản bàn giao phần mềm SnapDoor IoT

- Phiên bản: Prompt 14 Integration Firmware Handover, 2026-12-05 12:47:29 +07; HEAD `c2e9b35300b376ad5626a937629b3b3bab9bc353` cộng working tree theo source manifest.
- Sản phẩm: source PlatformIO, hai firmware bin cùng bootloader/partition từ build, hướng dẫn HW/Cloud/App, 49 TC gốc, workbook 195 bài, Bug Report, log, manifest/hash.
- Kiểm thử phần mềm: 122 Native + 27 Mock Server + 10 Cloud Adapter + 8 SyncManager + 9 Remote Control + 19 Independent QC = 195/195 PASS trên máy phát triển. DIAG mới chưa QC độc lập trên board.
- Defect: P09-DEF-01 và P09-DEF-02 Medium/P2/RESOLVED (BUILD/NATIVE/MOCK), chưa CLOSED; QC-DOC-01 Low/P3/OPEN một phần.
- Chức năng: sensor/debounce/FSM, cấu hình Arm/Disarm, camera/SD, queue/worker, Wi-Fi/NTP/TLS, adapters, failover Firebase → Supabase → microSD, Pending sync, remote config/command/heartbeat, DIAG riêng HW profile.
- Đang khóa/chưa tích hợp: GPIO12 khi chưa xác minh; Cloud production caller/provisioning; Durable Outbox; chính sách OPEN/PROVISIONAL. Firmware production chưa nghiệm thu.
- Nhóm phần mềm: duy trì source, giải thích log/contract, điều tra lỗi có bằng chứng, hồi quy sau thay đổi.
- Nhóm phần cứng: xác minh nguồn, pinout, strap GPIO12/13, camera/PSRAM/SD/UPS; nạp HW profile và ghi log DIAG; không tự đổi GPIO.
- Nhóm Cloud & App: trả lời 28 mục Cloud request, xác nhận identity, ingress độc lập, CA/token/ACK/dedup/FCM/private image; triển khai backend và DoorGuard.
- Nhóm QC: thực hiện 49 TC khi đủ môi trường, lưu Actual/log/ảnh/đo; retest defect trên board/Cloud/App và chỉ CLOSED theo bằng chứng.
- Gửi lỗi về nhóm phần mềm kèm phiên bản/hash, môi trường, bước tái hiện, Expected/Actual, log thô, ảnh và thông tin nguồn/đấu nối khi liên quan.
- Chưa xác minh: board/linh kiện, tải nguồn, GPIO12, Cloud/App thật, 49 TC; staging build cùng máy không phải kiểm tra máy thứ hai.

Người bàn giao: ____________________  Ngày: __________  Chữ ký: __________

Người tiếp nhận: ____________________  Nhóm: __________  Ngày: __________  Chữ ký: __________
