#pragma once

#include <stddef.h>
#include <stdint.h>
#include "models.h"

namespace snapdoor {

enum class StorageIoResult : uint8_t { Ok, NoSpace, Failed };
enum class PendingResult : uint8_t {
    Ok, Unavailable, InvalidId, InvalidMetadata, InvalidImage,
    TooLarge, Duplicate, NoSpace, WriteFailed, RenameFailed,
    Missing, Incomplete, Corrupt, ReadFailed
};

// Backend operations are serialized by the caller (SDStorage mutex).
class IStorageIo {
public:
    virtual ~IStorageIo() = default;
    virtual bool available() = 0;
    virtual bool exists(const char* path) = 0;
    virtual StorageIoResult writeNew(const char* path, const uint8_t* bytes, size_t length) = 0;
    virtual bool renameNew(const char* from, const char* to) = 0;
    virtual bool read(const char* path, uint8_t* out, size_t capacity, size_t& length) = 0;
    virtual bool jpegInfo(const char* path, size_t& length, uint8_t head[2], uint8_t tail[2]) = 0;
};

class PendingStore {
public:
    explicit PendingStore(IStorageIo& io) : io_(io) {}
    static bool validId(const char* id);
    PendingResult save(const char* id, const char* metadata, ImageStatus imageStatus,
                       const uint8_t* jpeg, size_t jpegLength);
    PendingResult inspect(const char* id);
    PendingResult readMetadata(const char* id, char* out, size_t capacity, size_t& length);
    PendingResult readImage(const char* id, uint8_t* out, size_t capacity, size_t& length);
    PendingResult imageSize(const char* id, size_t& length);
    PendingResult acknowledge(const char* id, StorageProvider provider);
    bool acknowledged(const char* id);
    PendingResult block(const char* id);
    bool blocked(const char* id);

private:
    static bool path(char* out, size_t capacity, const char* id, const char* extension);
    static bool validMetadata(const char* id, const char* metadata, ImageStatus status);
    bool markerMatches(const char* file, const uint8_t* expected, size_t length);
    PendingResult quarantine(const char* file);
    IStorageIo& io_;
};

}  // namespace snapdoor
