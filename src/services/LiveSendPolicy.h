#pragma once
#include <stddef.h>
#include <stdint.h>
#include "config.h"

namespace snapdoor {

enum class LiveSendResult : uint8_t { Ok, Deadline, Canceled, SocketError };

// Product send loop, with the ESP HTTPD write and clock supplied by the caller.
// Each write is bounded by the listener socket timeout; the total deadline is
// checked around every chunk with unsigned subtraction for millis() rollover.
class LiveSendPolicy {
public:
    template <typename Clock, typename MaySend, typename Write>
    static LiveSendResult send(const char* data, size_t size, uint32_t startedMs,
                               Clock clock, MaySend maySend, Write write) {
        if (!data && size) return LiveSendResult::SocketError;
        size_t offset = 0;
        while (offset < size) {
            if (uint32_t(clock() - startedMs) >= cfg::LIVE_FRAME_SEND_DEADLINE_MS)
                return LiveSendResult::Deadline;
            if (!maySend()) return LiveSendResult::Canceled;
            const size_t n = size - offset > cfg::LIVE_SEND_CHUNK_BYTES ?
                cfg::LIVE_SEND_CHUNK_BYTES : size - offset;
            if (!write(data + offset, n)) return LiveSendResult::SocketError;
            if (uint32_t(clock() - startedMs) >= cfg::LIVE_FRAME_SEND_DEADLINE_MS)
                return LiveSendResult::Deadline;
            offset += n;
        }
        return LiveSendResult::Ok;
    }
};

} // namespace snapdoor
