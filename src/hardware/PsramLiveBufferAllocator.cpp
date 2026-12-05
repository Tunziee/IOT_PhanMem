#include "PsramLiveBufferAllocator.h"
#include <esp_heap_caps.h>

namespace snapdoor {

uint8_t* PsramLiveBufferAllocator::allocate(size_t bytes) {
    if (!bytes) return nullptr;
    return static_cast<uint8_t*>(heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
}

void PsramLiveBufferAllocator::release(uint8_t* memory) {
    heap_caps_free(memory);
}

} // namespace snapdoor
