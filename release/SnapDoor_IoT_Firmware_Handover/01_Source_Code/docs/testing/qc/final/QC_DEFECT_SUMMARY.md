# Prompt 12.1 — Tóm tắt defect

| Nhóm | OPEN | RESOLVED | REOPENED | CLOSED | Tổng |
|---|---:|---:|---:|---:|---:|
| Product defect | 0 | 2 | 0 | 0 | 2 |
| Documentation defect | 1 | 0 | 0 | 0 | 1 |
| **Tổng** | **1** | **2** | **0** | **0** | **3** |

| Defect ID | Title | Module | Severity | Priority | State | Mức xác minh hiện tại |
|---|---|---|---|---|---|---|
| P09-DEF-01 | Pending ACK Recovery | PendingStore, SDStorage, SyncManager | Medium | P2 | RESOLVED | BUILD/NATIVE/MOCK, QC retest NATIVE; SD/FAT/Cloud thật NOT VERIFIED |
| P09-DEF-02 | Expired Command Execution | CommandManager, RemoteControl, NetworkRuntime, EventRuntime, CaptureWorker | Medium | P2 | RESOLVED | BUILD/NATIVE/MOCK, QC retest NATIVE; GPIO/camera/FreeRTOS thật NOT VERIFIED |
| QC-DOC-01 | Outdated Workspace Path | Documentation | Low | P3 | OPEN | Văn bản hiện hành đối chiếu trực tiếp; chưa sửa/retest |

Không có product defect mới hay REOPENED được xác nhận ở Prompt 12. `RESOLVED` không đồng nghĩa `CLOSED` hoặc nghiệm thu. Hồ sơ Expected/Actual/Steps/bằng chứng ở `QC_BUG_REPORT_DETAILS.md`; risk và blocker là danh sách riêng. Mẫu `Bug_Report(5).xlsx` thiếu nên chưa tạo Excel chính thức.
