#include <unity.h>
#include <map>
#include <string>
#include <vector>
#include <cstring>
#include "config.h"
#include "storage/PendingStore.h"

using namespace snapdoor;

class FakeStorage : public IStorageIo {
public:
    std::map<std::string, std::vector<uint8_t>> files;
    bool online = true;
    size_t capacity = 1000000;
    int failWriteNumber = 0;
    int failRenameNumber = 0;
    int failReadNumber = 0;
    int writes = 0;
    int renames = 0;
    int reads = 0;
    bool available() override { return online; }
    bool exists(const char* path) override { return files.count(path) != 0; }
    StorageIoResult writeNew(const char* path, const uint8_t* data, size_t length) override {
        ++writes;
        if (exists(path)) return StorageIoResult::Failed;
        if (failWriteNumber == writes) {
            files[path] = std::vector<uint8_t>(data, data + length / 2);
            return StorageIoResult::Failed;
        }
        size_t used = 0;
        for (const auto& item : files) used += item.second.size();
        if (length > capacity - (used < capacity ? used : capacity)) return StorageIoResult::NoSpace;
        files[path] = std::vector<uint8_t>(data, data + length);
        return StorageIoResult::Ok;
    }
    bool renameNew(const char* from, const char* to) override {
        ++renames;
        if (renames == failRenameNumber || !exists(from) || exists(to)) return false;
        files[to] = std::move(files[from]);
        files.erase(from);
        return true;
    }
    bool read(const char* path, uint8_t* out, size_t cap, size_t& length) override {
        if (++reads == failReadNumber) return false;
        auto it = files.find(path);
        if (it == files.end() || it->second.size() > cap) return false;
        length = it->second.size();
        memcpy(out, it->second.data(), length);
        return true;
    }
    bool jpegInfo(const char* path, size_t& length, uint8_t head[2], uint8_t tail[2]) override {
        auto it = files.find(path);
        if (it == files.end() || it->second.size() < 4) return false;
        const auto& bytes = it->second;
        length = bytes.size();
        head[0] = bytes[0]; head[1] = bytes[1];
        tail[0] = bytes[length - 2]; tail[1] = bytes[length - 1];
        return true;
    }
};

static const uint8_t jpeg[] = {0xFF, 0xD8, 0x01, 0x02, 0xFF, 0xD9};
static const char* okMeta = "{\"event_id\":\"SD-1\",\"image_status\":\"OK\"}";
static const char* errorMeta = "{\"event_id\":\"SD-2\",\"image_status\":\"ERROR\"}";
static int asInt(PendingResult r) { return static_cast<int>(r); }
void setUp() {}
void tearDown() {}

void test_save_ready_and_read_both_files() {
    FakeStorage fs;
    PendingStore store(fs);
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Ok), asInt(store.save("SD-1", okMeta, ImageStatus::Ok, jpeg, sizeof(jpeg))));
    TEST_ASSERT_TRUE(fs.exists("/pending/SD-1.ready"));
    TEST_ASSERT_FALSE(fs.exists("/pending/SD-1.ready.tmp"));
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Ok), asInt(store.inspect("SD-1")));
    char metadata[100]{}; size_t size = 0;
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Ok), asInt(store.readMetadata("SD-1", metadata, sizeof(metadata), size)));
    TEST_ASSERT_EQUAL_STRING(okMeta, metadata);
    uint8_t image[16]{};
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Ok), asInt(store.readImage("SD-1", image, sizeof(image), size)));
    TEST_ASSERT_EQUAL_UINT32(sizeof(jpeg), size);
    TEST_ASSERT_EQUAL_MEMORY(jpeg, image, sizeof(jpeg));
}

void test_capture_error_is_metadata_only() {
    FakeStorage fs;
    PendingStore store(fs);
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Ok), asInt(store.save("SD-2", errorMeta, ImageStatus::Error, nullptr, 0)));
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Ok), asInt(store.inspect("SD-2")));
    TEST_ASSERT_FALSE(fs.exists("/pending/SD-2.jpg"));
}

void test_reject_duplicate_and_path_traversal() {
    FakeStorage fs;
    PendingStore store(fs);
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::InvalidId), asInt(store.save("../SD-1", okMeta, ImageStatus::Ok, jpeg, sizeof(jpeg))));
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::InvalidId), asInt(store.save("SD/1", okMeta, ImageStatus::Ok, jpeg, sizeof(jpeg))));
    store.save("SD-1", okMeta, ImageStatus::Ok, jpeg, sizeof(jpeg));
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Duplicate), asInt(store.save("SD-1", okMeta, ImageStatus::Ok, jpeg, sizeof(jpeg))));
    TEST_ASSERT_EQUAL_INT(3, fs.files.size());
}

void test_bad_metadata_and_jpeg_rejected_before_write() {
    FakeStorage fs;
    PendingStore store(fs);
    const uint8_t bad[] = {1, 2, 3, 4};
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::InvalidMetadata), asInt(store.save("SD-1", "{}", ImageStatus::Ok, jpeg, sizeof(jpeg))));
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::InvalidMetadata), asInt(store.save("SD-1", errorMeta, ImageStatus::Ok, jpeg, sizeof(jpeg))));
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::InvalidImage), asInt(store.save("SD-1", okMeta, ImageStatus::Ok, bad, sizeof(bad))));
    TEST_ASSERT_EQUAL_INT(0, fs.files.size());
}

void test_card_full_never_writes_ready() {
    FakeStorage fs;
    fs.capacity = 8;
    PendingStore store(fs);
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::NoSpace), asInt(store.save("SD-1", okMeta, ImageStatus::Ok, jpeg, sizeof(jpeg))));
    TEST_ASSERT_FALSE(fs.exists("/pending/SD-1.ready"));
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Incomplete), asInt(store.inspect("SD-1")));
}

void test_partial_write_and_rename_failure_remain_incomplete() {
    FakeStorage fs;
    fs.failWriteNumber = 2;
    PendingStore store(fs);
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::WriteFailed), asInt(store.save("SD-1", okMeta, ImageStatus::Ok, jpeg, sizeof(jpeg))));
    TEST_ASSERT_FALSE(fs.exists("/pending/SD-1.ready"));
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Incomplete), asInt(store.inspect("SD-1")));
    FakeStorage other;
    other.failRenameNumber = 1;
    PendingStore second(other);
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::RenameFailed), asInt(second.save("SD-1", okMeta, ImageStatus::Ok, jpeg, sizeof(jpeg))));
    TEST_ASSERT_FALSE(other.exists("/pending/SD-1.ready"));
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Incomplete), asInt(second.inspect("SD-1")));
}

void test_corrupt_file_or_missing_image_is_not_ready() {
    FakeStorage fs;
    PendingStore store(fs);
    store.save("SD-1", okMeta, ImageStatus::Ok, jpeg, sizeof(jpeg));
    fs.files["/pending/SD-1.jpg"][5] = 0;
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Corrupt), asInt(store.inspect("SD-1")));
    fs.files["/pending/SD-1.jpg"] = std::vector<uint8_t>(jpeg, jpeg + sizeof(jpeg));
    fs.files.erase("/pending/SD-1.jpg");
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Corrupt), asInt(store.inspect("SD-1")));
}

void test_missing_card_and_unfinished_crash_state() {
    FakeStorage fs;
    PendingStore store(fs);
    fs.online = false;
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Unavailable), asInt(store.save("SD-1", okMeta, ImageStatus::Ok, jpeg, sizeof(jpeg))));
    fs.online = true;
    fs.files["/pending/SD-1.json.tmp"] = {1, 2, 3};
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Incomplete), asInt(store.inspect("SD-1")));
    TEST_ASSERT_EQUAL_INT(asInt(PendingResult::Duplicate), asInt(store.save("SD-1", okMeta, ImageStatus::Ok, jpeg, sizeof(jpeg))));
}

void test_ack_marker_survives_reboot_without_removing_pending() {
    FakeStorage fs;
    PendingStore first(fs);
    TEST_ASSERT_EQUAL(PendingResult::Ok, first.save("SD-1", okMeta, ImageStatus::Ok, jpeg, sizeof(jpeg)));
    TEST_ASSERT_EQUAL(PendingResult::Ok, first.acknowledge("SD-1", StorageProvider::Firebase));
    PendingStore afterReboot(fs);
    TEST_ASSERT_TRUE(afterReboot.acknowledged("SD-1"));
    TEST_ASSERT_EQUAL(PendingResult::Ok, afterReboot.inspect("SD-1"));
    TEST_ASSERT_TRUE(fs.exists("/pending/SD-1.ready"));
    TEST_ASSERT_TRUE(fs.exists("/pending/SD-1.jpg"));
    TEST_ASSERT_EQUAL(PendingResult::Ok, afterReboot.acknowledge("SD-1", StorageProvider::Firebase));
}

void test_partial_ack_write_never_claims_synced() {
    FakeStorage fs;
    PendingStore store(fs);
    TEST_ASSERT_EQUAL(PendingResult::Ok, store.save("SD-2", errorMeta, ImageStatus::Error, nullptr, 0));
    fs.failWriteNumber = fs.writes + 1;
    TEST_ASSERT_EQUAL(PendingResult::WriteFailed,
        store.acknowledge("SD-2", StorageProvider::Supabase));
    TEST_ASSERT_FALSE(store.acknowledged("SD-2"));
    TEST_ASSERT_EQUAL(PendingResult::Ok, store.inspect("SD-2"));
    TEST_ASSERT_TRUE(fs.exists("/pending/SD-2.ack.tmp"));
    TEST_ASSERT_EQUAL(PendingResult::Ok,
        store.acknowledge("SD-2", StorageProvider::Supabase));
    TEST_ASSERT_TRUE(store.acknowledged("SD-2"));
    TEST_ASSERT_TRUE(fs.exists("/pending/SD-2.ack.tmp.bad0"));
}

void test_corrupt_ack_recovery_preserves_event_and_conflict() {
    FakeStorage fs;
    PendingStore store(fs);
    TEST_ASSERT_EQUAL(PendingResult::Ok, store.save("SD-1", okMeta, ImageStatus::Ok, jpeg, sizeof(jpeg)));
    const auto originalJpeg = fs.files["/pending/SD-1.jpg"];
    const auto originalJson = fs.files["/pending/SD-1.json"];
    const auto originalReady = fs.files["/pending/SD-1.ready"];
    fs.files["/pending/SD-1.ack"] = {'S','Y','N'};
    TEST_ASSERT_FALSE(store.acknowledged("SD-1"));
    TEST_ASSERT_EQUAL(PendingResult::Ok, store.acknowledge("SD-1", StorageProvider::Firebase));
    TEST_ASSERT_TRUE(store.acknowledged("SD-1"));
    TEST_ASSERT_TRUE(fs.exists("/pending/SD-1.ack.bad0"));
    TEST_ASSERT_EQUAL_MEMORY(originalJpeg.data(), fs.files["/pending/SD-1.jpg"].data(), originalJpeg.size());
    TEST_ASSERT_EQUAL_MEMORY(originalJson.data(), fs.files["/pending/SD-1.json"].data(), originalJson.size());
    TEST_ASSERT_EQUAL_MEMORY(originalReady.data(), fs.files["/pending/SD-1.ready"].data(), originalReady.size());
    TEST_ASSERT_EQUAL(PendingResult::Ok, store.acknowledge("SD-1", StorageProvider::Firebase));
    TEST_ASSERT_EQUAL(PendingResult::Corrupt, store.acknowledge("SD-1", StorageProvider::Supabase));
    TEST_ASSERT_FALSE(fs.exists("/pending/SD-1.ack.bad1"));
}

void test_ack_rename_and_read_failure_retry_without_false_ack() {
    FakeStorage fs;
    PendingStore store(fs);
    TEST_ASSERT_EQUAL(PendingResult::Ok, store.save("SD-2", errorMeta, ImageStatus::Error, nullptr, 0));
    fs.failRenameNumber = fs.renames + 1;
    TEST_ASSERT_EQUAL(PendingResult::RenameFailed, store.acknowledge("SD-2", StorageProvider::Supabase));
    TEST_ASSERT_FALSE(store.acknowledged("SD-2"));
    TEST_ASSERT_TRUE(fs.exists("/pending/SD-2.ack.tmp"));
    TEST_ASSERT_EQUAL(PendingResult::Ok, store.acknowledge("SD-2", StorageProvider::Supabase));
    TEST_ASSERT_TRUE(fs.exists("/pending/SD-2.ack.tmp.bad0"));
    TEST_ASSERT_TRUE(store.acknowledged("SD-2"));
}

void test_ack_readback_failure_does_not_claim_local_ack() {
    FakeStorage fs;
    PendingStore store(fs);
    TEST_ASSERT_EQUAL(PendingResult::Ok, store.save("SD-2", errorMeta, ImageStatus::Error, nullptr, 0));
    // inspect() reads .ready and .json before the temporary marker readback.
    fs.failReadNumber = fs.reads + 3;
    TEST_ASSERT_EQUAL(PendingResult::ReadFailed, store.acknowledge("SD-2", StorageProvider::Supabase));
    TEST_ASSERT_FALSE(store.acknowledged("SD-2"));
    TEST_ASSERT_TRUE(fs.exists("/pending/SD-2.ack.tmp"));
    PendingStore afterReboot(fs);
    TEST_ASSERT_EQUAL(PendingResult::Ok, afterReboot.acknowledge("SD-2", StorageProvider::Supabase));
    TEST_ASSERT_TRUE(afterReboot.acknowledged("SD-2"));
}

void test_corrupt_ack_quarantine_rename_failure_is_non_destructive() {
    FakeStorage fs;
    PendingStore store(fs);
    TEST_ASSERT_EQUAL(PendingResult::Ok, store.save("SD-2", errorMeta, ImageStatus::Error, nullptr, 0));
    fs.files["/pending/SD-2.ack"] = {'X'};
    fs.failRenameNumber = fs.renames + 1;
    TEST_ASSERT_EQUAL(PendingResult::RenameFailed, store.acknowledge("SD-2", StorageProvider::Supabase));
    TEST_ASSERT_FALSE(store.acknowledged("SD-2"));
    TEST_ASSERT_TRUE(fs.exists("/pending/SD-2.ack"));
    TEST_ASSERT_EQUAL(PendingResult::Ok, store.acknowledge("SD-2", StorageProvider::Supabase));
    TEST_ASSERT_TRUE(fs.exists("/pending/SD-2.ack.bad0"));
    TEST_ASSERT_TRUE(store.acknowledged("SD-2"));
}

void test_ack_final_readback_failure_is_durable_after_reboot() {
    FakeStorage fs;
    PendingStore store(fs);
    TEST_ASSERT_EQUAL(PendingResult::Ok, store.save("SD-2", errorMeta, ImageStatus::Error, nullptr, 0));
    fs.failReadNumber = fs.reads + 4; // inspect ready/json, temp readback, final readback
    TEST_ASSERT_EQUAL(PendingResult::ReadFailed, store.acknowledge("SD-2", StorageProvider::Supabase));
    PendingStore afterReboot(fs);
    TEST_ASSERT_TRUE(afterReboot.acknowledged("SD-2"));
    TEST_ASSERT_EQUAL(PendingResult::Ok, afterReboot.acknowledge("SD-2", StorageProvider::Supabase));
}

void test_ack_full_card_does_not_touch_event() {
    FakeStorage fs;
    PendingStore store(fs);
    TEST_ASSERT_EQUAL(PendingResult::Ok, store.save("SD-2", errorMeta, ImageStatus::Error, nullptr, 0));
    fs.capacity = 0;
    TEST_ASSERT_EQUAL(PendingResult::NoSpace, store.acknowledge("SD-2", StorageProvider::Supabase));
    TEST_ASSERT_FALSE(store.acknowledged("SD-2"));
    TEST_ASSERT_EQUAL(PendingResult::Ok, store.inspect("SD-2"));
}

void test_terminal_block_marker_survives_reboot() {
    FakeStorage fs;
    PendingStore first(fs);
    TEST_ASSERT_EQUAL(PendingResult::Ok, first.save("SD-1", okMeta, ImageStatus::Ok, jpeg, sizeof(jpeg)));
    TEST_ASSERT_EQUAL(PendingResult::Ok, first.block("SD-1"));
    PendingStore afterReboot(fs);
    TEST_ASSERT_TRUE(afterReboot.blocked("SD-1"));
    TEST_ASSERT_FALSE(afterReboot.acknowledged("SD-1"));
    TEST_ASSERT_EQUAL(PendingResult::Ok, afterReboot.inspect("SD-1"));
    TEST_ASSERT_TRUE(fs.exists("/pending/SD-1.ready"));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_save_ready_and_read_both_files);
    RUN_TEST(test_capture_error_is_metadata_only);
    RUN_TEST(test_reject_duplicate_and_path_traversal);
    RUN_TEST(test_bad_metadata_and_jpeg_rejected_before_write);
    RUN_TEST(test_card_full_never_writes_ready);
    RUN_TEST(test_partial_write_and_rename_failure_remain_incomplete);
    RUN_TEST(test_corrupt_file_or_missing_image_is_not_ready);
    RUN_TEST(test_missing_card_and_unfinished_crash_state);
    RUN_TEST(test_ack_marker_survives_reboot_without_removing_pending);
    RUN_TEST(test_partial_ack_write_never_claims_synced);
    RUN_TEST(test_corrupt_ack_recovery_preserves_event_and_conflict);
    RUN_TEST(test_ack_rename_and_read_failure_retry_without_false_ack);
    RUN_TEST(test_ack_readback_failure_does_not_claim_local_ack);
    RUN_TEST(test_corrupt_ack_quarantine_rename_failure_is_non_destructive);
    RUN_TEST(test_ack_final_readback_failure_is_durable_after_reboot);
    RUN_TEST(test_ack_full_card_does_not_touch_event);
    RUN_TEST(test_terminal_block_marker_survives_reboot);
    return UNITY_END();
}
