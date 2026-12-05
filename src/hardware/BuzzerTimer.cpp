#include "BuzzerTimer.h"
#include "config.h"

namespace snapdoor {

bool BuzzerTimer::start(uint32_t nowMs, uint32_t durationSec) {
    if (durationSec < cfg::BUZZER_MIN_DURATION_SEC ||
        durationSec > cfg::BUZZER_MAX_DURATION_SEC) {
        return false;
    }
    // A second valid alarm restarts the timer under provisional P-018.
    if (active_ && !cfg::BUZZER_RETRIGGER_RESTARTS_TIMER) return true;
    startedMs_ = nowMs;
    durationMs_ = durationSec * 1000U;
    active_ = true;
    return true;
}

void BuzzerTimer::update(uint32_t nowMs) {
    if (active_ && static_cast<uint32_t>(nowMs - startedMs_) >= durationMs_) {
        active_ = false;
    }
}

}  // namespace snapdoor
