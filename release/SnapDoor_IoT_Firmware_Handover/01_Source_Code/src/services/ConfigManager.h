#pragma once

#include <stddef.h>
#include <stdint.h>
#include "models.h"

namespace snapdoor {

enum class StoreRead : uint8_t { Missing, Found, Error };

class IConfigStore {
public:
    virtual ~IConfigStore() = default;
    virtual StoreRead read(char* out, size_t capacity) = 0;
    virtual bool write(const char* data) = 0;
};

enum class ConfigLoad : uint8_t { Loaded, FactoryMissing, FactoryCorrupt, StoreError };
enum class ConfigApply : uint8_t {
    Applied, Unchanged, Invalid, Stale, Conflict, StoreError
};

// Single owner: callers must serialize access through the firmware control loop.
// No ISR or network worker may access this object directly.
class ConfigManager {
public:
    static constexpr size_t kMaxStoredBytes = 256;
    ConfigManager(const char* deviceId, IConfigStore& store);
    ConfigLoad load();
    ConfigApply applyJson(const char* json);
    ConfigSnapshot snapshot() const { return current_; }
    const char* deviceId() const { return deviceId_; }

private:
    bool decode(const char* json, ConfigSnapshot& out) const;
    bool encode(const ConfigSnapshot& value, char* out, size_t capacity) const;
    static uint32_t checksum(const char* text);
    static bool same(const ConfigSnapshot& a, const ConfigSnapshot& b);

    char deviceId_[32]{};
    IConfigStore& store_;
    ConfigSnapshot current_{ArmMode::Disarmed, false, 30, false, 0};
};

}  // namespace snapdoor
