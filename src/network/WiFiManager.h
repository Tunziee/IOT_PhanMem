#pragma once
#include <Arduino.h>
#include "NetworkPolicy.h"

namespace snapdoor {

// Owned exclusively by NetworkRuntime task; never called from ISR/control loop.
class WiFiManager {
public:
    void begin(const char* ssid, const char* password, uint32_t nowMs);
    void tick(uint32_t nowMs);
    bool connected() const { return state_.phase() == WifiPhase::Connected; }
    WifiPhase phase() const { return state_.phase(); }
    WifiCounters counters() const { return state_.counters(); }
private:
    const char* ssid_ = nullptr;
    const char* password_ = nullptr;
    WifiStateMachine state_;
};

} // namespace snapdoor
