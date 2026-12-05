#pragma once
#include <Arduino.h>
#include "NetworkPolicy.h"
#include "services/EventPipeline.h"

namespace snapdoor {

// Network task updates the anchor; control task takes a short critical section
// to read a coherent estimate. No NTP/network call occurs in the control task.
class TimeService {
public:
    void tick(uint32_t nowMs, bool wifiConnected);
    EventTime eventTime(uint32_t eventMs);
    bool valid(uint32_t nowMs);
    ClockEstimate estimate(uint32_t nowMs);
    uint32_t rollbacks();
private:
    portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
    TimeStateMachine clock_;
    bool sync_pending_ = false;
    uint32_t sync_started_ms_ = 0;
    uint32_t retry_started_ms_ = 0;
    uint32_t retry_delay_ms_ = 0;
};

} // namespace snapdoor
