#include <unity.h>
#include "hardware/DoorSensorCore.h"

using namespace snapdoor;
void setUp() {}
void tearDown() {}

void test_boot_open_is_status_only() {
    DoorSensorCore sensor(true, 50);
    sensor.begin(true, 0);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DoorState::Open), static_cast<int>(sensor.state()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DoorTransition::None), static_cast<int>(sensor.sample(true, 100)));
}

void test_open_once_then_rearm_after_stable_close() {
    DoorSensorCore s(true, 50);
    s.begin(false, 0);
    TEST_ASSERT_EQUAL_INT(0, static_cast<int>(s.sample(true, 10)));
    TEST_ASSERT_EQUAL_INT(0, static_cast<int>(s.sample(true, 59)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DoorTransition::Opened), static_cast<int>(s.sample(true, 60)));
    TEST_ASSERT_EQUAL_INT(0, static_cast<int>(s.sample(true, 60000)));
    s.sample(false, 60001);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DoorTransition::Closed), static_cast<int>(s.sample(false, 60051)));
    s.sample(true, 60052);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DoorTransition::Opened), static_cast<int>(s.sample(true, 60102)));
}

void test_bounce_and_49ms_are_rejected() {
    DoorSensorCore s(true, 50);
    s.begin(false, 0);
    s.sample(true, 1);
    TEST_ASSERT_EQUAL_INT(0, static_cast<int>(s.sample(true, 50)));
    s.sample(false, 50);
    TEST_ASSERT_EQUAL_INT(0, static_cast<int>(s.sample(true, 55)));
    TEST_ASSERT_EQUAL_INT(0, static_cast<int>(s.sample(true, 104)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DoorTransition::Opened), static_cast<int>(s.sample(true, 105)));
}

void test_both_edges_and_inverse_polarity() {
    DoorSensorCore s(false, 50);
    s.begin(true, 0);
    s.sample(false, 1);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DoorTransition::Opened), static_cast<int>(s.sample(false, 51)));
    s.sample(true, 52);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DoorTransition::Closed), static_cast<int>(s.sample(true, 102)));
}

void test_millis_rollover() {
    DoorSensorCore s(true, 50);
    s.begin(false, 0xFFFFFFF0U);
    s.sample(true, 0xFFFFFFF0U);
    TEST_ASSERT_EQUAL_INT(0, static_cast<int>(s.sample(true, 0x00000021U)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(DoorTransition::Opened), static_cast<int>(s.sample(true, 0x00000022U)));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_boot_open_is_status_only);
    RUN_TEST(test_open_once_then_rearm_after_stable_close);
    RUN_TEST(test_bounce_and_49ms_are_rejected);
    RUN_TEST(test_both_edges_and_inverse_polarity);
    RUN_TEST(test_millis_rollover);
    return UNITY_END();
}
