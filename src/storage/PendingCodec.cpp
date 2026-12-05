#include "PendingCodec.h"
#include <ArduinoJson.h>
#include <stdio.h>
#include <string.h>
#include "cloud/CloudAdapter.h"
#include "storage/PendingStore.h"

namespace snapdoor {

bool PendingCodec::encode(const EventRecord& e, const char* deviceId,
                          char* out, size_t capacity, size_t& length) {
    char imagePath[96]{};
    const char* path = nullptr;
    if (e.image_status == ImageStatus::Ok) {
        const int n = snprintf(imagePath, sizeof(imagePath), "/pending/%s.jpg", e.event_id);
        if (n <= 0 || static_cast<size_t>(n) >= sizeof(imagePath)) return false;
        path = imagePath;
    }
    return CloudAdapter::serializeMetadata(e, deviceId, StorageProvider::SdCard,
                                            path, out, capacity, length);
}

static bool copyText(JsonVariantConst v, char* out, size_t capacity) {
    if (!v.is<const char*>()) return false;
    const char* value = v.as<const char*>();
    const size_t n = strlen(value);
    if (n >= capacity) return false;
    memcpy(out, value, n + 1);
    return true;
}

bool PendingCodec::decode(const char* json, const char* id, EventRecord& e) {
    if (!json || !PendingStore::validId(id)) return false;
    JsonDocument doc;
    if (deserializeJson(doc, json) || !doc.is<JsonObject>()) return false;
    JsonObjectConst o = doc.as<JsonObjectConst>();
    EventRecord parsed{};
    if (!copyText(o["event_id"], parsed.event_id, sizeof(parsed.event_id)) ||
        strcmp(parsed.event_id, id) != 0 ||
        !PendingStore::validId(o["device_id"].as<const char*>()) ||
        !copyText(o["boot_id"], parsed.boot_id, sizeof(parsed.boot_id)) ||
        !o["storage_provider"].is<const char*>() ||
        strcmp(o["storage_provider"].as<const char*>(), "sdcard") != 0 ||
        !o["sync_status"].is<const char*>() ||
        strcmp(o["sync_status"].as<const char*>(), "PENDING") != 0 ||
        !o["time_valid"].is<bool>() || !o["armed"].is<bool>() ||
        !o["buzzer_enabled"].is<bool>() ||
        !o["notification_enabled"].is<bool>() ||
        !o["buzzer_duration_sec"].is<uint32_t>() ||
        !o["config_version"].is<uint32_t>() ||
        !o["confirmed_ms"].is<uint32_t>() ||
        !o["observed_ms"].is<uint32_t>() ||
        !o["buzzer"].is<bool>() ||
        !o["buzzer_requested"].is<bool>() ||
        !o["capture_requested"].is<bool>() ||
        !o["notify_requested"].is<bool>()) return false;
    const char* type = o["event_type"].as<const char*>();
    const char* door = o["door_status"].as<const char*>();
    const char* image = o["image_status"].as<const char*>();
    if (!type || !door || !image) return false;
    if (!strcmp(type, "DOOR_OPEN")) parsed.type = EventType::DoorOpen;
    else if (!strcmp(type, "BOOT_OPEN")) parsed.type = EventType::BootOpen;
    else if (!strcmp(type, "TEST_CAPTURE")) parsed.type = EventType::TestCapture;
    else return false;
    if (!strcmp(door, "OPEN")) parsed.door = DoorState::Open;
    else if (!strcmp(door, "CLOSED")) parsed.door = DoorState::Closed;
    else return false;
    if (!strcmp(image, "OK")) parsed.image_status = ImageStatus::Ok;
    else if (!strcmp(image, "ERROR")) parsed.image_status = ImageStatus::Error;
    else return false;
    parsed.time_valid = o["time_valid"].as<bool>();
    if (parsed.time_valid) {
        if (!copyText(o["timestamp"], parsed.timestamp_utc, sizeof(parsed.timestamp_utc)) ||
            !parsed.timestamp_utc[0]) return false;
    } else if (!o["timestamp"].isNull()) return false;
    parsed.config.mode = o["armed"].as<bool>() ? ArmMode::Armed : ArmMode::Disarmed;
    parsed.config.buzzer_enabled = o["buzzer_enabled"].as<bool>();
    parsed.config.buzzer_duration_sec = o["buzzer_duration_sec"].as<uint32_t>();
    parsed.config.notification_enabled = o["notification_enabled"].as<bool>();
    parsed.config.config_version = o["config_version"].as<uint32_t>();
    parsed.confirmed_ms = o["confirmed_ms"].as<uint32_t>();
    parsed.observed_ms = o["observed_ms"].as<uint32_t>();
    parsed.buzzer_started = o["buzzer"].as<bool>();
    parsed.buzzer_requested = o["buzzer_requested"].as<bool>();
    parsed.capture_requested = o["capture_requested"].as<bool>();
    parsed.notify_requested = o["notify_requested"].as<bool>();
    parsed.storage_provider = StorageProvider::SdCard;
    parsed.sync_status = SyncStatus::Pending;
    if (!o["prior_cloud_partial"].isNull()) {
        if (!o["prior_cloud_partial"].is<bool>()) return false;
        parsed.prior_cloud_partial = o["prior_cloud_partial"].as<bool>();
    }
    if (!o["prior_cloud_unverified"].isNull()) {
        if (!o["prior_cloud_unverified"].is<bool>()) return false;
        parsed.prior_cloud_unverified = o["prior_cloud_unverified"].as<bool>();
    }
    const char* object = o["image_path"].as<const char*>();
    char expected[96]{};
    if (parsed.image_status == ImageStatus::Ok) {
        snprintf(expected, sizeof(expected), "/pending/%s.jpg", id);
        if (!object || strcmp(object, expected) != 0) return false;
    } else if (!o["image_path"].isNull()) return false;
    e = parsed;
    return true;
}

} // namespace snapdoor
