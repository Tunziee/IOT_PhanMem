#pragma once
#include <stdint.h>
#include "StreamCapabilityCodec.h"
#include "StreamSessionManager.h"
#include "LiveFrameSlot.h"

namespace snapdoor {

struct LiveRuntimeFacts {
    uint64_t utc = 0;
    uint32_t ms = 0;
    bool trusted_time = false;
    bool wifi_connected = false;
    bool armed = false;
    bool revocation_fresh = false; // supplied only by an authenticated source
    bool revoked = false;
};

enum class LiveResult : uint8_t {
    Ok, Created, Duplicate, BadRequest, Unauthorized, Forbidden,
    Expired, Busy, Unavailable, NotFound, Stopping
};

struct LiveStatus {
    StreamState state = StreamState::Disabled;
    StreamReason reason = StreamReason::GateClosed;
    uint32_t generation = 0;
    uint32_t frames_sent = 0;
    uint32_t frames_dropped = 0;
    uint64_t expires_utc = 0;
};

// HTTP-independent product logic. Caller serializes every method across tasks.
// The wire decoder and actual ECDSA verifier run on every request.
class LiveTransportCore {
public:
    explicit LiveTransportCore(ILiveBufferAllocator& allocator) : slot_(allocator) {}
    bool configure(const char* issuer, const char* deviceId, const char* bootId,
                   const uint8_t publicKey[65]);
    LiveResult capabilities(const char* token, size_t tokenLength,
                            const LiveRuntimeFacts& facts);
    LiveResult start(const char* token, size_t tokenLength, const char* sessionId,
                     const char* profile, const LiveRuntimeFacts& facts);
    LiveResult status(const char* token, size_t tokenLength, const char* sessionId,
                      const LiveRuntimeFacts& facts, LiveStatus& out);
    LiveResult stop(const char* token, size_t tokenLength, const char* sessionId,
                    const LiveRuntimeFacts& facts);
    LiveResult openViewer(const char* token, size_t tokenLength, const char* sessionId,
                          const LiveRuntimeFacts& facts, uint32_t& generation);
    void closeViewer();
    void abort(StreamReason reason);
    void tick(const LiveRuntimeFacts& facts);
    void pauseForPriority();
    void resumeAfterPriority(const LiveRuntimeFacts& facts);
    bool frameAllowed(uint32_t generation) const;
    LiveSlotResult offer(CameraFrame& frame, uint32_t generation);
    bool take(uint32_t generation, LiveFrameView& out);
    void releaseFrame(bool sent);
    LiveStatus snapshot() const;
    bool viewerOpen() const { return viewer_open_; }
    bool configured() const { return configured_; }
    const char* sessionId() const { return session_.sessionId(); }
    const char* jti() const { return session_.jti(); }
private:
    LiveResult authorize(const char* token, size_t length, const LiveRuntimeFacts& facts,
                         DecodedStreamCapability& decoded) const;
    LiveResult authorizeSession(const char* token, size_t length, const char* sessionId,
                                const LiveRuntimeFacts& facts,
                                DecodedStreamCapability& decoded) const;
    void stopInternal(StreamReason reason);
    void finishIfIdle();
    static bool copyName(char (&dest)[64], const char* source);
    StreamSessionManager session_;
    LiveFrameSlot slot_;
    char issuer_[64]{}, device_id_[64]{}, boot_id_[64]{};
    char last_session_id_[48]{}, last_jti_[48]{};
    uint8_t public_key_[65]{};
    bool configured_ = false, viewer_open_ = false;
    uint32_t frames_sent_ = 0;
    uint32_t last_frame_request_ms_ = 0;
    uint64_t expires_utc_ = 0;
};

} // namespace snapdoor
