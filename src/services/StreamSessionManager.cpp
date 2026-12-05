#include "StreamSessionManager.h"
#include "config.h"
#include <string.h>

namespace snapdoor {

bool StreamSessionManager::copyId(char (&target)[48], const char* source) {
    if (!source || !source[0]) return false;
    const size_t n = strnlen(source, sizeof(target));
    if (!n || n == sizeof(target)) return false;
    memcpy(target, source, n + 1);
    return true;
}

bool StreamSessionManager::active() const {
    return state_ == StreamState::Authenticating || state_ == StreamState::Starting ||
           state_ == StreamState::Streaming || state_ == StreamState::PausedForEvent ||
           state_ == StreamState::Stopping || state_ == StreamState::Error;
}

void StreamSessionManager::setGate(bool enabled) {
    gate_ = enabled;
    if (!gate_) {
        if (active()) stop(StreamReason::GateClosed);
        else { state_ = StreamState::Disabled; reason_ = StreamReason::GateClosed; }
    } else if (state_ == StreamState::Disabled) {
        state_ = StreamState::Idle; reason_ = StreamReason::None;
    }
}

bool StreamSessionManager::expired(uint64_t utc, bool trusted, uint32_t ms) const {
    return !trusted || utc >= expires_utc_ ||
           uint32_t(ms - started_ms_) >= cfg::LIVE_MAX_SESSION_MS;
}

StreamStart StreamSessionManager::start(const StreamGrant& grant, uint64_t utc,
                                        bool trusted, uint32_t ms) {
    if (!gate_) { reason_ = StreamReason::GateClosed; return StreamStart::Rejected; }
    if (!grant.authorized) { reason_ = StreamReason::AuthFailed; return StreamStart::Rejected; }
    if (!trusted || utc >= grant.expires_utc ||
        uint32_t(ms - grant.issued_ms) >= cfg::LIVE_MAX_SESSION_MS) {
        reason_ = trusted ? StreamReason::Expired : StreamReason::TimeInvalid;
        return StreamStart::Rejected;
    }
    char candidateId[48]{}, candidateJti[48]{};
    if (!copyId(candidateId, grant.session_id) || !copyId(candidateJti, grant.jti)) {
        reason_ = StreamReason::InvalidRequest; return StreamStart::Rejected;
    }
    if (active()) {
        if ((state_ == StreamState::Starting || state_ == StreamState::Streaming ||
             state_ == StreamState::PausedForEvent) &&
            strcmp(session_id_, candidateId) == 0 && strcmp(jti_, candidateJti) == 0)
            return StreamStart::Duplicate;
        reason_ = StreamReason::Busy; return StreamStart::Rejected;
    }
    if (state_ != StreamState::Idle) { reason_ = StreamReason::Busy; return StreamStart::Rejected; }
    for (uint8_t i = 0; i < used_count_; ++i) {
        if (strcmp(used_jti_[i], candidateJti) == 0) {
            reason_ = StreamReason::Replay; return StreamStart::Rejected;
        }
    }
    if (used_count_ == cfg::LIVE_JTI_LEDGER_SLOTS) {
        reason_ = StreamReason::LedgerFull; return StreamStart::Rejected;
    }
    state_ = StreamState::Authenticating;
    memcpy(session_id_, candidateId, sizeof(session_id_));
    memcpy(jti_, candidateJti, sizeof(jti_));
    memcpy(used_jti_[used_count_++], candidateJti, sizeof(candidateJti));
    expires_utc_ = grant.expires_utc;
    last_utc_ = utc;
    started_ms_ = ms;
    ++generation_;
    state_ = StreamState::Starting;
    reason_ = StreamReason::None;
    return StreamStart::Started;
}

bool StreamSessionManager::started(uint32_t generation) {
    if (state_ != StreamState::Starting || generation != generation_) return false;
    state_ = StreamState::Streaming;
    return true;
}

bool StreamSessionManager::streaming(uint32_t generation) {
    return state_ == StreamState::Streaming && generation == generation_;
}

bool StreamSessionManager::pauseForEvent() {
    if (state_ != StreamState::Streaming) return false;
    state_ = StreamState::PausedForEvent;
    return true;
}

bool StreamSessionManager::resume(uint32_t generation, uint64_t utc, bool trusted, uint32_t ms) {
    if (state_ != StreamState::PausedForEvent || generation != generation_) return false;
    tick(utc, trusted, ms);
    if (state_ != StreamState::PausedForEvent) return false;
    state_ = StreamState::Streaming;
    return true;
}

void StreamSessionManager::stop(StreamReason reason) {
    if (!active() || state_ == StreamState::Stopping) return;
    reason_ = reason;
    state_ = StreamState::Stopping;
    ++generation_; // invalidate outstanding credit/slot acquisition
}

void StreamSessionManager::fail(StreamReason reason) {
    if (state_ != StreamState::Starting && state_ != StreamState::Streaming &&
        state_ != StreamState::PausedForEvent) return;
    if (reason != StreamReason::CameraFailed && reason != StreamReason::MemoryFailed) return;
    reason_ = reason;
    state_ = StreamState::Error;
    ++generation_;
}

void StreamSessionManager::cleanup() {
    if (state_ != StreamState::Stopping && state_ != StreamState::Error) return;
    memset(session_id_, 0, sizeof(session_id_));
    memset(jti_, 0, sizeof(jti_));
    expires_utc_ = 0;
    last_utc_ = 0;
    state_ = gate_ ? StreamState::Idle : StreamState::Disabled;
}

void StreamSessionManager::tick(uint64_t utc, bool trusted, uint32_t ms) {
    if (state_ == StreamState::Starting || state_ == StreamState::Streaming ||
        state_ == StreamState::PausedForEvent) {
        if (!trusted || utc < last_utc_) stop(StreamReason::TimeInvalid);
        else if (expired(utc, trusted, ms)) stop(StreamReason::Expired);
        else last_utc_ = utc;
    }
}

void StreamSessionManager::reboot() {
    ++generation_;
    memset(session_id_, 0, sizeof(session_id_));
    memset(jti_, 0, sizeof(jti_));
    last_utc_ = 0;
    memset(used_jti_, 0, sizeof(used_jti_));
    used_count_ = 0;
    gate_ = false;
    state_ = StreamState::Disabled;
    reason_ = StreamReason::Rebooted;
}

bool StreamSessionManager::frameAllowed(uint32_t generation) const {
    return gate_ && state_ == StreamState::Streaming && generation == generation_;
}

} // namespace snapdoor
