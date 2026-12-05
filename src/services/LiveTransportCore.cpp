#include "LiveTransportCore.h"
#include "config.h"
#include <string.h>

namespace snapdoor {

bool LiveTransportCore::copyName(char (&dest)[64], const char* source) {
    if (!source) return false;
    const size_t n = strnlen(source, sizeof(dest));
    if (!n || n == sizeof(dest)) return false;
    memcpy(dest, source, n + 1);
    return true;
}

bool LiveTransportCore::configure(const char* issuer, const char* deviceId,
                                  const char* bootId, const uint8_t key[65]) {
    if (configured_ || !key || key[0] != 4 ||
        !copyName(issuer_, issuer) || !copyName(device_id_, deviceId) ||
        !copyName(boot_id_, bootId)) return false;
    memcpy(public_key_, key, sizeof(public_key_));
    configured_ = true;
    return true;
}

LiveResult LiveTransportCore::authorize(const char* token, size_t length,
                                        const LiveRuntimeFacts& facts,
                                        DecodedStreamCapability& decoded) const {
    if (!configured_) return LiveResult::Unavailable;
    if (!StreamCapabilityCodec::decode(token, length, decoded)) return LiveResult::Unauthorized;
    StreamAuthContext ctx{issuer_, device_id_, boot_id_, facts.utc,
                          facts.trusted_time, facts.revocation_fresh,
                          facts.revoked, false};
    const StreamAuthResult result = StreamAuth::verify(decoded.claims(), ctx, public_key_);
    switch (result) {
        case StreamAuthResult::Allowed: return LiveResult::Ok;
        case StreamAuthResult::Expired:
        case StreamAuthResult::NotYetValid: return LiveResult::Expired;
        case StreamAuthResult::WrongScope:
        case StreamAuthResult::PermissionDenied:
        case StreamAuthResult::WrongBoot:
        case StreamAuthResult::WrongDevice:
        case StreamAuthResult::Revoked:
        case StreamAuthResult::Replay: return LiveResult::Forbidden;
        case StreamAuthResult::TimeInvalid:
        case StreamAuthResult::RevocationStale: return LiveResult::Unavailable;
        default: return LiveResult::Unauthorized;
    }
}

LiveResult LiveTransportCore::authorizeSession(const char* token, size_t length,
                                               const char* sessionId,
                                               const LiveRuntimeFacts& facts,
                                               DecodedStreamCapability& decoded) const {
    LiveResult result = authorize(token, length, facts, decoded);
    if (result != LiveResult::Ok) return result;
    if (!sessionId || strcmp(decoded.session_id, sessionId)) return LiveResult::Forbidden;
    if (!session_.active() || strcmp(session_.sessionId(), sessionId) ||
        strcmp(session_.jti(), decoded.jti)) return LiveResult::NotFound;
    return LiveResult::Ok;
}

LiveResult LiveTransportCore::capabilities(const char* token, size_t length,
                                           const LiveRuntimeFacts& facts) {
    DecodedStreamCapability decoded;
    const LiveResult result = authorize(token, length, facts, decoded);
    if (result != LiveResult::Ok) return result;
    return facts.wifi_connected && facts.armed && facts.trusted_time &&
           facts.revocation_fresh && !facts.revoked ? LiveResult::Ok : LiveResult::Unavailable;
}

LiveResult LiveTransportCore::start(const char* token, size_t length,
                                    const char* sessionId, const char* profile,
                                    const LiveRuntimeFacts& facts) {
    DecodedStreamCapability decoded;
    LiveResult result = authorize(token, length, facts, decoded);
    if (result != LiveResult::Ok) return result;
    if (!sessionId || !profile || strcmp(profile, cfg::LIVE_PROFILE_NAME) ||
        strcmp(decoded.session_id, sessionId)) return LiveResult::BadRequest;
    if (!facts.wifi_connected || !facts.trusted_time || !facts.revocation_fresh)
        return LiveResult::Unavailable;
    if (!facts.armed || facts.revoked) return LiveResult::Forbidden;
    session_.setGate(true);
    const bool alreadyAllocated = slot_.capacity() != 0;
    if (!alreadyAllocated && !slot_.begin(cfg::LIVE_MAX_JPEG_BYTES))
        return LiveResult::Unavailable;
    StreamGrant grant{decoded.session_id, decoded.jti, decoded.exp, facts.ms, true};
    const StreamStart outcome = session_.start(grant, facts.utc, true, facts.ms);
    if (outcome == StreamStart::Started) {
        expires_utc_ = decoded.exp;
        return LiveResult::Created;
    }
    if (outcome == StreamStart::Duplicate) return LiveResult::Duplicate;
    if (!alreadyAllocated && !session_.active()) slot_.end();
    if (session_.reason() == StreamReason::Replay || session_.reason() == StreamReason::Expired)
        return LiveResult::Expired;
    if (session_.reason() == StreamReason::LedgerFull) return LiveResult::Unavailable;
    return LiveResult::Busy;
}

LiveResult LiveTransportCore::status(const char* token, size_t length,
                                     const char* sessionId, const LiveRuntimeFacts& facts,
                                     LiveStatus& out) {
    DecodedStreamCapability decoded;
    const LiveResult result = authorizeSession(token, length, sessionId, facts, decoded);
    if (result != LiveResult::Ok) return result;
    out = snapshot();
    return LiveResult::Ok;
}

LiveResult LiveTransportCore::stop(const char* token, size_t length,
                                   const char* sessionId, const LiveRuntimeFacts& facts) {
    DecodedStreamCapability decoded;
    LiveResult result = authorize(token, length, facts, decoded);
    if (result != LiveResult::Ok) return result;
    if (!sessionId || strcmp(decoded.session_id, sessionId)) return LiveResult::Forbidden;
    if (!session_.active()) {
        return strcmp(last_session_id_, sessionId) == 0 &&
               strcmp(last_jti_, decoded.jti) == 0 ? LiveResult::Duplicate : LiveResult::NotFound;
    }
    if (strcmp(session_.sessionId(), sessionId) || strcmp(session_.jti(), decoded.jti))
        return LiveResult::NotFound;
    stopInternal(StreamReason::Stopped);
    return viewer_open_ ? LiveResult::Stopping : LiveResult::Ok;
}

LiveResult LiveTransportCore::openViewer(const char* token, size_t length,
                                         const char* sessionId, const LiveRuntimeFacts& facts,
                                         uint32_t& generation) {
    generation = 0;
    DecodedStreamCapability decoded;
    LiveResult result = authorizeSession(token, length, sessionId, facts, decoded);
    if (result != LiveResult::Ok) return result;
    if (viewer_open_) return LiveResult::Busy;
    if (session_.state() != StreamState::Starting) return LiveResult::Busy;
    const uint32_t current = session_.generation();
    if (!session_.started(current)) return LiveResult::Busy;
    viewer_open_ = true;
    generation = current;
    return LiveResult::Ok;
}

void LiveTransportCore::closeViewer() {
    if (!viewer_open_) return;
    slot_.release();
    viewer_open_ = false;
    stopInternal(StreamReason::Disconnected);
    finishIfIdle();
}

void LiveTransportCore::abort(StreamReason reason) { stopInternal(reason); }

void LiveTransportCore::stopInternal(StreamReason reason) {
    if (!session_.active()) return;
    const uint32_t oldGeneration = session_.generation();
    if (session_.state() != StreamState::Stopping) {
        strncpy(last_session_id_, session_.sessionId(), sizeof(last_session_id_) - 1);
        strncpy(last_jti_, session_.jti(), sizeof(last_jti_) - 1);
        session_.stop(reason);
    }
    slot_.cancel(oldGeneration);
    finishIfIdle();
}

void LiveTransportCore::finishIfIdle() {
    if (viewer_open_ || !session_.active()) return;
    if (!slot_.end()) return;
    session_.cleanup();
}

void LiveTransportCore::tick(const LiveRuntimeFacts& facts) {
    if (!configured_) return;
    if (!facts.wifi_connected || !facts.armed || !facts.revocation_fresh || facts.revoked ||
        !facts.trusted_time) {
        const StreamReason reason = !facts.wifi_connected ? StreamReason::WifiLost :
            !facts.armed ? StreamReason::Disarmed : facts.revoked ? StreamReason::Revoked :
            !facts.trusted_time ? StreamReason::TimeInvalid : StreamReason::GateClosed;
        stopInternal(reason);
        session_.setGate(false);
        return;
    }
    if (session_.state() == StreamState::Disabled) session_.setGate(true);
    const uint32_t generation = session_.generation();
    session_.tick(facts.utc, facts.trusted_time, facts.ms);
    if (session_.state() == StreamState::Stopping) {
        // The manager can expire a session without passing through stopInternal().
        // Preserve its identity so a repeated Stop remains idempotent after cleanup.
        strncpy(last_session_id_, session_.sessionId(), sizeof(last_session_id_) - 1);
        strncpy(last_jti_, session_.jti(), sizeof(last_jti_) - 1);
        slot_.cancel(generation);
        finishIfIdle();
    }
}

void LiveTransportCore::pauseForPriority() { session_.pauseForEvent(); }

void LiveTransportCore::resumeAfterPriority(const LiveRuntimeFacts& facts) {
    tick(facts);
    session_.resume(session_.generation(), facts.utc, facts.trusted_time, facts.ms);
}

bool LiveTransportCore::frameAllowed(uint32_t generation) const {
    return viewer_open_ && session_.frameAllowed(generation) && !slot_.busy();
}

LiveSlotResult LiveTransportCore::offer(CameraFrame& frame, uint32_t generation) {
    if (!frameAllowed(generation)) {
        frame.reset();
        return LiveSlotResult::StaleGeneration;
    }
    return slot_.publish(frame, generation, session_.generation());
}

bool LiveTransportCore::take(uint32_t generation, LiveFrameView& out) {
    return viewer_open_ && session_.frameAllowed(generation) && slot_.take(generation, out);
}

void LiveTransportCore::releaseFrame(bool sent) {
    slot_.release();
    if (sent) ++frames_sent_;
    finishIfIdle();
}

LiveStatus LiveTransportCore::snapshot() const {
    LiveStatus status;
    status.state = session_.state();
    status.reason = session_.reason();
    status.generation = session_.generation();
    status.frames_sent = frames_sent_;
    status.frames_dropped = slot_.drops();
    status.expires_utc = expires_utc_;
    return status;
}

} // namespace snapdoor
