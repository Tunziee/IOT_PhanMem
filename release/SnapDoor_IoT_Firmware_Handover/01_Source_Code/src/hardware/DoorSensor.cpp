#include "DoorSensor.h"

namespace snapdoor {

DoorSensor::DoorSensor()
    : core_(cfg::DOOR_OPEN_LEVEL_HIGH, cfg::DOOR_DEBOUNCE_MS) {}

void IRAM_ATTR DoorSensor::onChange(void* arg) {
    auto* self = static_cast<DoorSensor*>(arg);
    portENTER_CRITICAL_ISR(&self->mux_);
    ++self->interrupts_;
    portEXIT_CRITICAL_ISR(&self->mux_);
}

void DoorSensor::begin(uint32_t nowMs) {
    pinMode(cfg::DOOR_GPIO, INPUT_PULLUP);
    core_.begin(digitalRead(cfg::DOOR_GPIO) == HIGH, nowMs);
    attachInterruptArg(digitalPinToInterrupt(cfg::DOOR_GPIO), onChange, this, CHANGE);
}

DoorTransition DoorSensor::poll(uint32_t nowMs) {
    // Poll independently of the ISR counter: no lost wakeup after an interrupt,
    // and a long stable level is still observed if interrupts coalesce.
    return core_.sample(digitalRead(cfg::DOOR_GPIO) == HIGH, nowMs);
}

uint32_t DoorSensor::interruptCount() {
    portENTER_CRITICAL(&mux_);
    const uint32_t result = interrupts_;
    portEXIT_CRITICAL(&mux_);
    return result;
}

}  // namespace snapdoor
