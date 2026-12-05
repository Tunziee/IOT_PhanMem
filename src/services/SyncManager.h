#pragma once

#include <stddef.h>
#include <stdint.h>
#include "cloud/CloudAdapter.h"
#include "storage/PendingStore.h"

namespace snapdoor {

// Implementations must never remove a .ready record before a verified Cloud ACK.
// load() transfers ownership of a replay JPEG into a move-only CameraFrame.
class IPendingRepository {
public:
    virtual ~IPendingRepository() = default;
    virtual PendingResult save(const EventRecord& event, const CameraFrame* image,
                               const char* deviceId) = 0;
    virtual PendingResult next(const char* afterId, char* id, size_t capacity) = 0;
    virtual PendingResult load(const char* id, EventRecord& event, CameraFrame& image) = 0;
    virtual PendingResult acknowledge(const char* id, StorageProvider provider) = 0;
    virtual PendingResult block(const char* id) = 0;
};

struct SyncSettings {
    CloudEndpoint firebase{};
    CloudEndpoint supabase{};
    bool wifi_connected = false;
    bool tls_time_valid = false;
};

enum class SyncDisposition : uint8_t {
    Synced, Pending, Failed, Unverified, Unprovisioned,
    ReplayNotDue, ReplayEmpty, ReplayInvalid, LocalAckFailed
};

struct SyncResult {
    SyncDisposition disposition = SyncDisposition::Unverified;
    CloudResult firebase{};
    CloudResult supabase{};
    PendingResult pending = PendingResult::Missing;
    StorageProvider committed_provider = StorageProvider::None;
    bool firebase_attempted = false;
    bool supabase_attempted = false;
    bool partial_cloud_commit = false;
    bool uncertain_cloud_commit = false;
};

struct SyncCounters {
    uint32_t new_synced = 0, new_pending = 0, new_failed = 0, degraded = 0;
    uint32_t replay_synced = 0, replay_failed = 0, replay_invalid = 0;
    uint32_t local_ack_failed = 0, partial = 0, uncertain = 0;
};

class SyncManager {
public:
    SyncManager(ICloudService& firebase, ICloudService& supabase, IPendingRepository& pending)
        : firebase_(firebase), supabase_(supabase), pending_(pending) {}
    SyncResult deliver(EventRecord& event, const CameraFrame* image, const SyncSettings& settings);
    // One bounded replay attempt. Caller gives new events priority and ensures
    // no other JPEG is in flight while this method owns a replay frame.
    SyncResult replayOne(uint32_t nowMs, uint32_t jitterWord, const SyncSettings& settings);
    uint32_t replayDelayMs() const { return replay_delay_ms_; }
    const char* replayCursor() const { return cursor_; }
    SyncCounters counters() const { return counters_; } // network task owns mutations
private:
    static bool configured(const CloudEndpoint& endpoint, const char* eventId = nullptr);
    static bool terminal(const CloudResult& result);
    static uint32_t retryAfterMs(const SyncResult& result);
    SyncResult sendCloud(EventRecord& event, const CameraFrame* image,
                         const SyncSettings& settings);
    void schedule(uint32_t nowMs, uint32_t jitterWord, uint32_t retryAfterMs);
    void advance(const char* id);
    ICloudService& firebase_;
    ICloudService& supabase_;
    IPendingRepository& pending_;
    char cursor_[65]{};
    uint32_t replay_started_ms_ = 0;
    uint32_t replay_delay_ms_ = 0;
    uint32_t retry_base_ms_ = 0;
    SyncCounters counters_{};
};

} // namespace snapdoor
