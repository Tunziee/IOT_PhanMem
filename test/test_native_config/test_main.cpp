// Native test: cấu hình phát triển tập trung (include/config.h) khớp PRE-01 mục 5
// và docs/DECISIONS.md. Không ánh xạ trực tiếp tới TC Excel (kiểm tra cấu hình,
// không phải hành vi thiết bị).
#include <unity.h>
#include "config.h"
#include "models.h"

using namespace snapdoor::cfg;

void setUp() {}
void tearDown() {}

void test_pinout_fixed() {
    TEST_ASSERT_EQUAL_INT(13, DOOR_GPIO);
    TEST_ASSERT_EQUAL_INT(12, BUZZER_GPIO);
    TEST_ASSERT_TRUE(SD_MODE == SdMode::OneBit);
}

void test_levels_marked_unverified() {
    TEST_ASSERT_FALSE(DOOR_LEVEL_VERIFIED);
    TEST_ASSERT_FALSE(BUZZER_LEVEL_VERIFIED);
    TEST_ASSERT_FALSE(BUZZER_ACTIVE_LEVEL_HIGH); // MH-FMD logic, GPIO12 still locked.
    TEST_ASSERT_FALSE(CLOUD_INTEGRATION_ENABLED); // Cloud contract remains DRAFT.
}

void test_provisional_timing_values() {
    TEST_ASSERT_EQUAL_UINT32(50, DOOR_DEBOUNCE_MS);
    TEST_ASSERT_EQUAL_UINT32(30, BUZZER_DEFAULT_DURATION_SEC);
    TEST_ASSERT_EQUAL_UINT32(1, BUZZER_MIN_DURATION_SEC);
    TEST_ASSERT_EQUAL_UINT32(60, BUZZER_MAX_DURATION_SEC);
    TEST_ASSERT_EQUAL_UINT32(8, EVENT_QUEUE_SIZE);
    TEST_ASSERT_EQUAL_UINT32(1, MAX_JPEG_IN_FLIGHT);
    TEST_ASSERT_EQUAL_UINT32(10000, WIFI_CONNECT_TIMEOUT_MS);
    TEST_ASSERT_EQUAL_UINT32(5000, HTTP_CONNECT_TIMEOUT_MS);
    TEST_ASSERT_EQUAL_UINT32(10000, HTTP_RESPONSE_TIMEOUT_MS);
    TEST_ASSERT_EQUAL_UINT32(30000, HEARTBEAT_INTERVAL_MS);
    TEST_ASSERT_EQUAL_UINT32(90000, OFFLINE_THRESHOLD_MS);
    TEST_ASSERT_EQUAL_UINT32(5000, CONFIG_POLL_INTERVAL_MS);
    TEST_ASSERT_EQUAL_UINT32(3000, COMMAND_POLL_INTERVAL_MS);
    TEST_ASSERT_EQUAL_UINT32(60, COMMAND_EXPIRY_SEC);
    TEST_ASSERT_EQUAL_UINT32(115200, SERIAL_BAUD_RATE);
    TEST_ASSERT_TRUE(CAMERA_DEFAULT_FRAME_SIZE == FrameSize::VGA);
    TEST_ASSERT_TRUE(CAMERA_FORMAT == PixelFormat::Jpeg);
    TEST_ASSERT_EQUAL_INT(80, CAMERA_SOFTWARE_JPEG_QUALITY);
}

// docx 11.3: 5/10/20/40/60 s = nhân đôi từ RETRY_INITIAL, chặn ở RETRY_MAX.
void test_retry_bounds_reproduce_docx_sequence() {
    const uint32_t expected[] = {5000, 10000, 20000, 40000, 60000, 60000};
    uint32_t d = RETRY_INITIAL_DELAY_MS;
    for (uint32_t e : expected) {
        TEST_ASSERT_EQUAL_UINT32(e, d);
        d = (d * 2 > RETRY_MAX_DELAY_MS) ? RETRY_MAX_DELAY_MS : d * 2;
    }
}

void test_boot_open_policy_defaults_are_conservative() {
    TEST_ASSERT_FALSE(BOOT_OPEN_EVENT_ENABLED);
    TEST_ASSERT_FALSE(BOOT_OPEN_BUZZER);
    TEST_ASSERT_FALSE(BOOT_OPEN_CAPTURE);
    TEST_ASSERT_FALSE(BOOT_OPEN_NOTIFY);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_pinout_fixed);
    RUN_TEST(test_levels_marked_unverified);
    RUN_TEST(test_provisional_timing_values);
    RUN_TEST(test_retry_bounds_reproduce_docx_sequence);
    RUN_TEST(test_boot_open_policy_defaults_are_conservative);
    return UNITY_END();
}
