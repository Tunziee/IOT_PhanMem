#pragma once
// =============================================================================
// AlarmPolicy — quyết định hành động cho một sự kiện theo chế độ và cấu hình.
//
// Tách riêng khỏi EventManager (PRE-01 mục 6) để đổi chính sách DISARMED /
// BOOT_OPEN mà không sửa luồng xử lý sự kiện. Logic thuần, không gọi phần cứng,
// test được ở môi trường native (test/test_native_policy).
//
// Trạng thái: chưa được nối vào camera/còi thật. P-004 PROVISIONAL, O-001 OPEN.
// =============================================================================

#include "models.h"

namespace snapdoor {

struct PolicySettings {
    bool disarmed_capture;
    bool disarmed_log;
    bool boot_open_event;
    bool boot_open_buzzer;
    bool boot_open_capture;
    bool boot_open_notify;
};

// Giá trị mặc định lấy từ include/config.h.
PolicySettings defaultPolicySettings();

struct EventActions {
    bool create_event;       // tạo bản ghi sự kiện (event_id) để lưu/đồng bộ
    bool capture_image;
    bool start_buzzer;
    uint32_t buzzer_duration_sec;
    bool request_notify;     // ghi "notification intent"; backend quyết định gửi FCM
};

// Quyết định cho một sự kiện đã được xác nhận (sau debounce/FSM).
// TestCapture không đi qua hàm này (lệnh test xử lý riêng ở CommandManager).
EventActions decideActions(EventType type, const ConfigSnapshot& cfg, const PolicySettings& policy);

// Khi Disarm được ÁP DỤNG: còi đang hú phải tắt ngay (docx 6.2, TC_ALM_005).
inline bool mustStopBuzzerOnModeChange(ArmMode newMode) { return newMode == ArmMode::Disarmed; }

// Thời lượng còi hợp lệ theo giới hạn config.h; ngoài khoảng → false (từ chối cấu hình).
bool isValidBuzzerDuration(uint32_t seconds);

}  // namespace snapdoor
