# Prompt 12 — Release readiness

| Gate | Trạng thái | Bằng chứng | Điều kiện còn thiếu / hành động |
|---|---|---|---|
| SOURCE READY | PROVISIONAL | Source hiện tại build/test được; QC không sửa mã | Working tree dirty, chưa có release snapshot, D-008/O-007 và API contract còn mở; QC-DOC-01. |
| BUILD READY | VERIFIED (build) | Hai profile SUCCESS, `build_*.log`; bin production 1.140.160 B | Boot/driver board chưa kiểm. |
| NATIVE READY | VERIFIED (host logic) | 122/122 + QC 19/19 | Không suy sang FreeRTOS/SD/NVS thật. |
| MOCK READY | VERIFIED (localhost draft) | 54/54 | Contract Cloud/App production chưa duyệt. |
| QC READY | PROVISIONAL | Rà soát 15 FR/9 NFR/49 TC, retest NATIVE; báo cáo này | Chưa fault inject mọi cutpoint/long stress/board; tài liệu thiếu. |
| HARDWARE READY | BLOCKED | Không có HW test | Board, GPIO12/13, camera/PSRAM, SD, NVS, UPS và nguồn an toàn. |
| CLOUD READY | BLOCKED | Chỉ Mock | Firebase/Supabase staging, CA/token/ID/schema/ACK/upsert/private bucket. |
| APP READY | BLOCKED | Không có App test | DoorGuard, FCM, quyền ảnh, desired/applied, offline/dedup. |
| END-TO-END READY | BLOCKED | 49/49 TC nghiệm thu NOT RUN | Board→Cloud→App, reboot/power-loss, t0–t4. |
| PRODUCTION READY | BLOCKED | Chỉ BUILD/NATIVE/MOCK | HW/CLOUD/APP/E2E và quyết định OPEN/PROVISIONAL cần xác nhận. |

Đề xuất gate: nhóm duyệt kết quả Prompt 12; cung cấp mẫu Bug Report cho Prompt 12.1 nếu muốn lập Excel chính thức. Tiếp theo cần chốt D-008/D-018/D-019/O-007 và contract/ID, sau đó thực hiện checklist HW/E2E với quyền riêng. Không tự chuyển 49 TC thành PASS.
