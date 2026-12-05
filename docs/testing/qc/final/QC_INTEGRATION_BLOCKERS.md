# Prompt 12.1 — Blocker tích hợp và nghiệm thu

| Nhóm | Blocker hiện tại | Tác động / điều kiện tháo gỡ |
|---|---|---|
| HW | Chưa có board/COM, xác minh GPIO12 strap/driver/active level, GPIO13/MC-38 và SD D3, OV2640/PSRAM, SD_MMC 1-bit, NVS, nguồn/UPS | Không nạp board, phát còi/chụp ảnh hoặc chấm HW PASS. Theo `docs/HARDWARE_VERIFICATION_CHECKLIST.md` khi có quyền và thiết bị an toàn. |
| Cloud provisioning | Chưa có Firebase/Supabase ingress staging độc lập, CA PEM, token tối thiểu, schema/ACK/upsert; production không có caller `configureCloud()` | Không thể xác nhận upload/fallback/replay với Cloud thật. `docs/CLOUD_INTEGRATION_REQUEST.md` còn 28 mục chưa có/chưa chốt. |
| Device identity | Local MAC-derived ID chưa có ánh xạ/chốt với Cloud `device_id` | `readyFor()`/command identity có thể fail closed; cần contract và provisioning. |
| App/FCM | Chưa có backend FCM, private bucket/ACL, DoorGuard desired/applied/offline/dedup | Không thể chấm TC_APP_001/002, quyền ảnh hoặc E2E PASS. |
| TC nghiệm thu | 49/49 NOT RUN trong Excel và bản QC riêng | BUILD/NATIVE/MOCK không thay thế các bước HW/CLOUD/APP; TC_ENV_001 cũng chưa upload/boot. |
| Mẫu Bug Report | `Bug_Report(5).xlsx` không thấy trong workspace và `docs/reference/` | `SnapDoor_IoT_Bug_Report.xlsx` **BLOCKED**. Cần đúng file mẫu để kiểm sheet/cột/style/validation/công thức và tạo bản sao, không dùng workbook tự chế. |
| Tài liệu Cloud/App | `SnapDoor_IoT_Bao_Cao_Trien_Khai_Cloud_App.docx` không có trong workspace | Không thể đối chiếu triển khai Cloud/App; không dựng tài liệu thay thế. |

Các mục trên là blocker/điều kiện bên ngoài hoặc phụ thuộc tích hợp, không tự ghi là product defect.
