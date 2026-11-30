#pragma once
// =============================================================================
// SnapDoor IoT — config.h  (KHUNG — giai đoạn PRE-00)
//
// Tham số dùng chung, tập trung một chỗ, không hardcode rải rác.
// Trạng thái: các giá trị dưới đây là ĐỀ XUẤT (PROVISIONAL) lấy từ tài liệu
// thiết kế, CHƯA được nhóm chốt và CHƯA kiểm chứng trên thiết bị.
// Xem docs/DECISIONS.md và docs/PINOUT.md. Chưa có module nào dùng file này.
// =============================================================================

#include <stdint.h>

// ---- Pinout (docx 3.2; Pics/3.jpg) — KHÔNG tự đổi ----
constexpr int PIN_DOOR_SENSOR = 13;   // MC-38 ↔ GND, INPUT_PULLUP. Mức OPEN/CLOSED phải đo thực tế.
constexpr int PIN_BUZZER      = 12;   // Điều khiển module còi 5V. GPIO12 là chân strapping (rủi ro boot).
// microSD: SD_MMC 1-bit — CLK=14, CMD=15, D0=2 (theo sơ đồ ESP32-CAM thông dụng; cần xác minh board).
constexpr bool SD_MMC_ONE_BIT_MODE = true;

// ---- Thông số đề xuất (PROVISIONAL) ----
constexpr uint32_t DOOR_DEBOUNCE_MS        = 50;     // docx 6.1
constexpr uint32_t BUZZER_DEFAULT_DURATION_S = 30;   // docx 7.2, mockup App
// Backoff retry đề xuất (docx 11.3): 5/10/20/40/60 s (tối đa 60 s), có thể thêm jitter.
constexpr uint32_t RETRY_BACKOFF_S[] = {5, 10, 20, 40, 60};

// ---- Serial ----
constexpr uint32_t SERIAL_BAUD = 115200;

// Các giới hạn còn thiếu (queue, timeout HTTP, chu kỳ heartbeat, command expiry,
// buzzer min/max, chính sách BOOT_OPEN, ...) sẽ được chọn ở mốc 01+ và ghi
// PROVISIONAL trong docs/DECISIONS.md trước khi đưa vào đây.
