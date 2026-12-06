# DoorGuard App IC1

App Flutter source giữ nguyên sau Prompt 15.4A. Tại `05_DoorGuard_App_Source/`, dùng Flutter SDK phù hợp `pubspec.lock`, chạy `flutter pub get`, `flutter analyze`, `flutter test`. Debug APK đã build từ source này; kiểm hash trong `06_Android_APK/APK_INFO.md` trước khi thử trên điện thoại. Build lại bằng `flutter build apk --debug --no-pub` sau khi source hoặc dependency đổi. Không tạo signing key trong IC1.

Cấu hình Backend endpoint HTTPS và tài khoản staging do nhóm Cloud cấp theo kênh riêng. Kiểm Login, offline/online từ heartbeat thật, desired/applied config, Arm/Disarm request, remote command status, lịch sử, ảnh cần auth, metadata-only, local Cloud mirror. Cần thử timeout/401/403 trên điện thoại; host widget test không thay thế nghiệm thu thực tế.

Live Camera hiện fail closed nếu thiếu signed capability và certificate pin. Chưa có end-to-end provision/caller, API client đầy đủ hoặc revoke proof; không sửa App để chấp nhận HTTP hay token trong URL. FCM token registration có nhưng sender thật chưa triển khai. Debug APK chưa nghiệm thu điện thoại, chưa ký release/Google Play.
