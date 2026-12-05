#pragma once
#include <stddef.h>

namespace snapdoor {

// HTTP-independent validation used by CameraStreamingService and Native tests.
class LiveRequestCodec {
public:
    static bool startBody(const char* body, size_t length,
                          char (&sessionId)[48], char (&profile)[16]);
    static bool pathSession(const char* uri, bool stream, char (&sessionId)[48]);
    static bool bearer(char* header, size_t length, size_t capacity,
                       size_t& tokenLength);
};

} // namespace snapdoor
