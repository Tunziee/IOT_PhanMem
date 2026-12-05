#pragma once
#include <stddef.h>
#include "services/EventPipeline.h"

namespace snapdoor {

class PendingCodec {
public:
    static bool encode(const EventRecord& event, const char* deviceId,
                       char* out, size_t capacity, size_t& length);
    static bool decode(const char* json, const char* id, EventRecord& event);
};

} // namespace snapdoor
