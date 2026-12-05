#include "ConfigManager.h"
#include <ArduinoJson.h>
#include <stdio.h>
#include <string.h>
#include "config.h"

namespace snapdoor {

ConfigManager::ConfigManager(const char* deviceId, IConfigStore& store) : store_(store) {
    if (deviceId) snprintf(deviceId_, sizeof(deviceId_), "%s", deviceId);
}

uint32_t ConfigManager::checksum(const char* text) {
    uint32_t value = 2166136261UL;  // FNV-1a, detects torn/corrupt stored payloads.
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(text); *p; ++p) {
        value = (value ^ *p) * 16777619UL;
    }
    return value;
}

bool ConfigManager::same(const ConfigSnapshot& a, const ConfigSnapshot& b) {
    return a.mode == b.mode && a.buzzer_enabled == b.buzzer_enabled &&
           a.buzzer_duration_sec == b.buzzer_duration_sec &&
           a.notification_enabled == b.notification_enabled &&
           a.config_version == b.config_version;
}

bool ConfigManager::decode(const char* json, ConfigSnapshot& out) const {
    if (!json || !deviceId_[0] || strlen(json) >= kMaxStoredBytes) return false;
    JsonDocument doc;
    if (deserializeJson(doc, json) || !doc.is<JsonObject>() || doc.size() != 6) return false;
    JsonObjectConst obj = doc.as<JsonObjectConst>();
    if (!obj["device_id"].is<const char*>() ||
        strcmp(obj["device_id"].as<const char*>(), deviceId_) != 0 ||
        !obj["armed"].is<bool>() || !obj["buzzer_enabled"].is<bool>() ||
        !obj["notification_enabled"].is<bool>() ||
        !obj["buzzer_duration"].is<uint32_t>() ||
        !obj["config_version"].is<uint32_t>()) return false;
    const uint32_t duration = obj["buzzer_duration"].as<uint32_t>();
    const uint32_t version = obj["config_version"].as<uint32_t>();
    if (duration < cfg::BUZZER_MIN_DURATION_SEC ||
        duration > cfg::BUZZER_MAX_DURATION_SEC || version == 0) return false;
    out = ConfigSnapshot{
        obj["armed"].as<bool>() ? ArmMode::Armed : ArmMode::Disarmed,
        obj["buzzer_enabled"].as<bool>(), duration,
        obj["notification_enabled"].as<bool>(), version
    };
    return true;
}

bool ConfigManager::encode(const ConfigSnapshot& value, char* out, size_t capacity) const {
    JsonDocument doc;
    doc["device_id"] = deviceId_;
    doc["armed"] = value.mode == ArmMode::Armed;
    doc["buzzer_enabled"] = value.buzzer_enabled;
    doc["buzzer_duration"] = value.buzzer_duration_sec;
    doc["notification_enabled"] = value.notification_enabled;
    doc["config_version"] = value.config_version;
    if (doc.overflowed()) return false;
    const size_t needed = measureJson(doc);
    if (needed + 1 > capacity) return false;
    return serializeJson(doc, out, capacity) == needed;
}

ConfigLoad ConfigManager::load() {
    current_ = ConfigSnapshot{ArmMode::Disarmed, false,
                              cfg::BUZZER_DEFAULT_DURATION_SEC, false, 0};
    char stored[kMaxStoredBytes]{};
    const StoreRead result = store_.read(stored, sizeof(stored));
    if (result == StoreRead::Missing) return ConfigLoad::FactoryMissing;
    if (result == StoreRead::Error) return ConfigLoad::StoreError;
    stored[kMaxStoredBytes - 1] = 0;
    if (stored[8] != '|' || strlen(stored) < 11) return ConfigLoad::FactoryCorrupt;
    unsigned long recorded = 0;
    for (size_t i = 0; i < 8; ++i) {
        const char c = stored[i];
        recorded <<= 4;
        if (c >= '0' && c <= '9') recorded |= static_cast<unsigned long>(c - '0');
        else if (c >= 'A' && c <= 'F') recorded |= static_cast<unsigned long>(c - 'A' + 10);
        else return ConfigLoad::FactoryCorrupt;
    }
    ConfigSnapshot parsed{};
    if (recorded != checksum(stored + 9) || !decode(stored + 9, parsed)) {
        return ConfigLoad::FactoryCorrupt;
    }
    current_ = parsed;
    return ConfigLoad::Loaded;
}

ConfigApply ConfigManager::applyJson(const char* json) {
    ConfigSnapshot desired{};
    if (!decode(json, desired)) return ConfigApply::Invalid;
    if (desired.config_version < current_.config_version) return ConfigApply::Stale;
    if (desired.config_version == current_.config_version) {
        return same(current_, desired) ? ConfigApply::Unchanged : ConfigApply::Conflict;
    }
    char canonical[kMaxStoredBytes - 9]{};
    if (!encode(desired, canonical, sizeof(canonical))) return ConfigApply::Invalid;
    char stored[kMaxStoredBytes]{};
    const int count = snprintf(stored, sizeof(stored), "%08lX|%s",
                               static_cast<unsigned long>(checksum(canonical)), canonical);
    if (count < 0 || static_cast<size_t>(count) >= sizeof(stored)) return ConfigApply::Invalid;
    if (!store_.write(stored)) return ConfigApply::StoreError;
    current_ = desired;  // Applied version is published only after durable storage succeeds.
    return ConfigApply::Applied;
}

}  // namespace snapdoor
