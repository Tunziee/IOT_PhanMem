#pragma once

#include <stdint.h>
#include "models.h"

namespace snapdoor {

enum class DoorTransition : uint8_t { None, Opened, Closed };

// Pure FSM: call sample frequently, including when no interrupt was observed.
class DoorSensorCore {
public:
    DoorSensorCore(bool openLevelHigh, uint32_t debounceMs);
    void begin(bool rawHigh, uint32_t nowMs);
    DoorTransition sample(bool rawHigh, uint32_t nowMs);
    DoorState state() const { return state_; }

private:
    DoorState decode(bool rawHigh) const;
    const bool openLevelHigh_;
    const uint32_t debounceMs_;
    DoorState state_ = DoorState::Unknown;
    DoorState candidate_ = DoorState::Unknown;
    uint32_t candidateSinceMs_ = 0;
};

}  // namespace snapdoor
