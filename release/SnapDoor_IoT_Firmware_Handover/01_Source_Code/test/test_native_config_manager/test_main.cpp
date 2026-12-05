#include <unity.h>
#include <string.h>
#include "services/ConfigManager.h"

using namespace snapdoor;

class FakeStore : public IConfigStore {
public:
    char data[ConfigManager::kMaxStoredBytes]{};
    bool failWrite = false;
    bool failRead = false;
    int writes = 0;
    StoreRead read(char* out, size_t capacity) override {
        if (failRead) return StoreRead::Error;
        if (!data[0]) return StoreRead::Missing;
        if (strlen(data) >= capacity) return StoreRead::Error;
        strcpy(out, data);
        return StoreRead::Found;
    }
    bool write(const char* value) override {
        if (failWrite || strlen(value) >= sizeof(data)) return false;
        strcpy(data, value);
        ++writes;
        return true;
    }
};

static const char* valid =
    "{\"device_id\":\"SD-123\",\"armed\":true,\"buzzer_enabled\":true,"
    "\"buzzer_duration\":30,\"notification_enabled\":true,\"config_version\":1}";

void setUp() {}
void tearDown() {}

void test_factory_default_is_safe_and_missing_does_not_write() {
    FakeStore store;
    ConfigManager config("SD-123", store);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ConfigLoad::FactoryMissing), static_cast<int>(config.load()));
    auto s = config.snapshot();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ArmMode::Disarmed), static_cast<int>(s.mode));
    TEST_ASSERT_FALSE(s.buzzer_enabled);
    TEST_ASSERT_FALSE(s.notification_enabled);
    TEST_ASSERT_EQUAL_UINT32(0, s.config_version);
    TEST_ASSERT_EQUAL_INT(0, store.writes);
}

void test_apply_idempotent_stale_and_conflict() {
    FakeStore store;
    ConfigManager config("SD-123", store);
    config.load();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ConfigApply::Applied), static_cast<int>(config.applyJson(valid)));
    TEST_ASSERT_EQUAL_UINT32(1, config.snapshot().config_version);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ConfigApply::Unchanged), static_cast<int>(config.applyJson(valid)));
    TEST_ASSERT_EQUAL_INT(1, store.writes);
    const char* conflict = "{\"device_id\":\"SD-123\",\"armed\":false,\"buzzer_enabled\":true,\"buzzer_duration\":30,\"notification_enabled\":true,\"config_version\":1}";
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ConfigApply::Conflict), static_cast<int>(config.applyJson(conflict)));
    const char* newer = "{\"device_id\":\"SD-123\",\"armed\":false,\"buzzer_enabled\":false,\"buzzer_duration\":1,\"notification_enabled\":false,\"config_version\":2}";
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ConfigApply::Applied), static_cast<int>(config.applyJson(newer)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ConfigApply::Stale), static_cast<int>(config.applyJson(valid)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ArmMode::Disarmed), static_cast<int>(config.snapshot().mode));
}

void test_reject_schema_and_range_without_changing_applied() {
    FakeStore store;
    ConfigManager config("SD-123", store);
    config.load();
    const char* invalid[] = {
        "{}",
        "{\"device_id\":\"OTHER\",\"armed\":true,\"buzzer_enabled\":true,\"buzzer_duration\":30,\"notification_enabled\":true,\"config_version\":1}",
        "{\"device_id\":\"SD-123\",\"armed\":1,\"buzzer_enabled\":true,\"buzzer_duration\":30,\"notification_enabled\":true,\"config_version\":1}",
        "{\"device_id\":\"SD-123\",\"armed\":true,\"buzzer_enabled\":true,\"buzzer_duration\":0,\"notification_enabled\":true,\"config_version\":1}",
        "{\"device_id\":\"SD-123\",\"armed\":true,\"buzzer_enabled\":true,\"buzzer_duration\":61,\"notification_enabled\":true,\"config_version\":1}",
        "{\"device_id\":\"SD-123\",\"armed\":true,\"buzzer_enabled\":true,\"buzzer_duration\":30,\"notification_enabled\":true,\"config_version\":0}",
        "{\"device_id\":\"SD-123\",\"armed\":true,\"buzzer_enabled\":true,\"buzzer_duration\":30,\"notification_enabled\":true,\"config_version\":1,\"extra\":1}",
    };
    for (const char* json : invalid) {
        TEST_ASSERT_EQUAL_INT(static_cast<int>(ConfigApply::Invalid), static_cast<int>(config.applyJson(json)));
    }
    TEST_ASSERT_EQUAL_UINT32(0, config.snapshot().config_version);
    TEST_ASSERT_EQUAL_INT(0, store.writes);
}

void test_reboot_restores_last_good_and_corruption_falls_back() {
    FakeStore store;
    ConfigManager first("SD-123", store);
    first.load();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ConfigApply::Applied), static_cast<int>(first.applyJson(valid)));
    ConfigManager reboot("SD-123", store);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ConfigLoad::Loaded), static_cast<int>(reboot.load()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ArmMode::Armed), static_cast<int>(reboot.snapshot().mode));
    store.data[12] = 'X';
    ConfigManager corrupt("SD-123", store);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ConfigLoad::FactoryCorrupt), static_cast<int>(corrupt.load()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ArmMode::Disarmed), static_cast<int>(corrupt.snapshot().mode));
}

void test_persistence_failure_keeps_applied_version() {
    FakeStore store;
    ConfigManager config("SD-123", store);
    config.load();
    store.failWrite = true;
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ConfigApply::StoreError), static_cast<int>(config.applyJson(valid)));
    TEST_ASSERT_EQUAL_UINT32(0, config.snapshot().config_version);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_factory_default_is_safe_and_missing_does_not_write);
    RUN_TEST(test_apply_idempotent_stale_and_conflict);
    RUN_TEST(test_reject_schema_and_range_without_changing_applied);
    RUN_TEST(test_reboot_restores_last_good_and_corruption_falls_back);
    RUN_TEST(test_persistence_failure_keeps_applied_version);
    return UNITY_END();
}
