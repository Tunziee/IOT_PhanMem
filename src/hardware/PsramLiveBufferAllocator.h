#pragma once
#include "services/LiveFrameSlot.h"

namespace snapdoor {

// No DRAM fallback: Live is sacrificed when external RAM is unavailable.
class PsramLiveBufferAllocator final : public ILiveBufferAllocator {
public:
    uint8_t* allocate(size_t bytes) override;
    void release(uint8_t* memory) override;
};

} // namespace snapdoor
