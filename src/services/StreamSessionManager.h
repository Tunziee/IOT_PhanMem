#pragma once
#include <stdint.h>
#include "config.h"

namespace snapdoor {

enum class StreamState : uint8_t {
    Disabled, Idle, Authenticating, Starting, Streaming,
    PausedForEvent, Stopping, Error
};
enum class StreamReason : uint8_t {
    None, GateClosed, InvalidRequest, AuthFailed, Forbidden, Busy,
    Expired, TimeInvalid, Disconnected, WifiLost, Revoked, Disarmed,
    CameraFailed, MemoryFailed, Rebooted, Stopped, Replay, LedgerFull,
    SendTimeout, SocketError
};
enum class StreamStart : uint8_t { Started, Duplicate, Rejected };

struct StreamGrant {
    const char* session_id;
    const char* jti;
    uint64_t expires_utc;
    uint32_t issued_ms;
    // Only StreamAuth may establish this after cryptographic/claim validation.
    bool authorized;
};

// Pure state machine; caller serializes access. No driver, socket or lock is owned here.
class StreamSessionManager {
public:
    void setGate(bool enabled);
    StreamStart start(const StreamGrant& grant, uint64_t nowUtc, bool trustedUtc,
                      uint32_t nowMs);
    bool started(uint32_t generation);
    bool streaming(uint32_t generation);
    bool pauseForEvent();
    bool resume(uint32_t generation, uint64_t nowUtc, bool trustedUtc,
                uint32_t nowMs);
    void fail(StreamReason reason);
    void stop(StreamReason reason);
    void cleanup();
    void tick(uint64_t nowUtc, bool trustedUtc, uint32_t nowMs);
    void reboot();
    StreamState state() const { return state_; }
    StreamReason reason() const { return reason_; }
    uint32_t generation() const { return generation_; }
    const char* sessionId() const { return session_id_; }
    const char* jti() const { return jti_; }
    bool active() const;
    bool frameAllowed(uint32_t generation) const;
private:
    bool expired(uint64_t nowUtc, bool trustedUtc, uint32_t nowMs) const;
    static bool copyId(char (&target)[48], const char* source);
    StreamState state_ = StreamState::Disabled;
    StreamReason reason_ = StreamReason::GateClosed;
    bool gate_ = false;
    char session_id_[48]{};
    char jti_[48]{};
    uint64_t expires_utc_ = 0;
    uint64_t last_utc_ = 0;
    uint32_t started_ms_ = 0;
    uint32_t generation_ = 0;
    // Bounded one-boot replay ledger. Saturation fails closed; retention policy
    // and larger Cloud ledger are still subject to LIVE-O02/LIVE-O04.
    char used_jti_[cfg::LIVE_JTI_LEDGER_SLOTS][48]{};
    uint8_t used_count_ = 0;
};

} // namespace snapdoor
