// Native test: AlarmPolicy (logic thuần). Kiểm tra logic quyết định theo docx 6.2
// và PRE-01 mục 6–7. Đây là bằng chứng mức NATIVE, KHÔNG phải PASS nghiệm thu
// TC_ALM_* (các TC đó cần board, còi, camera thật).
#include <unity.h>
#include "services/AlarmPolicy.h"

using namespace snapdoor;

void setUp() {}
void tearDown() {}

static ConfigSnapshot cfgOf(ArmMode m, bool buzzer, uint32_t dur, bool notify) {
    return ConfigSnapshot{m, buzzer, dur, notify, 1};
}

// TC_ALM_001 (logic): Armed + buzzer enabled → còi + ảnh + event + notify.
void test_armed_door_open_full_alarm() {
    auto a = decideActions(EventType::DoorOpen, cfgOf(ArmMode::Armed, true, 30, true), defaultPolicySettings());
    TEST_ASSERT_TRUE(a.create_event);
    TEST_ASSERT_TRUE(a.capture_image);
    TEST_ASSERT_TRUE(a.start_buzzer);
    TEST_ASSERT_EQUAL_UINT32(30, a.buzzer_duration_sec);
    TEST_ASSERT_TRUE(a.request_notify);
}

// TC_ALM_003 (logic): Armed nhưng tắt còi → không hú, vẫn ảnh/event, notify theo cấu hình.
void test_armed_buzzer_disabled() {
    auto a = decideActions(EventType::DoorOpen, cfgOf(ArmMode::Armed, false, 30, true), defaultPolicySettings());
    TEST_ASSERT_FALSE(a.start_buzzer);
    TEST_ASSERT_TRUE(a.capture_image);
    TEST_ASSERT_TRUE(a.create_event);
    TEST_ASSERT_TRUE(a.request_notify);
}

// TC_APP_002 (logic): notification_enabled=false → không notify, ảnh/log vẫn ghi.
void test_armed_notification_disabled() {
    auto a = decideActions(EventType::DoorOpen, cfgOf(ArmMode::Armed, true, 30, false), defaultPolicySettings());
    TEST_ASSERT_FALSE(a.request_notify);
    TEST_ASSERT_TRUE(a.create_event);
}

// TC_ALM_002 (logic, chính sách P-004 PROVISIONAL): Disarmed → không còi, không push.
void test_disarmed_never_buzzes_or_notifies() {
    auto a = decideActions(EventType::DoorOpen, cfgOf(ArmMode::Disarmed, true, 30, true), defaultPolicySettings());
    TEST_ASSERT_FALSE(a.start_buzzer);
    TEST_ASSERT_FALSE(a.request_notify);
}

// Chính sách DISARMED đổi được bằng cấu hình mà không sửa EventManager.
void test_disarmed_capture_is_configurable() {
    PolicySettings p = defaultPolicySettings();
    p.disarmed_capture = false;
    p.disarmed_log = true;
    auto a = decideActions(EventType::DoorOpen, cfgOf(ArmMode::Disarmed, true, 30, true), p);
    TEST_ASSERT_FALSE(a.capture_image);
    TEST_ASSERT_TRUE(a.create_event);

    p.disarmed_capture = false;
    p.disarmed_log = false;
    a = decideActions(EventType::DoorOpen, cfgOf(ArmMode::Disarmed, true, 30, true), p);
    TEST_ASSERT_FALSE(a.create_event);
}

// BOOT_OPEN (O-001 OPEN): mặc định không event/còi/ảnh/push.
void test_boot_open_default_reports_only() {
    auto a = decideActions(EventType::BootOpen, cfgOf(ArmMode::Armed, true, 30, true), defaultPolicySettings());
    TEST_ASSERT_FALSE(a.create_event);
    TEST_ASSERT_FALSE(a.capture_image);
    TEST_ASSERT_FALSE(a.start_buzzer);
    TEST_ASSERT_FALSE(a.request_notify);
}

// BOOT_OPEN bật được khi được duyệt; vẫn tôn trọng Armed/buzzer_enabled.
void test_boot_open_when_enabled_respects_mode() {
    PolicySettings p = defaultPolicySettings();
    p.boot_open_event = true;
    p.boot_open_buzzer = true;
    p.boot_open_capture = true;
    p.boot_open_notify = true;
    auto armed = decideActions(EventType::BootOpen, cfgOf(ArmMode::Armed, true, 30, true), p);
    TEST_ASSERT_TRUE(armed.start_buzzer);
    TEST_ASSERT_TRUE(armed.request_notify);
    auto disarmed = decideActions(EventType::BootOpen, cfgOf(ArmMode::Disarmed, true, 30, true), p);
    TEST_ASSERT_FALSE(disarmed.start_buzzer);
    TEST_ASSERT_FALSE(disarmed.request_notify);
}

// TC_ALM_005 (logic): Disarm áp dụng → phải tắt còi.
void test_disarm_stops_buzzer() {
    TEST_ASSERT_TRUE(mustStopBuzzerOnModeChange(ArmMode::Disarmed));
    TEST_ASSERT_FALSE(mustStopBuzzerOnModeChange(ArmMode::Armed));
}

// TC_CFG_002 (logic, biên): thời lượng còi ngoài [1, 60] không hợp lệ.
void test_buzzer_duration_bounds() {
    TEST_ASSERT_FALSE(isValidBuzzerDuration(0));
    TEST_ASSERT_TRUE(isValidBuzzerDuration(1));
    TEST_ASSERT_TRUE(isValidBuzzerDuration(60));
    TEST_ASSERT_FALSE(isValidBuzzerDuration(61));
}

// Phòng vệ: snapshot chứa thời lượng sai → dùng mặc định, không hú vô hạn.
void test_invalid_duration_in_snapshot_falls_back_to_default() {
    auto a = decideActions(EventType::DoorOpen, cfgOf(ArmMode::Armed, true, 0, true), defaultPolicySettings());
    TEST_ASSERT_EQUAL_UINT32(30, a.buzzer_duration_sec);
}

// TestCapture không phải cảnh báo: không còi, không notify.
void test_test_capture_not_an_alarm() {
    auto a = decideActions(EventType::TestCapture, cfgOf(ArmMode::Armed, true, 30, true), defaultPolicySettings());
    TEST_ASSERT_FALSE(a.start_buzzer);
    TEST_ASSERT_FALSE(a.request_notify);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_armed_door_open_full_alarm);
    RUN_TEST(test_armed_buzzer_disabled);
    RUN_TEST(test_armed_notification_disabled);
    RUN_TEST(test_disarmed_never_buzzes_or_notifies);
    RUN_TEST(test_disarmed_capture_is_configurable);
    RUN_TEST(test_boot_open_default_reports_only);
    RUN_TEST(test_boot_open_when_enabled_respects_mode);
    RUN_TEST(test_disarm_stops_buzzer);
    RUN_TEST(test_buzzer_duration_bounds);
    RUN_TEST(test_invalid_duration_in_snapshot_falls_back_to_default);
    RUN_TEST(test_test_capture_not_an_alarm);
    return UNITY_END();
}
