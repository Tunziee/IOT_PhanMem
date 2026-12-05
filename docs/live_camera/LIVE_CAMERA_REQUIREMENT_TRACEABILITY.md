# Prompt 15.3 — Traceability kiểm thử V1.1

Workbook `testing/SnapDoor_IoT_V1.1_Software_Test_Results.xlsx` có một dòng cho từng test host và từng TC nghiệm thu, sheet `Traceability` giữ 81 ID. Nguồn V1 gốc `docs/reference/TestCase_SnapDoor_IoT.xlsx` (49 dòng, 7 cột) và `LIVE_CAMERA_TEST_CASES.md` (32 TC) không sửa.

| Nhóm yêu cầu / TC | Bằng chứng thành phần | Trạng thái nghiệm thu / điều kiện còn thiếu |
|---|---|---|
| FR01–FR15, 49 TC V1 | 122 Native V1 + 54 Mock/Integration + 19 QC = 195/195 host PASS; traceability generator exit 0 | 49/49 NOT RUN; HW/SD/Cloud/App, GPIO13/12 và các expected riêng cần bằng chứng |
| LIVE session/auth (`TC_LIVE_001`–`010`) | Native Live 13 + Transport 17; ECDSA P-256 CNG, replay/ledger/expiry/revoke/duplicate, malformed JSON và body | 10/10 NOT RUN; canonical wire/authority LIVE-O02, revoke LIVE-O04, TLS/App pin cần duyệt/kiểm |
| LIVE stream/ownership/priority (`TC_LIVE_011`–`024`) | Native LiveSendPolicy fake clock/writer, slot/allocator fault injection, credit/priority | 14/14 NOT RUN; ESP HTTPS MJPEG, PSRAM, concurrent Door/Remote và latency LIVE-O05 cần đo |
| LIVE resources/security/integration (`TC_LIVE_025`–`032`) | Ba build profile, binary marker scan, profile isolation, V1 regression | 8/8 NOT RUN; staging cert/pin LIVE-O03, heap/stack/TLS, Cloud/App và chính sách LIVE-O01/O06 cần bằng chứng |

Mọi ánh xạ thành phần chỉ hỗ trợ chuẩn bị nghiệm thu; không chuyển TC thành PASS. Chi tiết từng ID và nguồn/log ở workbook, mức xác minh trong `LIVE_CAMERA_TEST_COVERAGE.md`.
