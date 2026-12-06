# SnapDoor Backend IC1 — localhost/staging

Yêu cầu Node.js phù hợp `package-lock.json`. Từ thư mục này chạy `npm ci`, `npm test`; để khởi động local do nhóm Cloud cấp phép, tạo `.env` riêng từ `.env.example` placeholder và chạy `npm start` (`node src/server.js`). Không commit/chia sẻ `.env`, service account, Supabase service role hoặc token thiết bị. IC1 không tự deploy Backend.

`src/app.js` kiểm device principal trên heartbeat/config/event image/metadata/command poll/ACK; Backend user session tách riêng. `src/eventSchema.js` kiểm ISO calendar; event time khác `created_at`. Firmware wire config trả đúng sáu trường, heartbeat có `received_at`, command poll/ACK có trường firmware yêu cầu. `test/` gồm 7 test baseline và 13 bug fix/security/wire test; `npm test` hiện 20/20 PASS localhost, không phải Cloud thật. Database migration trong `supabase/migrations/` là nguồn tham khảo, chưa chạy trong IC1.

Biến môi trường mẫu: `PORT`, `HEARTBEAT_OFFLINE_SEC`, `DEMO_USER_EMAIL`, `DEMO_USER_PASSWORD`, `DEVICE_ID`, `DEVICE_TOKEN`, Firebase project/database/storage settings, Supabase URL/service role/storage bucket. Cấp secret qua môi trường/secret manager riêng; `.env.example` trong IC1 cố ý để trống credential và URL triển khai. Backend local auth/provisioning chưa là giải pháp production; Cloud/Product phải duyệt identity/rotation/revocation, ACK authority và schema trước deployment.
