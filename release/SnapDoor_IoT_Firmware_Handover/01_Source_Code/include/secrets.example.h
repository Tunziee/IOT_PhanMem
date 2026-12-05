#pragma once
// =============================================================================
// SnapDoor IoT — secrets.example.h  (MẪU, KHÔNG chứa thông tin thật)
//
// Cách dùng: sao chép thành include/secrets.h (đã nằm trong .gitignore) rồi điền
// giá trị thật CỤC BỘ. Không commit, không in ra Serial, không gửi qua chat.
//
// KHÔNG BAO GIỜ đặt vào firmware: Firebase service account, FCM admin key,
// Supabase service_role key. Thiết bị chỉ dùng token riêng theo thiết bị với
// quyền tối thiểu (docx mục 9.3; TC_SEC_001).
// =============================================================================

// ---- Wi-Fi 2.4 GHz ----
#define SECRET_WIFI_SSID        "YOUR_WIFI_SSID"
#define SECRET_WIFI_PASSWORD    "YOUR_WIFI_PASSWORD"

// ---- Định danh thiết bị ----
#define SECRET_DEVICE_ID        "SD001"
#define SECRET_DEVICE_TOKEN     "REPLACE_WITH_PER_DEVICE_TOKEN"

// ---- Ingress Cloud (do nhóm Cloud & App cung cấp; chưa có URL thật) ----
// Kênh chính: Firebase (qua backend/ingress đã xác thực)
#define SECRET_PRIMARY_BASE_URL   "https://primary-ingress.example.invalid"
// Kênh dự phòng: Supabase (ingress độc lập với Firebase)
#define SECRET_SECONDARY_BASE_URL "https://secondary-ingress.example.invalid"

// ---- Trust anchor TLS (PEM của Root CA thật, do nhóm Cloud xác nhận) ----
// Không dùng setInsecure(). Để trống = firmware phải từ chối kết nối HTTPS.
#define SECRET_PRIMARY_ROOT_CA   ""
#define SECRET_SECONDARY_ROOT_CA ""
