# Mock Cloud — SnapDoor IoT (CHỈ KIỂM THỬ CỤC BỘ)

Mô phỏng hai ingress **độc lập** theo `docs/API_CONTRACT.md` (bản nháp): `firebase` (chính) và `supabase` (dự phòng). Mỗi provider có trạng thái và cấu hình lỗi riêng.

> **Không phải backend Cloud chính thức.** Kết quả trên mock **không** được dùng làm PASS cho TC_CLOUD_*, TC_SYNC_*, TC_APP_* (Cloud thật). Chỉ là bằng chứng mức `MOCK` (D-009).

## Đặc điểm
- Python 3.11, **chỉ thư viện chuẩn** (không cần Flask): cần điều khiển mức socket cho mất ACK, treo kết nối.
- Chỉ lắng nghe `127.0.0.1`. Không lưu ảnh ra đĩa (chỉ SHA-256 + kích thước trong RAM).
- Token trong `fixtures/devices.json` là **token giả** tiền tố `MOCK-ONLY-`. Không dùng token thật.
- Firmware production không được tự chuyển sang chế độ mock: `include/config.h` báo lỗi biên dịch nếu bật `SNAPDOOR_ALLOW_INSECURE_MOCK` mà không có `SNAPDOOR_TEST_PROFILE`.

## Chạy
```powershell
python -I tools/mock_cloud/server.py
```
```powershell
python -I tools/mock_cloud/server.py --scenario tools/mock_cloud/scenarios/S02_firebase_fail_supabase_ok.json
```
HTTPS (S23) — cần chứng chỉ thử tự tạo, **không commit**:
```powershell
python -I tools/mock_cloud/server.py --tls-cert cert.pem --tls-key key.pem
```
Mặc định: firebase `127.0.0.1:8081`, supabase `127.0.0.1:8082`.

## API (theo hợp đồng nháp)
| Method | Path | Ghi chú mock |
|---|---|---|
| GET | `/api/devices/{id}/config` | `config_version`; 403 nếu token thuộc thiết bị khác |
| POST | `/api/devices/{id}/heartbeat` | bắt buộc `door_status`, `armed_applied`, `pending_count`; trả `received_at` |
| PUT | `/api/events/{event_id}/image` | `image/jpeg`; kiểm tra dấu SOI/EOI (không giải mã); giới hạn kích thước → 413; cùng ID khác nội dung → 409 |
| PUT | `/api/events/{event_id}` | upsert theo `event_id` (`created` true/false); `image_status=OK` cần ảnh đã lưu, nếu không → 409 `image_missing`; kiểm tra `time_valid`/`timestamp` |
| GET | `/api/devices/{id}/commands` | lệnh chưa ACK + `server_time` |
| POST | `/api/commands/{id}/ack` | `EXECUTED`/`FAILED`/`REJECTED`; ACK lặp cùng trạng thái → `duplicate: true`; khác trạng thái → 409 |

`event_id` phải có tiền tố `<device_id>-`.

## Điều khiển mock (không token, chỉ localhost)
| Method | Path | Body |
|---|---|---|
| GET | `/__mock/state` | — |
| POST | `/__mock/fault` | `{"fault": "http_503", "endpoints": ["*"], "remaining": null, "delay_s": 0}`; `{"fault": null}` để tắt |
| POST | `/__mock/commands` | `{"device_id": "SD001", "type": "TEST_BUZZER", "expires_in_s": 60}` |
| POST | `/__mock/reset` | — |

Lỗi hỗ trợ: `http_400/401/403/404/409/413/429/500/503`, `connect_timeout`, `response_timeout`, `invalid_json`, `token_expired`, `lost_ack`, `duplicate_command`, `expired_command`, `invalid_config`.
`endpoints`: `config`, `heartbeat`, `event_image`, `event_meta`, `commands`, `ack`, `*`. `remaining: N` → lỗi N lần rồi tự khôi phục.

## Kịch bản (PRE-01 mục 10)
| ID | Kịch bản | TC liên quan |
|---|---|---|
| S01 | Firebase thành công | TC_CLOUD_001 |
| S02 | Firebase 503, Supabase OK | TC_CLOUD_002 |
| S03 | Cả hai lỗi | TC_CLOUD_004 |
| S04–S12 | HTTP 400/401/403/404/409/413/429/500/503 | TC_CLOUD_005, TC_SYNC_003, bổ sung |
| S13 | Treo kết nối | TC_CLOUD_002 |
| S14 | Phản hồi chậm | TC_CLOUD_002 |
| S15 | JSON phản hồi hỏng | bổ sung |
| S16 | Ảnh OK, metadata lỗi | TC_CLOUD_003 |
| S17 | Lưu thành công nhưng mất ACK | TC_SYNC_002 |
| S18 | Gửi trùng `event_id` | TC_SYNC_002 |
| S19 | Lệnh trùng | TC_CMD_002 |
| S20 | Lệnh hết hạn | TC_CMD_002 |
| S21 | Cấu hình không hợp lệ | TC_CFG_002 |
| S22 | Token hết hạn | TC_CLOUD_005 |
| S23 | Chứng chỉ TLS không tin cậy | TC_CLOUD_006 |
| S24 | Lỗi 3 lần rồi khôi phục | TC_SYNC_001, TC_NET_004 |

Mỗi file `scenarios/Sxx_*.json` ghi `firmware_expectation` (hành vi firmware cần có) — firmware chưa được kiểm thử với mock.

## Giới hạn mô phỏng (trung thực)
- **S13 connect_timeout:** TCP handshake trên localhost luôn thành công; mock chỉ giữ kết nối không trả lời rồi đóng. Firmware sẽ thấy timeout đọc, không phải timeout kết nối TCP thật. Để thử timeout kết nối thật: trỏ tới địa chỉ không định tuyến được (ví dụ `10.255.255.1`).
- **S23 TLS:** kiểm chứng bằng client Python. ESP32 (mbedTLS) cần thử riêng khi có board.
- Kiểm tra JPEG chỉ dựa trên dấu SOI/EOI.
- Không mô phỏng FCM, App, hạn mức Storage hay chi phí.

## Kiểm thử mock
```powershell
python -I -m unittest discover -s tools/mock_cloud/tests -v
```
27 test (bao phủ S01–S24 + hợp đồng cơ bản). Log: `artifacts/test_logs/mock_cloud_selftest.log`. S23 tạo chứng chỉ tự ký tạm (thư viện `cryptography` hoặc `openssl`), xóa sau khi chạy; nếu thiếu cả hai, test S23 bị SKIP (không tính PASS).
