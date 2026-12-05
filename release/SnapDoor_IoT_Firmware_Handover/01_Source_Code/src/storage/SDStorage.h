#pragma once

#include <Arduino.h>
#include <SD_MMC.h>
#include "PendingStore.h"

namespace snapdoor {

enum class SdInitResult : uint8_t { Ok, NoMemory, MountFailed, NoCard, DirectoryFailed };

struct RecoveryReport {
    bool complete = false;
    uint32_t ready = 0;
    uint32_t acknowledged = 0;
    uint32_t blocked = 0;
    uint32_t invalidReady = 0;
    uint32_t unfinishedFiles = 0;
};

#ifdef SNAPDOOR_HW_TEST_PROFILE
enum class SdDiagnosticResult : uint8_t {
    Ok, Unavailable, ExistingFile, DirectoryFailed, WriteFailed,
    ReadFailed, ContentMismatch, RemoveFailed
};
#endif

// Mount/capture/IO must run in a storage worker, never in the sensor loop.
// Every method serializes filesystem access and releases its lock before return.
class SDStorage : private IStorageIo {
public:
    SDStorage();
    ~SDStorage();
    SDStorage(const SDStorage&) = delete;
    SDStorage& operator=(const SDStorage&) = delete;

    SdInitResult begin();
    void end();
    PendingResult savePending(const char* id, const char* metadata, ImageStatus status,
                              const uint8_t* jpeg, size_t jpegLength);
    PendingResult inspectPending(const char* id);
    PendingResult readMetadata(const char* id, char* out, size_t capacity, size_t& length);
    PendingResult readImage(const char* id, uint8_t* out, size_t capacity, size_t& length);
    PendingResult imageSize(const char* id, size_t& length);
    PendingResult acknowledge(const char* id, StorageProvider provider);
    PendingResult block(const char* id);
    RecoveryReport recover();
    // Returns the lexicographically next complete ID; no lock is held by caller.
    PendingResult nextReady(const char* afterId, char* outId, size_t capacity);
#ifdef SNAPDOOR_HW_TEST_PROFILE
    // Explicit hardware diagnostic only. Uses a separate test directory and
    // the same mutex as Pending; never overwrites a prior diagnostic file.
    SdDiagnosticResult diagnosticWriteRead(const uint8_t* data, size_t length, bool retain);
#endif

private:
    bool available() override;
    bool exists(const char* path) override;
    StorageIoResult writeNew(const char* path, const uint8_t* data, size_t length) override;
    bool renameNew(const char* from, const char* to) override;
    bool read(const char* path, uint8_t* out, size_t capacity, size_t& length) override;
    bool jpegInfo(const char* path, size_t& length, uint8_t head[2], uint8_t tail[2]) override;
    static bool readyId(const char* filename, char* id, size_t capacity);

    SemaphoreHandle_t mutex_ = nullptr;
    bool mounted_ = false;
    PendingStore pending_;
};

}  // namespace snapdoor
