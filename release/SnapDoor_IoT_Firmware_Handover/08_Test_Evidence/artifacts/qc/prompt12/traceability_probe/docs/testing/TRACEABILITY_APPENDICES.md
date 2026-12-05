## 5. Đối chiếu thực thi Prompt 09

- `python -I scripts/gen_traceability.py`: 49 TC, 15 FR; FR14 chỉ 1 TC; 5 TC chỉ NFR. Bản 49 hàng đọc trực tiếp Excel và ghi Precondition/Expected nguyên văn: `docs/testing/PROMPT09_49_TC_EVIDENCE.md`.
- Mức thành phần đã chạy: BUILD production/HW profile; NATIVE 112/112; Mock Server 27/27; Adapter 10/10; Sync 8/8; Remote 9/9. 49 TC nghiệm thu vẫn NOT RUN vì thiếu board, staging Cloud/App và quyết định còn OPEN/PROVISIONAL.
- FR10/FR15: fault injection xác nhận P09-DEF-01 (marker ACK dở); FR12: static review xác nhận P09-DEF-02 (lệnh quá hạn khi chờ queue). Đây không phải kết quả FAIL của Steps Excel trên HW.
- NFR01/NFR08 chưa đo t0–t4; NFR03 chưa đo heap/PSRAM/stack/queue trên board; NFR06/NFR09 chưa kiểm chứng TLS/token/bucket/ảnh thật. Xem checklist `docs/testing/PROMPT09_HW_E2E_CHECKLIST.md`.

## 6. Đối chiếu Prompt 10 — Final Audit

- Generator được chạy lại: 49 TC, 15 FR; evidence generator xác nhận 49 dòng trace và hash Excel gốc, log `artifacts/test_logs/traceability_prompt10.log`, `artifacts/test_logs/evidence_prompt10.log`. Sau generator, phụ lục đối chiếu P09/P10 được ghi lại vì generator tạo lại toàn bộ tài liệu này.
- Regression mới: build hai profile SUCCESS, Native 112/112, Mock Server 27/27, Adapter 10/10, Sync 8/8, Remote 9/9. Bằng chứng chỉ ở mức BUILD/NATIVE/MOCK. 49/49 TC nghiệm thu giữ **NOT RUN**, không suy ra PASS/FAIL từ Mock hoặc test thành phần.
- FR10/FR15 liên quan P09-DEF-01: Native fault injection tái hiện trạng thái ACK cục bộ bị kẹt; FR12 liên quan P09-DEF-02: đường mã thiếu kiểm expiry trước side effect. Cả hai defect OPEN, chưa có kiểm thử HW/Cloud/App chứng minh hành vi thực tế.
- FR14 chỉ có TC_APP_001; NFR01/NFR08 chưa đo t0–t4, NFR03 chưa profiling trên board, NFR06/NFR09 chưa kiểm TLS/token/bucket/App thật. Chưa đủ điều kiện release production; xem `docs/reports/PROMPT10_FINAL_AUDIT_REPORT.md`.

## 7. Đối chiếu Prompt 11 — Bug Fixing

- FR10/FR15, TC_SYNC_001/002/004 và TC_SD_004: P09-DEF-01 được sửa ở mức code/Native bằng marker `.ack.tmp`, readback, quarantine marker hỏng sau ACK Cloud mới hợp lệ; không xóa `.ready`/JPEG/JSON. Xem `docs/reports/PROMPT11_BUG_FIX_REPORT.md` cho log thực tế. Mất điện trên SD thật chưa kiểm chứng.
- FR12, TC_CMD_001/002: P09-DEF-02 được sửa ở mức code/Native bằng deadline UTC và monotonic qua control/capture queue, kiểm lại trước side effect; Cloud/board/App thật còn BLOCKED. O-007 và D-019 vẫn PROVISIONAL/OPEN.
- Các bằng chứng Prompt 09/10 ở trên là lịch sử, không đổi thành kết quả nghiệm thu. 49/49 TC Excel vẫn NOT RUN; không có PASS/FAIL nghiệm thu từ Build/Native/Mock.
