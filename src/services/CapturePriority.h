#pragma once
#include <stdint.h>

namespace snapdoor {
enum class CapturePriority : uint8_t { None, DoorEvent, Remote, Live };
inline CapturePriority nextCapture(bool doorPending, bool remotePending, bool liveCredit) {
    return doorPending ? CapturePriority::DoorEvent :
           remotePending ? CapturePriority::Remote :
           liveCredit ? CapturePriority::Live : CapturePriority::None;
}
} // namespace snapdoor
