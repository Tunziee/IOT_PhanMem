#include "EventPipeline.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>

namespace snapdoor {

bool EventIdGenerator::counterAvailable(uint64_t nextCounter) {
    return nextCounter > 0 && nextCounter <= UINT32_MAX;
}

bool EventIdGenerator::begin(const char* localId) {
    ready_ = false;
    if (!localId) return false;
    const size_t n = strlen(localId);
    if (!n || n > 22) return false;
    for (size_t i = 0; i < n; ++i) {
        const char c = localId[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '-')) return false;
    }
    uint64_t nextEpoch = 0;
    if (!store_.advance(nextEpoch) || !nextEpoch) return false;
    memcpy(prefix_, localId, n + 1);
    epoch_ = nextEpoch;
    counter_ = 0;
    snprintf(boot_id_, sizeof(boot_id_), "B-%016llX", static_cast<unsigned long long>(epoch_));
    ready_ = true;
    return true;
}

bool EventIdGenerator::next(char* out, size_t capacity) {
    if (!ready_ || !out || !counterAvailable(counter_ + 1)) return false;
    const uint64_t nextCounter = counter_ + 1;
    char candidate[64];
    const int n = snprintf(candidate, sizeof(candidate), "%s-%016llX-%08lX", prefix_,
                           static_cast<unsigned long long>(epoch_),
                           static_cast<unsigned long>(nextCounter));
    if (n <= 0 || static_cast<size_t>(n) >= sizeof(candidate) ||
        static_cast<size_t>(n) >= capacity) return false;
    memcpy(out, candidate, static_cast<size_t>(n) + 1);
    counter_ = nextCounter;
    return true;
}

void EventManager::begin(DoorState initial) { door_ = initial; }

bool EventManager::prepareTestCapture(const ConfigSnapshot& config, DoorState door,
                                      uint32_t nowMs, const EventTime& time, EventRecord& out) {
    if (config.mode != ArmMode::Armed) return false; // P-004 remains unapproved.
    EventRecord event;
    if (!ids_.next(event.event_id, sizeof(event.event_id))) return false;
    snprintf(event.boot_id, sizeof(event.boot_id), "%s", ids_.bootId());
    event.config = config;
    event.type = EventType::TestCapture;
    event.door = door;
    event.observed_ms = nowMs;
    event.confirmed_ms = nowMs;
    if (time.valid && time.utc[0] && strlen(time.utc) < sizeof(event.timestamp_utc)) {
        memcpy(event.timestamp_utc, time.utc, strlen(time.utc) + 1);
        event.time_valid = true;
    }
    event.capture_requested = true;
    out = event;
    return true;
}

DispatchOutcome EventManager::transition(DoorTransition edge, const ConfigSnapshot& config,
                                         const PolicySettings& policy, uint32_t observedMs,
                                         uint32_t confirmedMs, const EventTime& time) {
    DispatchOutcome out;
    if (edge == DoorTransition::Closed) { door_ = DoorState::Closed; return out; }
    if (edge != DoorTransition::Opened || door_ == DoorState::Open) return out;
    // An initial open is a state observation, not a CLOSED -> OPEN edge.
    if (door_ != DoorState::Closed) { door_ = DoorState::Open; return out; }
    door_ = DoorState::Open;
    out.actions = decideActions(EventType::DoorOpen, config, policy);
    // P-004 remains provisional: neither disarmed capture nor logging is live.
    if (config.mode == ArmMode::Disarmed && out.actions.create_event) {
        out.actions = EventActions{false, false, false, 0, false};
        out.result = DispatchResult::PolicyDeferred;
        return out;
    }
    if (!out.actions.create_event) return out;
    EventRecord& e = out.event;
    if (!ids_.next(e.event_id, sizeof(e.event_id))) {
        ++rejected_;
        out.result = DispatchResult::IdUnavailable;
        return out;
    }
    snprintf(e.boot_id, sizeof(e.boot_id), "%s", ids_.bootId());
    e.config = config;
    e.type = EventType::DoorOpen;
    e.door = DoorState::Open;
    e.observed_ms = observedMs;
    e.confirmed_ms = confirmedMs;
    if (time.valid && time.utc[0] && strlen(time.utc) < sizeof(e.timestamp_utc)) {
        memcpy(e.timestamp_utc, time.utc, strlen(time.utc) + 1);
        e.time_valid = true;
    }
    e.capture_requested = out.actions.capture_image;
    e.buzzer_requested = out.actions.start_buzzer;
    e.notify_requested = out.actions.request_notify;
    // timestamp remains null/unset until a trusted clock is available.
    const IEventQueue::PushResult push = queue_.push(e);
    if (push != IEventQueue::PushResult::Accepted) {
        ++rejected_;
        if (push == IEventQueue::PushResult::Full) ++overflow_;
        out.result = push == IEventQueue::PushResult::Full
            ? DispatchResult::QueueFull : DispatchResult::QueueUnavailable;
        return out;
    }
    ++accepted_;
    out.result = DispatchResult::Accepted;
    return out;
}

} // namespace snapdoor
