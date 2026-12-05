# BÁO CÁO PROMPT 06 — FIREBASE & SUPABASE INTEGRATION

Ngày: 2026-12-03. Workspace: `C:\Du_lieu\IOT\DoAn_IoT\DoAn_IoT`. Mức đạt: **BUILD + NATIVE + MOCK integration cho hai adapter theo API draft**. Chưa có consumer production, board, Cloud thật hoặc App; không có Test Case nghiệm thu nào được đánh PASS.

## 1. Tiếp nhận và phạm vi

Đã đối chiếu `AGENTS.md`, `CLAUDE.md`, Prompt Pack mục 06, báo cáo 02–05, API Contract/Requirements/Decisions/Risk, EventPipeline/EventRuntime/CaptureWorker/NetworkRuntime/HttpsTransport/TlsWire, 24 kịch bản Mock S01–S24 và Requirement Traceability 15 FR/49 TC. Git có nhiều thay đổi từ các mốc trước chưa commit; tất cả được giữ lại. Không sửa tài liệu tham chiếu gốc, `CLAUDE.md`, 49 Expected Result hoặc Excel. Không commit/push, không nạp board, không truy cập Cloud thật.

## 2. File tạo/chỉnh sửa

| Nhóm | File |
|---|---|
| Adapter mới | `src/cloud/CloudAdapter.h/.cpp`, `FirebaseService.h/.cpp`, `SupabaseService.h/.cpp` |
| Tích hợp build | `src/network/HttpsTransport.h` (interface tiêm transport), `src/network/NetworkRuntime.h` (sở hữu hai service), `platformio.ini` (native filter) |
| Test mới | `test/test_native_cloud/test_main.cpp`, `tools/cloud_adapter_integration/adapter_client.cpp`, `test_adapter_mock.py`, `README.md` |
| Tài liệu/trạng thái | `docs/API_CONTRACT.md`, `IMPLEMENTATION_STATUS.md`, `DECISIONS.md`, `RISK_REGISTER.md`, `REQUIREMENTS_TRACEABILITY.md`, `scripts/gen_traceability.py`, báo cáo này |
| Log mới | `artifacts/build_logs/build_10_prompt06.log`, `build_10_hw_test_profile.log`; `artifacts/test_logs/native_prompt06.log`, `cloud_adapter_mock_prompt06.log`, `mock_cloud_prompt06.log`, `traceability_prompt06.log` |

## 3. Kiến trúc và chức năng

`ICloudService::send(EventRecord, CameraFrame*, CloudEndpoint, wifiConnected, tlsTimeValid)` trả `CloudResult`, gồm provider, outcome (`Committed`, `PartialImage`, `Unverified`, `NotConfigured`, `InvalidEvent`, `NoMemory`), CloudError, hai `HttpResult`, cờ commit ảnh/metadata và duplicate. `FirebaseService` và `SupabaseService` là hai facade độc lập trên `CloudAdapter`, dùng chung `IHttpTransport`/`HttpsTransport`. Mỗi lần gọi chỉ tới **một** provider; chưa có policy failover hoặc SyncManager. Không gọi Firebase SDK hay Supabase SDK trực tiếp, không nhúng service account/FCM admin/service_role.

`NetworkRuntime` sở hữu cả hai adapter và `HttpsTransport` trong network task. `nm -C firmware.elf` xác nhận `CloudAdapter::send`, `HttpsTransport::request` và vtable của cả hai service tồn tại trong firmware. **Chưa có caller runtime gửi event** vì chưa có Cloud provisioning và handoff JPEG an toàn từ Capture Worker; `EventRuntime` tiếp tục `NoConsumer`, không tự chụp/lưu SD bằng lỗi Cloud giả. Không có HTTP trong ISR/control loop. Từ Prompt 07, frame move-only cần ownership/lease rõ ràng và giữ tới khi request kết thúc; không byte-copy `CameraFrame` vào FreeRTOS Queue, không chia sẻ transport giữa task.

## 4. Metadata và upload

Metadata gồm ID sự kiện, `device_id` được cấp riêng, `boot_id`, loại event, door/arm/config snapshot, `time_valid`, timestamp UTC, uptime/observed/confirmed ms, image status/path, alarm/capture/notify intent, provider đích và `sync_status=NEW`. `timestamp=null` khi event chưa có UTC; không gán giờ upload. Schema hiện dùng được ghi trong `docs/API_CONTRACT.md` mục 7 với nhãn **PROVISIONAL**. Không tự biến ID cục bộ MAC-derived (D-016) thành Cloud `device_id`; endpoint thiếu hoặc ID prefix không khớp thì từ chối trước request.

Với `ImageStatus::Ok`, adapter kiểm `CameraFrame::valid`, dấu JPEG và trần **cục bộ** 512 KiB (P-019), gửi `PUT /api/events/{id}/image` với `Content-Type: image/jpeg`, không sao chép JPEG sang buffer thứ hai; sau image ACK mới gửi JSON metadata. Với `ImageStatus::Error`, gửi metadata-only, không tạo JPEG giả. Hành vi metadata-only cũng là quy ước **PROVISIONAL** của Mock Contract, cần Cloud/App xác nhận. `CameraFrame` do caller giữ; adapter không chiếm quyền và không lưu pointer sau khi `send` trả về.

## 5. ACK, idempotency, partial

Image ACK phải là JSON object đúng `event_id`, `provider`, `committed=true`, `object_path=events/<id>.jpg`. Metadata ACK phải đúng `event_id`, `provider`, `committed=true`, `image_committed` tương ứng trạng thái ảnh. HTTP 2xx đơn lẻ, 204 rỗng, JSON sai, `committed=false`, sai ID/provider/path hoặc 409 đều **không** thành công. Ảnh đã ACK nhưng metadata lỗi/mất ACK trả `PartialImage`; thiếu image ACK trả `Unverified`. Retry gọi lại với **cùng** `event_id`; duplicate chỉ được chấp nhận khi ACK đủ trường/commit. Không tuyên bố exactly-once hoặc backend upsert production đã được xác minh.

## 6. Bảo mật và phân loại lỗi

Firmware giữ HTTPS/CA trust anchor/hostname verification của `TlsWire`; thiếu host/token/CA, Wi-Fi hoặc thời gian TLS hợp lệ thì không gửi. Token `MOCK-ONLY-` bị từ chối khi build Arduino production. Không dùng `setInsecure`, redirect tự động, URL/token/CA production hardcode hoặc log Authorization. Loopback plaintext chỉ có trong **binary Native test** (`tools/cloud_adapter_integration/adapter_client.cpp`), không biên dịch vào ESP32.

| Nhóm | Ví dụ | Kết quả adapter |
|---|---|---|
| Không cấu hình/dữ liệu | Thiếu endpoint, sai ID, JPEG hỏng/quá trần | `NotConfigured` hoặc `InvalidEvent`, không gửi |
| Transport/TLS/Network | Wi-Fi, time invalid, DNS/connect/read/write, CA/cert, timeout | `Unverified` hoặc `PartialImage`; giữ `HttpResult.error` |
| Auth/quyền | 401/403 | Không ACK; `HttpResult` giữ mã, không retry nóng ở adapter |
| Schema/conflict/size | 400/404/409/413, ACK thiếu/sai, response JSON lỗi | Không ACK; giữ mã/lỗi để policy sau xử lý |
| Tạm thời | 408/429/5xx, lost ACK | Không ACK; giữ `Retry-After` khi có; policy retry thuộc Prompt 07 |

## 7. Build, test và tài nguyên thực đo

| Kiểm tra | Kết quả | Log |
|---|---|---|
| `pio run -e esp32cam` | SUCCESS, exit 0; RAM **53.232 B**, Flash **1.098.969 B**, `firmware.bin` **1.105.552 B** | `artifacts/build_logs/build_10_prompt06.log` |
| `pio run -e esp32cam_hw_test` | SUCCESS, exit 0; RAM **53.504 B**, Flash **1.100.701 B**, `firmware.bin` **1.107.280 B**; chỉ build | `artifacts/build_logs/build_10_hw_test_profile.log` |
| `pio test -e native` | **75/75** đạt: 66 hồi quy + 9 Cloud adapter | `artifacts/test_logs/native_prompt06.log` |
| `python -I -m unittest discover -s tools/mock_cloud/tests -v` | **27/27** Mock Server self-test, S01–S24 | `artifacts/test_logs/mock_cloud_prompt06.log` |
| `python -I tools/cloud_adapter_integration/test_adapter_mock.py` | **10/10** Native adapter + `HttpsTransport` → Mock Cloud localhost, request và response thật qua socket thử nghiệm | `artifacts/test_logs/cloud_adapter_mock_prompt06.log` |
| `python -I scripts/gen_traceability.py` | 15 FR, 49 TC, 49 NOT RUN; exit 0 | `artifacts/test_logs/traceability_prompt06.log` |

Mock integration xác nhận Firebase/Supabase upload+metadata độc lập; metadata-only; ảnh lưu nhưng metadata 503; mất ACK sau commit ảnh/metadata và retry cùng ID; duplicate; JSON ACK hỏng; HTTP 401/403/409/413/429/500/503 và `Retry-After`. Native fake transport còn kiểm ACK thiếu/sai ID/provider/commit, thiếu token/CA, `time_valid`, JPEG sai/quá trần, timeout/partial write qua các test network hiện hữu. Không có kiểm chứng TLS thật từ ESP32 hoặc Cloud production. Mọi test tự tạo event/JPEG/ACK trong môi trường test, không dùng làm kết quả triển khai thực tế.

Lệnh Mock adapter cần host `g++` trên PATH hoặc biến `SNAPDOOR_CXX` trỏ tới `g++.exe`; cách chạy đầy đủ ở `tools/cloud_adapter_integration/README.md`. Lượt chạy báo cáo dùng WinLibs GCC hiện có và exit code 0.

So với Prompt 05, production RAM **+32 B**, Flash **+15.324 B**, firmware.bin **+15.328 B**. Queue 8 `EventRecord`, Capture/Network task stack 8.192 B mỗi task (cấu hình), JPEG in-flight 1, response body tối đa 4.096 B, metadata Pending 2.048 B. `CloudAdapter::send` cấp phát động response 4.097 B, metadata 2.049 B; ArduinoJson còn cấp phát động khi serialize/parse; TLS/socket/camera/SD có cấp phát riêng. Số RAM build không chứng minh heap peak, PSRAM, stack high-water hoặc latency. Tổng HTTP budget 20 s không bao trùm chắc chắn DNS/TLS handshake/socket write blocking của framework.

## 8. Lỗi xử lý, rủi ro, thông tin còn thiếu

Khi thêm host test client, lần đầu executable Windows thiếu WinLibs runtime DLL trong PATH; đã cấu hình PATH cho riêng test runner và chạy lại 10/10. Không có lỗi firmware được xác nhận từ lượt build/test cuối. Không có kết quả board/Cloud thật để suy ra lỗi production.

Rủi ro chính: R-20 (cloud-first mất dữ liệu trước ACK/Pending), R-21/R-28 (mất ACK/trùng giữa hai Cloud), R-35/R-42 (chưa consumer, event có thể mất), R-38 (blocking TLS), R-41 (API draft), R-43 (Cloud identity chưa provision), R-37 (heap/stack/PSRAM board). Cần nhóm Cloud/App cung cấp endpoint/host, trust anchor CA, token/provisioning và `device_id`, schema metadata/ảnh/metadata-only, ACK chuẩn và ý nghĩa lưu bền, idempotency/upsert/unique constraint, bucket riêng tư và quyền App, FCM backend; xem `docs/CLOUD_INTEGRATION_REQUEST.md`. P-004, O-001/O-003/O-006, D-008/D-016/D-017 và các P khác vẫn OPEN/PROVISIONAL; không tự chốt.

**49/49 Test Case nghiệm thu vẫn NOT RUN.** Native/Mock chỉ là bằng chứng từng phần cho TC_CLOUD_001–006, TC_SYNC_002, TC_SEC_001; chưa thỏa điều kiện HW/CLOUD/APP. Không sửa Expected Result hoặc Status trong Excel.

## 9. Gate Prompt 06 → Prompt 07

Gate mã nguồn/BUILD/NATIVE/MOCK của hai adapter theo contract nháp **đạt**. Dừng tại gate Prompt 06 để người dùng kiểm tra. Prompt 07 chỉ nên nối failover/Pending sau khi thiết kế handoff sở hữu `CameraFrame` giữa Capture Worker và NetworkRuntime, giữ `event_id` và trạng thái partial qua retry, quy định xử lý `NoConsumer`/mất điện, và có nguồn cấu hình tin cậy cho host/CA/token/Cloud `device_id`. Thiếu Cloud thật không cản phát triển Mock-first, nhưng không cho phép kết luận nghiệm thu hoặc bật production upload. Durable Outbox vẫn OPEN và không tự bật.
