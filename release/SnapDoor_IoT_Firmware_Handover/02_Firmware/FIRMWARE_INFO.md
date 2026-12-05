# Firmware build information

Ngày tạo gói: 2026-12-05 12:47:29 +07
Git HEAD: `c2e9b35300b376ad5626a937629b3b3bab9bc353`; working tree có thay đổi chưa commit. Source snapshot: `09_Handover/SOURCE_SNAPSHOT_MANIFEST.csv` SHA-256 `4EFE5ADA26301EF260845BB9AADAB2CC88FFAC3341B4EF9FDBBC3C54D4F52A69` (372 files).

Board: AI-Thinker ESP32-CAM (OV2640), Arduino; PlatformIO `platformio/espressif32 @ 7.1.3`; ArduinoJson 7.4.3; toolchain-xtensa-esp32 8.4.0+2021r2-patch5 (package.json của PlatformIO). Build log ở `08_Test_Evidence/artifacts/handover/prompt14/`.

| Binary | Environment | Size B | SHA-256 | RAM B | Flash B |
|---|---|---:|---|---:|---:|
| snapdoor_production.bin | esp32cam | 1140160 | `A2DF35AB826822A645F2EEB556082DF649C8DD7C6DFCC66DBA3AD2F3817B9563` | 54888 | 1133577 |
| snapdoor_hardware_test.bin | esp32cam_hw_test | 1143872 | `33914996B7E0CDEA7B7B95FDA80A6970DDE1E5D081C9CDB736331C16B3BBDC08` | 55168 | 1137293 |

Hai profile build từ cùng source snapshot. `snapdoor_production.bin` chưa provisioned, chưa nghiệm thu; Cloud production fail closed. `snapdoor_hardware_test.bin` có DIAG, GPIO12 bị khóa (`BUZZER_LEVEL_VERIFIED=false`). Chưa nạp hoặc chạy board.

Có bootloader và partitions.bin từ build tương ứng để lưu vết. **Ưu tiên nạp từ 01_Source_Code bằng PlatformIO** theo hướng dẫn. Không nạp application bin riêng ở địa chỉ suy đoán; cần xác minh flash layout thực tế bằng công cụ/manifest PlatformIO của môi trường nạp.

Build độc lập trong staging cùng máy: cả hai profile SUCCESS, RAM/Flash và kích thước bin trùng số liệu trên. SHA-256 staging lần lượt `D0BACF4F92F2C98A5B68226C029D1064BFEFCC363CE48832ED7D4176FBAD12D9` và `4718485F234E42CE5F25D1A2401FD92E8D2E37685CE97726406C5541674B9B9A`; **không byte-identical** với bin đóng gói. So byte: production khác 65 byte tại offset 176–207 và 1140127–1140159; hardware test khác 64 byte tại 176–189, 191–207 và 1143839–1143871. Các vùng khác trùng. Đây là giới hạn reproducibility của build trên máy này; bin đóng gói lấy từ build Prompt 14 ở workspace chính, đối chiếu hash và log tương ứng. Không coi staging cùng máy là thử trên máy thứ hai.

