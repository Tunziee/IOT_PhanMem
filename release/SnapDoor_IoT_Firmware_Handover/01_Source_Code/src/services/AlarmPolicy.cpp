#include "AlarmPolicy.h"

#include "config.h"

namespace snapdoor {

PolicySettings defaultPolicySettings() {
    return PolicySettings{
        cfg::DISARMED_CAPTURE_ENABLED,
        cfg::DISARMED_LOG_ENABLED,
        cfg::BOOT_OPEN_EVENT_ENABLED,
        cfg::BOOT_OPEN_BUZZER,
        cfg::BOOT_OPEN_CAPTURE,
        cfg::BOOT_OPEN_NOTIFY,
    };
}

bool isValidBuzzerDuration(uint32_t seconds) {
    return seconds >= cfg::BUZZER_MIN_DURATION_SEC && seconds <= cfg::BUZZER_MAX_DURATION_SEC;
}

EventActions decideActions(EventType type, const ConfigSnapshot& c, const PolicySettings& p) {
    EventActions a{false, false, false, 0, false};
    const bool armed = (c.mode == ArmMode::Armed);

    switch (type) {
        case EventType::DoorOpen:
            if (armed) {
                a.create_event   = true;
                a.capture_image  = true;
                a.start_buzzer   = c.buzzer_enabled;
                a.request_notify = c.notification_enabled;
            } else {
                // DISARMED: không còi, không push cảnh báo; ảnh/log theo P-004.
                a.create_event   = p.disarmed_log || p.disarmed_capture;
                a.capture_image  = p.disarmed_capture;
            }
            break;

        case EventType::BootOpen:
            // O-001 OPEN: mặc định không tạo event; chỉ báo trạng thái ban đầu
            // (qua heartbeat/door_status), không giả lập cạnh CLOSED→OPEN.
            if (p.boot_open_event) {
                a.create_event   = true;
                a.capture_image  = p.boot_open_capture;
                a.start_buzzer   = armed && c.buzzer_enabled && p.boot_open_buzzer;
                a.request_notify = armed && c.notification_enabled && p.boot_open_notify;
            }
            break;

        case EventType::TestCapture:
            // Không thuộc chính sách cảnh báo.
            break;
    }

    if (a.start_buzzer) {
        a.buzzer_duration_sec = isValidBuzzerDuration(c.buzzer_duration_sec)
                                    ? c.buzzer_duration_sec
                                    : cfg::BUZZER_DEFAULT_DURATION_SEC;
    }
    return a;
}

}  // namespace snapdoor
