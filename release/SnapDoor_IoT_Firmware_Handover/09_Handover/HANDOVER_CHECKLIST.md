# Checklist bàn giao Prompt 13

Điền tên người, ngày và liên kết minh chứng khi từng nhóm tiếp nhận. `READY` dưới đây nghĩa là **có tài liệu/source để bắt đầu**, không có nghĩa TC nghiệm thu PASS.

| Hạng mục | Trạng thái 05/12/2026 | Người tiếp nhận / minh chứng cần bổ sung |
|---|---|---|
| Source và `platformio.ini` mở bằng VS Code/PlatformIO; dependency được khai báo | READY tại workspace hiện tại | Nhóm SW chạy lại build trên máy nhận, lưu tool versions/log. |
| Build production và `esp32cam_hw_test`, Native/Mock/QC harness | READY ở mức BUILD/NATIVE/MOCK: hai build exit 0, 195/195 host test; xem báo cáo và `artifacts/handover/prompt13/` | Nhóm SW kiểm log/exit code trên máy nhận; old snapshot verifier exit 1 vì bảy hash P13 hợp lệ. |
| Hướng dẫn nạp, Serial 115200 và DIAG độc lập Cloud | READY bằng tài liệu/source; board NOT RUN | Nhóm HW xác nhận board/COM/nguồn, upload khi được phép, lưu log. |
| MC-38 GPIO13, SD 1-bit, camera/PSRAM, UPS | BLOCKED chờ phần cứng | Nhóm HW dùng [HARDWARE_TEST_GUIDE.md](../01_Source_Code/docs/handover/HARDWARE_TEST_GUIDE.md), đo thật. |
| GPIO12 và còi | BLOCKED, `BUZZER_LEVEL_VERIFIED=false` | Nhóm HW xác minh strap, driver 3,3V, active level; xin duyệt trước khi mở khóa. |
| Wi-Fi 2,4 GHz/NTP | READY về hướng dẫn; board NOT RUN | Nhóm HW điền secret cục bộ, thử AP và giờ UTC. |
| Firebase/Supabase staging, CA/token/device ID/schema | BLOCKED, contract DRAFT; 28 mục chưa bàn giao | Nhóm Cloud/App trả lời [CLOUD_INTEGRATION_REQUEST.md](../01_Source_Code/docs/CLOUD_INTEGRATION_REQUEST.md) và chốt identity. |
| Caller production `configureCloud()` và Cloud/App E2E | BLOCKED, consumer fail closed | Nhóm SW tích hợp sau duyệt contract; Cloud/App xác nhận ACK/ACL/FCM/merge. |
| QC-DOC-01 | OPEN một phần: D-001 đã thay thế, `CLAUDE.md` còn D: | Người có quyền sửa `CLAUDE.md` hoặc QC chốt cách xử lý; QC retest. |
| Mẫu `Bug_Report(5).xlsx` | TEMPLATE MISSING nếu chưa xuất hiện | QC cung cấp mẫu; giữ hồ sơ Markdown Prompt 12.1. |
| 49 TC gốc | 49 NOT RUN | HW/Cloud/App phối hợp chạy từng TC đúng tiền điều kiện; file kết quả riêng. |
| P09-DEF-01/P09-DEF-02 | RESOLVED mức BUILD/NATIVE/MOCK | QC xác nhận close khi có bằng chứng mức HW/Cloud cần thiết. |
| Gate Prompt 13 | Chờ người dùng xem báo cáo | Chưa chuyển Prompt 14/đóng gói release. |

Trước khi trao source: giữ `include/secrets.h` ở máy riêng; kiểm `git check-ignore include/secrets.h`, `git ls-files include/secrets.h`, `git diff --check`; không gửi `.pio/`, cache, file test cá nhân, token/log có bí mật. Sao lưu bản kết quả mới và ghi hash manifest ở [RELEASE_MANIFEST.md](../01_Source_Code/docs/handover/RELEASE_MANIFEST.md). Không sửa tài liệu Word/PPTX/Excel gốc, không reset/clean/commit/push tự động.
