#include "NetworkPolicy.h"
#include "config.h"
#include <string.h>
#include <limits.h>

namespace snapdoor {

void WifiStateMachine::configure(bool hasCredentials, uint32_t nowMs) {
    counts_ = {};
    next_base_ms_ = cfg::RETRY_INITIAL_DELAY_MS;
    retry_started_ms_ = nowMs;
    retry_delay_ms_ = 0;
    phase_ = hasCredentials ? WifiPhase::WaitingRetry : WifiPhase::Unconfigured;
}

void WifiStateMachine::scheduleRetry(uint32_t nowMs, uint32_t randomWord) {
    const uint32_t base = next_base_ms_;
    const uint32_t room = cfg::RETRY_MAX_DELAY_MS - base;
    const uint32_t jitter = randomWord % (base / 4 + 1);
    retry_delay_ms_ = base + (jitter < room ? jitter : room);
    retry_started_ms_ = nowMs;
    next_base_ms_ = base >= cfg::RETRY_MAX_DELAY_MS / 2
        ? cfg::RETRY_MAX_DELAY_MS : base * 2;
    phase_ = WifiPhase::WaitingRetry;
    ++counts_.retries;
}

bool WifiStateMachine::step(uint32_t nowMs, bool hasIp, uint32_t randomWord) {
    if (phase_ == WifiPhase::Unconfigured) return false;
    if (phase_ == WifiPhase::Connected) {
        if (hasIp) return false;
        ++counts_.losses;
        phase_ = WifiPhase::Lost;
        next_base_ms_ = cfg::RETRY_INITIAL_DELAY_MS;
        return false;
    }
    if (phase_ == WifiPhase::Lost) { scheduleRetry(nowMs, randomWord); return false; }
    if (phase_ == WifiPhase::Connecting) {
        if (hasIp) {
            phase_ = WifiPhase::Connected;
            next_base_ms_ = cfg::RETRY_INITIAL_DELAY_MS;
            return false;
        }
        if (uint32_t(nowMs - attempt_started_ms_) >= cfg::WIFI_CONNECT_TIMEOUT_MS) {
            ++counts_.timeouts;
            scheduleRetry(nowMs, randomWord);
        }
        return false;
    }
    if (hasIp) { phase_ = WifiPhase::Connected; next_base_ms_ = cfg::RETRY_INITIAL_DELAY_MS; return false; }
    if (uint32_t(nowMs - retry_started_ms_) < retry_delay_ms_) return false;
    phase_ = WifiPhase::Connecting;
    attempt_started_ms_ = nowMs;
    ++counts_.attempts;
    return true;
}

bool TimeStateMachine::onNtpSync(int64_t utcSeconds, uint32_t nowMs) {
    if (utcSeconds < cfg::NTP_MIN_EPOCH_UTC) { valid_ = false; return false; }
    const ClockEstimate old = estimate(nowMs);
    if (old.valid && utcSeconds + cfg::NTP_ROLLBACK_TOLERANCE_SEC < old.epoch_seconds) ++rollbacks_;
    anchor_utc_ = utcSeconds;
    anchor_ms_ = nowMs;
    valid_ = true;
    return true;
}

ClockEstimate TimeStateMachine::estimate(uint32_t nowMs) const {
    if (!valid_) return {};
    const uint32_t age = uint32_t(nowMs - anchor_ms_);
    if (age > cfg::NTP_HOLDOVER_MS) return {};
    ClockEstimate result;
    result.valid = true;
    result.epoch_seconds = anchor_utc_ + age / 1000;
    return result;
}

bool TimeStateMachine::needsResync(uint32_t nowMs) const {
    return !valid_ || uint32_t(nowMs - anchor_ms_) >= cfg::NTP_RESYNC_INTERVAL_MS;
}

void TimeStateMachine::expire(uint32_t nowMs) {
    if (valid_ && uint32_t(nowMs - anchor_ms_) > cfg::NTP_HOLDOVER_MS) valid_ = false;
}

HttpError classifyStatus(int status) {
    if (status >= 200 && status < 300) return HttpError::AckUnverified;
    switch (status) {
        case 400: return HttpError::BadRequest;
        case 401: return HttpError::Unauthorized;
        case 403: return HttpError::Forbidden;
        case 404: return HttpError::NotFound;
        case 408: return HttpError::ReadTimeout;
        case 409: return HttpError::Conflict;
        case 413: return HttpError::PayloadTooLarge;
        case 429: return HttpError::RateLimited;
        default: return status >= 500 && status <= 599 ? HttpError::ServerError : HttpError::OtherHttpError;
    }
}

RetryClass retryClass(HttpError error) {
    switch (error) {
        case HttpError::None: case HttpError::AckUnverified: return RetryClass::None;
        case HttpError::WifiUnavailable: case HttpError::DnsFailure:
        case HttpError::ConnectTimeout: case HttpError::WriteTimeout:
        case HttpError::ReadTimeout: case HttpError::Interrupted:
        case HttpError::PartialWrite: case HttpError::RateLimited:
        case HttpError::ServerError: return RetryClass::Transient;
        case HttpError::Unauthorized: case HttpError::Forbidden: return RetryClass::Authentication;
        case HttpError::BadRequest: case HttpError::NotFound:
        case HttpError::Conflict: case HttpError::PayloadTooLarge:
        case HttpError::OtherHttpError: return RetryClass::Business;
        default: return RetryClass::Configuration;
    }
}

bool validHost(const char* host) {
    if (!host) return false;
    const size_t n = strlen(host);
    if (n < 4 || n > 253 || host[0] == '.' || host[n-1] == '.') return false;
    if (n >= 8 && strcmp(host + n - 8, ".invalid") == 0) return false;
    bool dot = false;
    for (size_t i=0; i<n; ++i) {
        const char c = host[i];
        if (c == '.') dot = true;
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '.')) return false;
        if (c == '.' && i && host[i-1] == '.') return false;
    }
    return dot;
}

bool validPath(const char* path) {
    if (!path || path[0] != '/') return false;
    const size_t n = strlen(path);
    if (n > 256 || strstr(path, "//") || strstr(path, "..")) return false;
    for (size_t i=0; i<n; ++i) if (path[i] <= 0x20 || path[i] >= 0x7F ||
                                      path[i] == '\\' || path[i] == '#') return false;
    return true;
}

bool validToken(const char* token) {
    if (!token || !token[0] || strlen(token) > 512) return false;
    if (strncmp(token, "REPLACE_", 8) == 0 || strncmp(token, "YOUR_", 5) == 0) return false;
    for (const char* p=token; *p; ++p) if (*p <= 0x20 || *p >= 0x7F) return false;
    return true;
}

uint32_t parseRetryAfterSeconds(const char* value) {
    if (!value || !*value) return 0;
    uint32_t n=0;
    for (const char* p=value; *p; ++p) {
        if (*p < '0' || *p > '9') return 0; // HTTP-date requires trusted UTC and is deferred
        if (n > (cfg::RETRY_MAX_DELAY_MS / 1000) / 10) return 0;
        n = n * 10 + (*p - '0');
        if (n > cfg::RETRY_MAX_DELAY_MS / 1000) return 0;
    }
    return n;
}

} // namespace snapdoor
