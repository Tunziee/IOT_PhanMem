#pragma once

#include <Arduino.h>
#include "BuzzerTimer.h"
#include "models.h"

namespace snapdoor {

class Buzzer {
public:
    void begin();
    bool start(uint32_t nowMs, uint32_t durationSec);
    void update(uint32_t nowMs);
    void applyConfig(const ConfigSnapshot& config);
    void stop();
    bool active() const { return timer_.active(); }
    bool hardwareEnabled() const { return hardwareEnabled_; }

private:
    void writeLevel();
    BuzzerTimer timer_;
    bool hardwareEnabled_ = false;
};

}  // namespace snapdoor
