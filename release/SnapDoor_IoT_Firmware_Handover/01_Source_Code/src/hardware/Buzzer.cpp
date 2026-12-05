#include "Buzzer.h"
#include "config.h"

namespace snapdoor {

void Buzzer::begin() {
    timer_.stop();
    hardwareEnabled_ = cfg::BUZZER_LEVEL_VERIFIED;
    if (!hardwareEnabled_) return;  // GPIO12 remains high impedance until HW sign-off.
    digitalWrite(cfg::BUZZER_GPIO, cfg::BUZZER_ACTIVE_LEVEL_HIGH ? LOW : HIGH);
    pinMode(cfg::BUZZER_GPIO, OUTPUT);
}

bool Buzzer::start(uint32_t nowMs, uint32_t durationSec) {
    if (!hardwareEnabled_ || !timer_.start(nowMs, durationSec)) return false;
    writeLevel();
    return true;
}

void Buzzer::update(uint32_t nowMs) {
    const bool wasActive = timer_.active();
    timer_.update(nowMs);
    if (wasActive != timer_.active()) writeLevel();
}

void Buzzer::applyConfig(const ConfigSnapshot& config) {
    if (config.mode == ArmMode::Disarmed || !config.buzzer_enabled) stop();
}

void Buzzer::stop() {
    timer_.stop();
    writeLevel();
}

void Buzzer::writeLevel() {
    if (!hardwareEnabled_) return;
    const bool high = timer_.active() == cfg::BUZZER_ACTIVE_LEVEL_HIGH;
    digitalWrite(cfg::BUZZER_GPIO, high ? HIGH : LOW);
}

}  // namespace snapdoor
