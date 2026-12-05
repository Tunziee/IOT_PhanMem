#pragma once
#include <stddef.h>
#include <stdint.h>

namespace snapdoor {

// Provisional canonical capability representation. No wire decoder or production
// public key is provisioned while LIVE-O02/LIVE-O03 remain open.
struct StreamCapability {
    const char* issuer;
    const char* audience;
    const char* device_id;
    const char* boot_id;
    const char* scope;
    const char* session_id;
    const char* jti;
    uint64_t nbf;
    uint64_t exp;
    bool camera_view;
    const uint8_t* signature; // ECDSA P-256, raw R||S, exactly 64 bytes
    size_t signature_size;
};

enum class StreamAuthResult : uint8_t {
    Allowed, InvalidClaim, BadSignature, WrongDevice, WrongBoot,
    WrongScope, NotYetValid, Expired, TimeInvalid, Revoked, Replay,
    RevocationStale, PermissionDenied
};

struct StreamAuthContext {
    const char* issuer;
    const char* device_id;
    const char* boot_id;
    uint64_t now_utc;
    bool trusted_time;
    bool revocation_fresh;
    bool revoked;
    bool jti_used_for_other_session;
};

class StreamAuth {
public:
    static StreamAuthResult verify(const StreamCapability& capability,
                                   const StreamAuthContext& context,
                                   const uint8_t publicKey[65]);
    // Exposed for signing fixtures and future approved wire encoder.
    static bool canonical(const StreamCapability& capability, char* output, size_t capacity,
                          size_t& length);
private:
    static bool verifyP256(const uint8_t key[65], const uint8_t* message, size_t length,
                           const uint8_t signature[64]);
};

} // namespace snapdoor
