# Prompt 12 — Defect, rủi ro và blocker

## Product defect đã xác nhận trong phiên QC

Không có product defect **mới** được chứng minh bằng source hoặc test tái hiện ở mức đã chạy. Điều này không chứng minh firmware không còn lỗi. P09-DEF-01/P09-DEF-02 không tái hiện trong fault injection QC; giữ `RESOLVED` theo phạm vi NATIVE/MOCK, không chuyển `CLOSED` tổng thể và không `REOPENED`.

## Lỗi tài liệu được xác nhận

| ID | Mô tả / module / liên quan | Expected / Actual / bước tái hiện | Severity / Priority / State | Bằng chứng / đề xuất |
|---|---|---|---|---|
| QC-DOC-01 | Đường dẫn workspace cũ trong chỉ dẫn **đang dùng** `CLAUDE.md:10` và quyết định D-001 vẫn `ACCEPTED` tại `docs/DECISIONS.md:15`; ảnh hưởng tái tạo môi trường, không đổi FR/TC | Môi trường: workspace Windows hiện tại. Precondition: dùng chỉ dẫn dự án để tìm workspace. Expected theo `AGENTS.md:10`: `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`. Actual hai chỉ dẫn hiện hành vẫn nêu `D:\DoAn_IoT`. Bước tái hiện: đối chiếu các dòng này. | Low / P3 / OPEN (documentation) | `AGENTS.md:10`, `CLAUDE.md:10`, `docs/DECISIONS.md:15`. Đề xuất: khi được phép cập nhật chỉ dẫn hiện hành/đánh dấu D-001 đã được thay thế, giữ nguyên lịch sử. `SOURCE_CONFLICTS.md` D16 và báo cáo PRE mô tả bối cảnh lịch sử đúng, không tính là vị trí lỗi. |

## Design limitation / risk (chưa xác nhận product defect)

| ID/liên quan | Phân loại | Bằng chứng và điều kiện cần kiểm |
|---|---|---|
| R-48 / FR12 | Giới hạn thiết kế | Ledger 16 slot không eviction; sau 16 ID mới từ chối có kiểm soát. Cần chính sách retention/TTL và đo NVS wear. |
| R-44 / FR10/15 | Rủi ro dữ liệu | Quarantine 16 slot; QC xác nhận `NoSpace` fail closed khi đầy. `.blocked` hỏng và FAT rename/power loss cần SD thật/quyết định D-018/P-030. |
| R-20 / FR07–10 | Rủi ro dữ liệu | Cloud-first có cửa sổ mất điện trước khi lưu SD; O-003 Durable Outbox vẫn tắt. |
| O-006 / FR10 | Rủi ro tích hợp | Mất ACK có thể tạo bản ghi ở cả hai Cloud; App/backend dedup chưa có bằng chứng. |
| R-49/R-52 / FR12 | Rủi ro runtime/quyền | Queue timing và capture đã vào camera driver khi deadline/Disarm thay đổi; O-007 chưa duyệt. |
| NFR02/03 | Rủi ro tài nguyên | `NetworkRuntime::reserve/submit` chờ `portMAX_DELAY`; DNS/TLS/socket có thể kéo dài. Chưa đo starvation/deadlock/heap/stack trên FreeRTOS. |
| CloudEndpoint / FR07–14 | Rủi ro lifetime | `CloudEndpoint` giữ `const char*` raw pointer; hiện `configureCloud()` không có caller production nên chưa có dangling pointer ở runtime. Caller tương lai cần ownership ổn định. |
| Event queue / FR02 | Rủi ro tải | Queue hữu hạn 8, remote capture 1 và completion queue 1; có bộ đếm/log overflow nhưng chưa stress trên board. |

## Integration blocker / environment / test gap

- Production không có caller `configureCloud()`; `include/secrets.h` vắng, Wi-Fi Unconfigured; local MAC ID chưa đồng nhất Cloud device ID. Không coi đây là defect mới khi provisioning/contract chưa được bàn giao.
- Chưa board, GPIO12/13 mức/driver, SD 1-bit, camera/PSRAM, UPS, NVS, Cloud staging/CA/token/schema/FCM/App. 28 thông tin Cloud/App ở `docs/CLOUD_INTEGRATION_REQUEST.md` vẫn chưa có/chưa chốt.
- `Bug_Report(5).xlsx` và báo cáo triển khai Cloud/App docx không có trong workspace. Prompt 12.1 theo mẫu Excel chưa thực hiện; hồ sơ QC-DOC-01 ở đây đủ dữ liệu nguồn sơ bộ, chưa tự thay đổi mẫu.
- Lần chạy PIO trong sandbox bị lỗi cache permission; rerun trong môi trường có quyền truy cập cache exit 0. Phân loại environment issue, không phải product defect.

## Retest tài liệu Prompt 13 (05/12/2026)

`docs/DECISIONS.md` nay ghi D-001 là đường dẫn lịch sử đã bị D-015 thay thế; hướng dẫn bàn giao dùng root tương đối. `AGENTS.md` tiếp tục ghi workspace C: hiện tại. `CLAUDE.md:10` vẫn là đường D: và được giữ nguyên theo AGENTS, nên **QC-DOC-01 OPEN một phần**, chưa CLOSED; QC cần retest lại sau khi có quyền cập nhật chỉ dẫn này. Đây là đối chiếu tài liệu, không phải chứng nhận build/HW.
