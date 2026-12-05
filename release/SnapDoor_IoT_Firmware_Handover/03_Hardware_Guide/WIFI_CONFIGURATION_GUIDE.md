# Cấu hình Wi-Fi 2,4 GHz cục bộ

1. Từ thư mục dự án, sao chép mẫu (không sửa mẫu):

```powershell
Copy-Item .\include\secrets.example.h .\include\secrets.h
```

2. Trong **`include/secrets.h` cục bộ**, điền `SECRET_WIFI_SSID` và `SECRET_WIFI_PASSWORD` đúng AP 2,4 GHz. Không ghi giá trị thật trong tài liệu, issue, chat, log hoặc Git. `include/secrets.h` được `.gitignore` bỏ qua; kiểm `git check-ignore include/secrets.h` trước khi chia sẻ dự án. Các macro Cloud trong mẫu chưa được nối vào production; điền chúng không tự bật Cloud.
3. Build lại `pio run -e esp32cam_hw_test` và nhóm phần cứng nạp theo [HARDWARE_FLASHING_GUIDE.md](../01_Source_Code/docs/handover/HARDWARE_FLASHING_GUIDE.md). Nếu chưa có credentials, `WiFiManager::begin` chọn Unconfigured và không gọi `WiFi.begin`.
4. Monitor 115200. `WIFI_PHASE=<n> attempts=<n> losses=<n> retries=<n> timeouts=<n>` là log source khi pha thay đổi; dùng `DIAG STATUS` xem `wifi_status` và `ip`. IP khác `0.0.0.0` cùng `WL_CONNECTED` mới là kết nối có IP. `TIME_VALID=1` sau NTP tin cậy; `DIAG_NETWORK time_valid=1 utc=...` cho snapshot.
5. Sai mật khẩu/không có AP: giữ log pha, attempts/timeouts và kiểm SSID, tần số 2,4 GHz, nguồn/anten, DHCP. Không in password để debug. Tắt/bật AP test, quan sát reconnect/backoff và cửa vẫn được poll; chưa có Cloud provisioning thì **không** kỳ vọng upload/Pending vì consumer fail closed.

Không dùng `SECRET_DEVICE_ID` hoặc `SECRET_DEVICE_TOKEN` trong mẫu để giả vờ đã provision Cloud. Local ID hiện lấy từ MAC đọc qua `ESP.getEfuseMac()`; Cloud ID/CA/token cần nhóm Cloud & App chốt theo [CLOUD_APP_INTEGRATION_GUIDE.md](../01_Source_Code/docs/handover/CLOUD_APP_INTEGRATION_GUIDE.md).
