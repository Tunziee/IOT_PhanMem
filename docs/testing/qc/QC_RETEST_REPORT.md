# Prompt 12 — Retest độc lập P09

## P09-DEF-01 — ACK Pending ghi dở

**Expected:** Chỉ ACK Cloud đủ đúng ID/provider mới cho local ACK; marker hỏng không được coi hợp lệ, JPEG/JSON/`.ready` và ID giữ nguyên; lỗi local ACK có backoff và không chặn Pending hợp lệ tiếp theo. **Actual:** source `PendingStore::acknowledge` ghi `.ack.tmp`, đọc lại, rename mới rồi đọc `.ack`; marker hỏng/stale temp được quarantine tối đa 16 slot và fail closed khi hết slot. `SyncManager::replayOne` chỉ gọi `acknowledge` sau `Synced`, lịch retry khi `LocalAckFailed`. Native storage 17/17, sync 18/18; QC harness độc lập xác nhận 16/16 slot đã dùng → `NoSpace`, marker không được công nhận, payload giữ nguyên. Lỗi đọc lại **sau rename** trả `ReadFailed` trong lần gọi nhưng marker hợp lệ được nhận sau reboot giả lập và retry idempotent; provider khác bị từ chối. Bằng chứng: `native_storage.log`, `native_sync.log`, `qc_faults.log`; source `src/storage/PendingStore.cpp`, `src/services/SyncManager.cpp`.

**Kết luận:** PASS ở mức NATIVE cho các điều kiện đã chạy; giữ `RESOLVED` phạm vi NATIVE/MOCK, đề nghị chưa CLOSED tổng thể. Chưa fault inject mọi cutpoint, lỗi liên tục nhiều lần trên SD/FAT thật, reset vật lý, thẻ đầy/quarantine retention dài hạn, hoặc chứng minh FAT rename an toàn khi mất điện. Đường readback sau rename **không tự báo Ok** ở lần lỗi; lần khởi động kế tiếp có thể nhận marker nếu đọc thành công. Test xác nhận không mất payload trong fake FS, không phải bảo đảm mất điện.

## P09-DEF-02 — Command hết hạn sau queue

**Expected:** Deadline còn hiệu lực và chính sách cho phép ngay trước side effect; lệnh sai/hết hạn không kích còi/camera, không handoff giả; duplicate/lost ACK/reboot không chạy lại. **Actual:** `CommandManager::checkExecution` được gọi trước enqueue trong `NetworkRuntime`, sau dequeue và ngay trước buzzer/remote enqueue ở `main.cpp`, tại remote queue và trước camera `begin/capture` ở `EventRuntime`. NATIVE remote 16/16, pipeline 14/14; QC harness kiểm đúng/qua biên monotonic, UTC deadline, rollback, wrong device, policy block, duplicate và rollover `uint32_t`. Developer tests đã có counter side effect = 0 cho trường hợp bị từ chối; QC harness chỉ kiểm decision/ledger, không có board side effect. Bằng chứng: `native_remote.log`, `native_pipeline.log`, `qc_faults.log`; source `src/network/NetworkRuntime.cpp`, `src/main.cpp`, `src/services/EventRuntime.cpp`, `src/services/RemoteControl.cpp`.

**Kết luận:** PASS ở mức NATIVE cho guard và biên đã chạy; giữ `RESOLVED` phạm vi NATIVE/MOCK, chưa CLOSED tổng thể. Chưa đo race FreeRTOS, NTP rollback thật, queue scheduling, NVS ledger thật hoặc camera đã vào driver. O-007 về outcome của capture đang chạy vẫn OPEN. GPIO12 đang khóa (`BUZZER_LEVEL_VERIFIED=false`), nên TEST_BUZZER không có bằng chứng kích hoạt vật lý.

## Phạm vi chưa xác minh

P09-DEF-01: ACK sai `event_id`/provider/không đầy đủ được các suite Cloud/Sync hiện hữu kiểm ở mức mock; QC không có ingress thật. Pending hỏng xen Pending tốt được Native Sync hiện hữu kiểm; harness QC riêng không lặp trường hợp này. P09-DEF-02: 0/1/60/61 giây còi, ledger 15/16/17, queue đầy và capture abort có suite Native hiện hữu nhưng không được QC harness tái tạo độc lập từng trường hợp. Không dùng kết quả đó để tuyên bố HW/CLOUD PASS.
