#pragma once
#include <stddef.h>
#include <stdint.h>

namespace snapdoor {

enum class WifiPhase : uint8_t { Unconfigured, Connecting, Connected, Lost, WaitingRetry };
struct WifiCounters { uint32_t attempts=0, losses=0, retries=0, timeouts=0; };

// All time comparisons use unsigned millis differences or bounded signed deadlines.
class WifiStateMachine {
public:
    void configure(bool hasCredentials, uint32_t nowMs);
    bool step(uint32_t nowMs, bool hasIp, uint32_t randomWord);
    WifiPhase phase() const { return phase_; }
    WifiCounters counters() const { return counts_; }
    uint32_t retryDelayMs() const { return retry_delay_ms_; }
private:
    void scheduleRetry(uint32_t nowMs, uint32_t randomWord);
    WifiPhase phase_ = WifiPhase::Unconfigured;
    WifiCounters counts_{};
    uint32_t attempt_started_ms_ = 0, retry_started_ms_ = 0;
    uint32_t retry_delay_ms_ = 0, next_base_ms_ = 0;
};

struct ClockEstimate { bool valid=false; int64_t epoch_seconds=0; };
class TimeStateMachine {
public:
    bool onNtpSync(int64_t utcSeconds, uint32_t nowMs);
    ClockEstimate estimate(uint32_t nowMs) const;
    bool needsResync(uint32_t nowMs) const;
    void expire(uint32_t nowMs);
    void invalidate() { valid_ = false; }
    uint32_t rollbacks() const { return rollbacks_; }
private:
    bool valid_ = false;
    int64_t anchor_utc_ = 0;
    uint32_t anchor_ms_ = 0;
    uint32_t rollbacks_ = 0;
};

enum class HttpError : uint8_t {
    None, WifiUnavailable, TimeInvalid, InvalidEndpoint, MissingTrustAnchor,
    DnsFailure, ConnectTimeout, TlsFailure, InvalidCertificate,
    HostnameMismatch, WriteTimeout, ReadTimeout, Interrupted, PartialWrite,
    InvalidResponse, ResponseTooLarge, BadRequest, Unauthorized, Forbidden,
    NotFound, Conflict, PayloadTooLarge, RateLimited, ServerError,
    OtherHttpError, AckUnverified
};
enum class RetryClass : uint8_t { None, Transient, Configuration, Authentication, Business };
HttpError classifyStatus(int status);
RetryClass retryClass(HttpError error);
bool validHost(const char* host);
bool validPath(const char* path);
bool validToken(const char* token);
uint32_t parseRetryAfterSeconds(const char* value);

} // namespace snapdoor
