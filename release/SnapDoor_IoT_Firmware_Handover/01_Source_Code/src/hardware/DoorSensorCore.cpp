#include "DoorSensorCore.h"

namespace snapdoor {

DoorSensorCore::DoorSensorCore(bool openLevelHigh, uint32_t debounceMs)
    : openLevelHigh_(openLevelHigh), debounceMs_(debounceMs) {}

DoorState DoorSensorCore::decode(bool rawHigh) const {
    return rawHigh == openLevelHigh_ ? DoorState::Open : DoorState::Closed;
}

void DoorSensorCore::begin(bool rawHigh, uint32_t) {
    // The initial level is status, never a fresh opening edge.
    state_ = decode(rawHigh);
    candidate_ = DoorState::Unknown;
}

DoorTransition DoorSensorCore::sample(bool rawHigh, uint32_t nowMs) {
    if (state_ == DoorState::Unknown) {
        begin(rawHigh, nowMs);
        return DoorTransition::None;
    }
    const DoorState observed = decode(rawHigh);
    if (observed == state_) {
        candidate_ = DoorState::Unknown;
        return DoorTransition::None;
    }
    if (candidate_ != observed) {
        candidate_ = observed;
        candidateSinceMs_ = nowMs;
        return DoorTransition::None;
    }
    if (static_cast<uint32_t>(nowMs - candidateSinceMs_) < debounceMs_) {
        return DoorTransition::None;
    }
    state_ = observed;
    candidate_ = DoorState::Unknown;
    return observed == DoorState::Open ? DoorTransition::Opened : DoorTransition::Closed;
}

}  // namespace snapdoor
