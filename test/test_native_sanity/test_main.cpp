// Native sanity test (PRE-00): xác nhận toolchain host + Unity hoạt động và
// include/config.h biên dịch được ngoài Arduino. KHÔNG kiểm thử chức năng
// nghiệp vụ, không ánh xạ tới TC nào trong Excel.
#include <unity.h>
#include "config.h"
#include "models.h"

void setUp() {}
void tearDown() {}

// Giá trị PROVISIONAL phải khớp docs/DECISIONS.md (P-001..P-003); đổi giá trị thì cập nhật cả hai.
void test_provisional_defaults_match_decisions() {
    TEST_ASSERT_EQUAL_UINT32(50, DOOR_DEBOUNCE_MS);
    TEST_ASSERT_EQUAL_UINT32(30, BUZZER_DEFAULT_DURATION_S);
    const uint32_t expected[] = {5, 10, 20, 40, 60};
    TEST_ASSERT_EQUAL_UINT32_ARRAY(expected, RETRY_BACKOFF_S, 5);
}

// Pinout cố định theo docx 3.2 — không được tự đổi.
void test_pinout_constants() {
    TEST_ASSERT_EQUAL_INT(13, PIN_DOOR_SENSOR);
    TEST_ASSERT_EQUAL_INT(12, PIN_BUZZER);
    TEST_ASSERT_TRUE(SD_MMC_ONE_BIT_MODE);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_provisional_defaults_match_decisions);
    RUN_TEST(test_pinout_constants);
    return UNITY_END();
}
