#pragma once

#include <stdint.h>

namespace snapdoor {

class BuzzerTimer {
public:
    bool start(uint32_t nowMs, uint32_t durationSec);
    void update(uint32_t nowMs);
    void stop() { active_ = false; }
    bool active() const { return active_; }

private:
    bool active_ = false;
    uint32_t startedMs_ = 0;
    uint32_t durationMs_ = 0;
};

}  // namespace snapdoor
