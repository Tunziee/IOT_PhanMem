#pragma once

#include <Arduino.h>
#include "DoorSensorCore.h"
#include "config.h"

namespace snapdoor {

class DoorSensor {
public:
    DoorSensor();
    void begin(uint32_t nowMs);
    DoorTransition poll(uint32_t nowMs);
    DoorState state() const { return core_.state(); }
    uint32_t interruptCount();

private:
    static void IRAM_ATTR onChange(void* arg);
    DoorSensorCore core_;
    portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
    volatile uint32_t interrupts_ = 0;
};

}  // namespace snapdoor
