#include <unity.h>
#include "hardware/BuzzerTimer.h"

using namespace snapdoor;
void setUp() {}
void tearDown() {}

void test_timer_boundary_and_stop() {
    BuzzerTimer t;
    TEST_ASSERT_TRUE(t.start(100, 1));
    t.update(1099);
    TEST_ASSERT_TRUE(t.active());
    t.update(1100);
    TEST_ASSERT_FALSE(t.active());
    TEST_ASSERT_TRUE(t.start(1200, 30));
    t.stop();
    TEST_ASSERT_FALSE(t.active());
}

void test_invalid_duration_does_not_extend_alarm() {
    BuzzerTimer t;
    TEST_ASSERT_FALSE(t.start(0, 0));
    TEST_ASSERT_FALSE(t.active());
    TEST_ASSERT_TRUE(t.start(100, 1));
    TEST_ASSERT_FALSE(t.start(200, 61));
    t.update(1100);
    TEST_ASSERT_FALSE(t.active());
}

void test_retrigger_restarts_provisional_timer() {
    BuzzerTimer t;
    t.start(0, 1);
    t.start(500, 1);
    t.update(1000);
    TEST_ASSERT_TRUE(t.active());
    t.update(1500);
    TEST_ASSERT_FALSE(t.active());
}

void test_rollover_and_max_duration() {
    BuzzerTimer t;
    TEST_ASSERT_TRUE(t.start(0xFFFFFFF0U, 1));
    t.update(0x000003D7U);
    TEST_ASSERT_TRUE(t.active());
    t.update(0x000003D8U);
    TEST_ASSERT_FALSE(t.active());
    TEST_ASSERT_TRUE(t.start(0, 60));
    t.update(60000);
    TEST_ASSERT_FALSE(t.active());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_timer_boundary_and_stop);
    RUN_TEST(test_invalid_duration_does_not_extend_alarm);
    RUN_TEST(test_retrigger_restarts_provisional_timer);
    RUN_TEST(test_rollover_and_max_duration);
    return UNITY_END();
}
