#pragma once
#include <stddef.h>
#include <stdint.h>
#include "StreamAuth.h"

namespace snapdoor {

// DRAFT wire format: base64url(UTF-8 JSON claims).base64url(raw P-256 R||S).
// The signature covers StreamAuth::canonical(claims), not JSON byte order.
// This format remains subject to LIVE-O02; no production caller is provisioned.
struct DecodedStreamCapability {
    char issuer[64]{};
    char audience[64]{};
    char device_id[64]{};
    char boot_id[64]{};
    char scope[64]{};
    char session_id[48]{};
    char jti[48]{};
    uint64_t nbf = 0, exp = 0;
    bool camera_view = false;
    uint8_t signature[64]{};
    StreamCapability claims() const;
};

class StreamCapabilityCodec {
public:
    static bool decode(const char* token, size_t length, DecodedStreamCapability& out);
private:
    static bool base64url(const char* in, size_t length, uint8_t* out,
                          size_t capacity, size_t& written);
};

} // namespace snapdoor
