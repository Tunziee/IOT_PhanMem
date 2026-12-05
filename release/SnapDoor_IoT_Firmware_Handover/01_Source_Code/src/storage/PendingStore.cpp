#include "PendingStore.h"
#include <ArduinoJson.h>
#include <stdio.h>
#include <string.h>
#include "config.h"
#include "hardware/CameraFrame.h"

namespace snapdoor {

bool PendingStore::validId(const char* id) {
    if (!id || !id[0]) return false;
    size_t length = 0;
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(id); *p; ++p) {
        const bool allowed = (*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') ||
                             (*p >= '0' && *p <= '9') || *p == '_' || *p == '-';
        if (!allowed || ++length > 64) return false;
    }
    return true;
}

bool PendingStore::path(char* out, size_t capacity, const char* id, const char* extension) {
    const int count = snprintf(out, capacity, "/pending/%s%s", id, extension);
    return count > 0 && static_cast<size_t>(count) < capacity;
}

bool PendingStore::validMetadata(const char* id, const char* metadata, ImageStatus status) {
    if (!metadata) return false;
    const size_t length = strlen(metadata);
    if (!length || length > cfg::PENDING_MAX_METADATA_BYTES) return false;
    JsonDocument doc;
    if (deserializeJson(doc, metadata) || !doc.is<JsonObject>()) return false;
    JsonObjectConst obj = doc.as<JsonObjectConst>();
    if (!obj["event_id"].is<const char*>() || !obj["image_status"].is<const char*>()) return false;
    const char* expected = status == ImageStatus::Ok ? "OK" :
                           status == ImageStatus::Error ? "ERROR" : nullptr;
    return expected && strcmp(obj["event_id"].as<const char*>(), id) == 0 &&
           strcmp(obj["image_status"].as<const char*>(), expected) == 0;
}

PendingResult PendingStore::save(const char* id, const char* metadata, ImageStatus status,
                                 const uint8_t* jpeg, size_t jpegLength) {
    if (!io_.available()) return PendingResult::Unavailable;
    if (!validId(id)) return PendingResult::InvalidId;
    if (!validMetadata(id, metadata, status)) return PendingResult::InvalidMetadata;
    if (status == ImageStatus::Ok) {
        if (jpegLength > cfg::CAMERA_MAX_JPEG_BYTES) return PendingResult::TooLarge;
        if (!isValidJpeg(jpeg, jpegLength, cfg::CAMERA_MAX_JPEG_BYTES)) return PendingResult::InvalidImage;
    } else if (status != ImageStatus::Error || jpeg || jpegLength) {
        return PendingResult::InvalidImage;
    }
    const char* extensions[] = {".jpg", ".json", ".ready", ".jpg.tmp", ".json.tmp", ".ready.tmp"};
    char paths[6][96]{};
    for (size_t i = 0; i < 6; ++i) {
        if (!path(paths[i], sizeof(paths[i]), id, extensions[i])) return PendingResult::InvalidId;
        if (io_.exists(paths[i])) return PendingResult::Duplicate;
    }
    if (status == ImageStatus::Ok) {
        const StorageIoResult r = io_.writeNew(paths[3], jpeg, jpegLength);
        if (r != StorageIoResult::Ok) return r == StorageIoResult::NoSpace ? PendingResult::NoSpace : PendingResult::WriteFailed;
    }
    const StorageIoResult metadataWrite = io_.writeNew(
        paths[4], reinterpret_cast<const uint8_t*>(metadata), strlen(metadata));
    if (metadataWrite != StorageIoResult::Ok) {
        return metadataWrite == StorageIoResult::NoSpace ? PendingResult::NoSpace : PendingResult::WriteFailed;
    }
    if (status == ImageStatus::Ok && !io_.renameNew(paths[3], paths[0])) return PendingResult::RenameFailed;
    if (!io_.renameNew(paths[4], paths[1])) return PendingResult::RenameFailed;
    static const uint8_t marker[] = {'R','E','A','D','Y','1'};
    const StorageIoResult readyWrite = io_.writeNew(paths[5], marker, sizeof(marker));
    if (readyWrite != StorageIoResult::Ok) {
        return readyWrite == StorageIoResult::NoSpace ? PendingResult::NoSpace : PendingResult::WriteFailed;
    }
    if (!io_.renameNew(paths[5], paths[2])) return PendingResult::RenameFailed;
    return PendingResult::Ok;
}

PendingResult PendingStore::inspect(const char* id) {
    if (!io_.available()) return PendingResult::Unavailable;
    if (!validId(id)) return PendingResult::InvalidId;
    const char* extensions[] = {".jpg", ".json", ".ready", ".jpg.tmp", ".json.tmp", ".ready.tmp"};
    char paths[6][96]{};
    bool found = false;
    for (size_t i = 0; i < 6; ++i) {
        path(paths[i], sizeof(paths[i]), id, extensions[i]);
        found = found || io_.exists(paths[i]);
    }
    if (!io_.exists(paths[2])) return found ? PendingResult::Incomplete : PendingResult::Missing;
    uint8_t marker[7]{};
    size_t length = 0;
    if (!io_.read(paths[2], marker, sizeof(marker), length) || length != 6 ||
        memcmp(marker, "READY1", 6) != 0) return PendingResult::Corrupt;
    char metadata[cfg::PENDING_MAX_METADATA_BYTES + 1]{};
    if (!io_.read(paths[1], reinterpret_cast<uint8_t*>(metadata),
                  sizeof(metadata) - 1, length)) return PendingResult::Corrupt;
    metadata[length] = 0;
    JsonDocument doc;
    if (deserializeJson(doc, metadata) || !doc.is<JsonObject>()) return PendingResult::Corrupt;
    JsonObjectConst obj = doc.as<JsonObjectConst>();
    if (!obj["event_id"].is<const char*>() ||
        strcmp(obj["event_id"].as<const char*>(), id) != 0 ||
        !obj["image_status"].is<const char*>()) return PendingResult::Corrupt;
    const char* imageStatus = obj["image_status"].as<const char*>();
    if (strcmp(imageStatus, "ERROR") == 0) return io_.exists(paths[0]) ? PendingResult::Corrupt : PendingResult::Ok;
    if (strcmp(imageStatus, "OK") != 0) return PendingResult::Corrupt;
    size_t jpegLength = 0;
    uint8_t head[2]{}, tail[2]{};
    if (!io_.jpegInfo(paths[0], jpegLength, head, tail) ||
        jpegLength < 4 || jpegLength > cfg::CAMERA_MAX_JPEG_BYTES ||
        head[0] != 0xFF || head[1] != 0xD8 ||
        tail[0] != 0xFF || tail[1] != 0xD9) return PendingResult::Corrupt;
    return PendingResult::Ok;
}

PendingResult PendingStore::readMetadata(const char* id, char* out, size_t capacity, size_t& length) {
    length = 0;
    if (!out || capacity == 0) return PendingResult::ReadFailed;
    const PendingResult status = inspect(id);
    if (status != PendingResult::Ok) return status;
    char file[96];
    path(file, sizeof(file), id, ".json");
    if (!io_.read(file, reinterpret_cast<uint8_t*>(out), capacity - 1, length)) return PendingResult::ReadFailed;
    out[length] = 0;
    return PendingResult::Ok;
}

PendingResult PendingStore::readImage(const char* id, uint8_t* out, size_t capacity, size_t& length) {
    length = 0;
    if (!out || !capacity) return PendingResult::ReadFailed;
    const PendingResult status = inspect(id);
    if (status != PendingResult::Ok) return status;
    char file[96];
    path(file, sizeof(file), id, ".jpg");
    if (!io_.exists(file)) return PendingResult::Missing;  // metadata-only ERROR record
    if (!io_.read(file, out, capacity, length) ||
        !isValidJpeg(out, length, cfg::CAMERA_MAX_JPEG_BYTES)) return PendingResult::ReadFailed;
    return PendingResult::Ok;
}

PendingResult PendingStore::imageSize(const char* id, size_t& length) {
    length = 0;
    const PendingResult state = inspect(id);
    if (state != PendingResult::Ok) return state;
    char file[96];
    path(file, sizeof(file), id, ".jpg");
    if (!io_.exists(file)) return PendingResult::Missing;
    uint8_t head[2]{}, tail[2]{};
    if (!io_.jpegInfo(file, length, head, tail) || length < 4 ||
        length > cfg::CAMERA_MAX_JPEG_BYTES || head[0] != 0xff ||
        head[1] != 0xd8 || tail[0] != 0xff || tail[1] != 0xd9)
        return PendingResult::Corrupt;
    return PendingResult::Ok;
}

bool PendingStore::acknowledged(const char* id) {
    if (!io_.available() || !validId(id)) return false;
    char file[96];
    if (!path(file, sizeof(file), id, ".ack") || !io_.exists(file)) return false;
    uint8_t marker[9]{};
    size_t length = 0;
    return io_.read(file, marker, sizeof(marker), length) && length == 8 &&
           memcmp(marker, "SYNCED1", 7) == 0 &&
           (marker[7] == 'F' || marker[7] == 'S');
}

bool PendingStore::markerMatches(const char* file, const uint8_t* expected, size_t length) {
    uint8_t actual[9]{};
    size_t actualLength = 0;
    return length <= sizeof(actual) && io_.read(file, actual, sizeof(actual), actualLength) &&
           actualLength == length && memcmp(actual, expected, length) == 0;
}

PendingResult PendingStore::quarantine(const char* file) {
    if (!io_.exists(file)) return PendingResult::Ok;
    // Never overwrite diagnostic evidence or the event payload. Exhaustion fails closed.
    for (unsigned slot = 0; slot < cfg::PENDING_ACK_QUARANTINE_SLOTS; ++slot) {
        char destination[112]{};
        const int n = snprintf(destination, sizeof(destination), "%s.bad%u", file, slot);
        if (n <= 0 || static_cast<size_t>(n) >= sizeof(destination)) return PendingResult::InvalidId;
        if (!io_.exists(destination))
            return io_.renameNew(file, destination) ? PendingResult::Ok : PendingResult::RenameFailed;
    }
    return PendingResult::NoSpace;
}

PendingResult PendingStore::acknowledge(const char* id, StorageProvider provider) {
    const PendingResult state = inspect(id);
    if (state != PendingResult::Ok) return state;
    if (provider != StorageProvider::Firebase && provider != StorageProvider::Supabase)
        return PendingResult::InvalidMetadata;
    char file[96]{}, temporary[96]{};
    if (!path(file, sizeof(file), id, ".ack") ||
        !path(temporary, sizeof(temporary), id, ".ack.tmp")) return PendingResult::InvalidId;
    uint8_t marker[8] = {'S','Y','N','C','E','D','1',
                         provider == StorageProvider::Firebase ? uint8_t('F') : uint8_t('S')};
    if (io_.exists(file)) {
        uint8_t existing[9]{};
        size_t existingLength = 0;
        if (!io_.read(file, existing, sizeof(existing), existingLength)) return PendingResult::ReadFailed;
        if (existingLength == sizeof(marker) && memcmp(existing, marker, sizeof(marker)) == 0)
            return PendingResult::Ok;
        // A valid marker for a different provider is a conflict, not damage.
        if (existingLength == sizeof(marker) && memcmp(existing, "SYNCED1", 7) == 0 &&
            (existing[7] == 'F' || existing[7] == 'S')) return PendingResult::Corrupt;
        const PendingResult moved = quarantine(file);
        if (moved != PendingResult::Ok) return moved;
    }
    const PendingResult oldTemporary = quarantine(temporary);
    if (oldTemporary != PendingResult::Ok) return oldTemporary;
    const StorageIoResult written = io_.writeNew(temporary, marker, sizeof(marker));
    if (written != StorageIoResult::Ok)
        return written == StorageIoResult::NoSpace ? PendingResult::NoSpace : PendingResult::WriteFailed;
    if (!markerMatches(temporary, marker, sizeof(marker))) return PendingResult::ReadFailed;
    if (!io_.renameNew(temporary, file)) return PendingResult::RenameFailed;
    return markerMatches(file, marker, sizeof(marker)) ? PendingResult::Ok : PendingResult::ReadFailed;
}

bool PendingStore::blocked(const char* id) {
    if (!io_.available() || !validId(id)) return false;
    char file[96];
    if (!path(file, sizeof(file), id, ".blocked") || !io_.exists(file)) return false;
    uint8_t marker[7]{};
    size_t length = 0;
    return io_.read(file, marker, sizeof(marker), length) &&
           length == 6 && memcmp(marker, "BLOCK1", 6) == 0;
}

PendingResult PendingStore::block(const char* id) {
    const PendingResult state = inspect(id);
    if (state != PendingResult::Ok) return state;
    if (blocked(id)) return PendingResult::Ok;
    char file[96];
    if (!path(file, sizeof(file), id, ".blocked")) return PendingResult::InvalidId;
    if (io_.exists(file)) return PendingResult::Corrupt;
    static const uint8_t marker[] = {'B','L','O','C','K','1'};
    const StorageIoResult written = io_.writeNew(file, marker, sizeof(marker));
    if (written != StorageIoResult::Ok)
        return written == StorageIoResult::NoSpace ? PendingResult::NoSpace : PendingResult::WriteFailed;
    return blocked(id) ? PendingResult::Ok : PendingResult::ReadFailed;
}

}  // namespace snapdoor
