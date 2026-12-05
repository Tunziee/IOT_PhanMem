#pragma once

#include <stddef.h>
#include <stdint.h>
#include <type_traits>
#include "models.h"
#include "hardware/DoorSensorCore.h"
#include "services/AlarmPolicy.h"

namespace snapdoor {

// Trivially copyable message: safe for FreeRTOS byte-copy queues. No JPEG/pointers.
struct EventRecord {
    char event_id[64]{};
    char boot_id[20]{};
    char timestamp_utc[25]{}; // empty with time_valid=false means JSON null
    char image_path[64]{};   // empty until a provider commits the image
    ConfigSnapshot config{};
    EventType type = EventType::DoorOpen;
    DoorState door = DoorState::Unknown;
    ImageStatus image_status = ImageStatus::None;
    StorageProvider storage_provider = StorageProvider::None;
    SyncStatus sync_status = SyncStatus::New;
    uint32_t observed_ms = 0;
    uint32_t confirmed_ms = 0;
    uint32_t image_ready_ms = 0;
    bool time_valid = false;
    bool capture_requested = false;
    bool buzzer_requested = false;
    bool buzzer_started = false;
    bool notify_requested = false;
    bool prior_cloud_partial = false;
    bool prior_cloud_unverified = false;
};

struct EventTime {
    bool valid = false;
    char utc[25]{};
};
static_assert(std::is_trivially_copyable<EventRecord>::value,
              "FreeRTOS queues copy EventRecord bytes");
static_assert(sizeof(EventRecord) <= 256, "EventRecord must remain lightweight");

// advance() must durably commit a new boot epoch before begin() succeeds.
class IEpochStore {
public:
    virtual ~IEpochStore() = default;
    virtual bool advance(uint64_t& epoch) = 0;
};

class EventIdGenerator {
public:
    explicit EventIdGenerator(IEpochStore& store) : store_(store) {}
    bool begin(const char* localId);
    bool next(char* out, size_t capacity);
    const char* bootId() const { return boot_id_; }
    static bool counterAvailable(uint64_t nextCounter);
private:
    IEpochStore& store_;
    char prefix_[32]{};
    char boot_id_[20]{};
    uint64_t epoch_ = 0;
    uint64_t counter_ = 0;
    bool ready_ = false;
};

class IEventQueue {
public:
    virtual ~IEventQueue() = default;
    enum class PushResult : uint8_t { Accepted, Full, Unavailable };
    virtual PushResult push(const EventRecord& event) = 0; // nonblocking
};

enum class DispatchResult : uint8_t { NoEvent, PolicyDeferred, Accepted, QueueFull, QueueUnavailable, IdUnavailable };
struct DispatchOutcome {
    DispatchResult result = DispatchResult::NoEvent;
    EventActions actions{false, false, false, 0, false};
    EventRecord event{};
};

class EventManager {
public:
    EventManager(EventIdGenerator& ids, IEventQueue& queue) : ids_(ids), queue_(queue) {}
    void begin(DoorState initial);
    DispatchOutcome transition(DoorTransition edge, const ConfigSnapshot& config,
                               const PolicySettings& policy, uint32_t observedMs,
                               uint32_t confirmedMs, const EventTime& time = {});
    // Control-task only. A remote test is not an intrusion event and does not
    // enter the door-event queue until the capture worker accepts it.
    bool prepareTestCapture(const ConfigSnapshot& config, DoorState door,
                            uint32_t nowMs, const EventTime& time, EventRecord& out);
    uint32_t accepted() const { return accepted_; }
    uint32_t rejected() const { return rejected_; }
    uint32_t overflow() const { return overflow_; }
private:
    EventIdGenerator& ids_;
    IEventQueue& queue_;
    DoorState door_ = DoorState::Unknown;
    uint32_t accepted_ = 0, rejected_ = 0, overflow_ = 0;
};

} // namespace snapdoor
