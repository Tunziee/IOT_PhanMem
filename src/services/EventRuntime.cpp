#include "EventRuntime.h"
#include <Preferences.h>
#include <limits.h>
#include "config.h"
#include "network/TimeService.h"
#include "CapturePriority.h"

namespace snapdoor {

bool NvsEpochStore::advance(uint64_t& epoch) {
    epoch = 0;
    Preferences prefs;
    if (!prefs.begin("event_ids", false)) return false;
    const uint64_t previous = prefs.isKey("boot_epoch")
        ? prefs.getULong64("boot_epoch", UINT64_MAX) : 0;
    if (previous == UINT64_MAX) { prefs.end(); return false; }
    const uint64_t next = previous + 1;
    const size_t written = prefs.putULong64("boot_epoch", next);
    prefs.end();
    if (written != sizeof(next)) return false;
    epoch = next;
    return true;
}

bool EventRuntime::begin() {
    if (ready()) return true;
    if (queue_ || remote_queue_ || worker_) return false;
    queue_ = xQueueCreate(cfg::EVENT_QUEUE_SIZE, sizeof(EventRecord));
    if (!queue_) return false;
    remote_queue_ = xQueueCreate(cfg::REMOTE_CAPTURE_QUEUE_SIZE, sizeof(RemoteRequest));
    if (!remote_queue_) { vQueueDelete(queue_); queue_ = nullptr; return false; }
    if (xTaskCreate(taskEntry, "capture", cfg::CAPTURE_TASK_STACK_BYTES,
                    this, cfg::CAPTURE_TASK_PRIORITY, &worker_) != pdPASS) {
        vQueueDelete(queue_);
        vQueueDelete(remote_queue_);
        queue_ = nullptr;
        remote_queue_ = nullptr;
        worker_ = nullptr;
        return false;
    }
    return true;
}

#ifdef SNAPDOOR_HW_TEST_PROFILE
bool EventRuntime::requestDiagnostic(HardwareDiagnostic command) {
    if (!ready() || command == HardwareDiagnostic::None ||
        (handoff_ && handoff_->ready())) return false;
    HardwareDiagnostic empty = HardwareDiagnostic::None;
    return diagnostic_.compare_exchange_strong(empty, command);
}

void EventRuntime::runDiagnostic(HardwareDiagnostic command) {
    if (command == HardwareDiagnostic::SdReadWrite) {
        static const uint8_t probe[] = {'S','N','A','P','D','O','O','R'};
        const SdDiagnosticResult result = sd_.diagnosticWriteRead(probe, sizeof(probe), false);
        Serial.printf("DIAG_SD result=%u path=%s\n", static_cast<unsigned>(result),
                      cfg::HW_TEST_SD_PROBE_PATH);
        return;
    }
    const CameraResult started = camera_.begin();
    Serial.printf("DIAG_CAMERA_BEGIN result=%u psram=%u\n",
                  static_cast<unsigned>(started), camera_.hasPsram() ? 1U : 0U);
    if (started != CameraResult::Ok) return;
    CameraFrame frame;
    const CameraResult captured = camera_.capture(frame);
    Serial.printf("DIAG_CAMERA_CAPTURE result=%u jpeg_bytes=%lu\n",
                  static_cast<unsigned>(captured),
                  static_cast<unsigned long>(frame.valid() ? frame.size() : 0));
    if (captured == CameraResult::Ok && command == HardwareDiagnostic::CameraToSd) {
        const SdDiagnosticResult saved = sd_.diagnosticWriteRead(frame.data(), frame.size(), true);
        Serial.printf("DIAG_CAMERA_SD result=%u path=%s\n", static_cast<unsigned>(saved),
                      cfg::HW_TEST_SD_JPEG_PATH);
    }
    frame.reset();
    Serial.printf("DIAG_CAMERA_END result=%u\n", static_cast<unsigned>(camera_.end()));
}
#endif

bool EventRuntime::requestRemoteCapture(const EventRecord& event, const char* commandId,
                                        const CommandDeadline& deadline) {
    if (!ready() || !remote_queue_ || !remote_sink_ || !commandId ||
        !commandId[0] || strlen(commandId) >= sizeof(RemoteRequest::command_id) ||
        event.type != EventType::TestCapture) return false;
    RemoteRequest request{};
    request.event = event;
    strcpy(request.command_id, commandId);
    request.deadline = deadline;
    const bool accepted = xQueueSend(remote_queue_, &request, 0) == pdTRUE;
    if (accepted) live_credit_.cancel();
    return accepted;
}

ExecutionDecision EventRuntime::checkRemote(const RemoteRequest& request) const {
    if (!time_ || !handoff_) return ExecutionDecision::ClockInvalid;
    const uint32_t nowMs = millis();
    const EventTime utc = time_->eventTime(nowMs);
    return CommandManager::checkExecution(request.deadline, request.command_id,
        handoff_->commandDeviceId(), utc.valid ? utc.utc : nullptr, nowMs,
        capture_allowed_.load());
}

IEventQueue::PushResult EventRuntime::push(const EventRecord& event) {
    if (!ready()) return PushResult::Unavailable;
    if (xQueueSend(queue_, &event, 0) != pdTRUE) return PushResult::Full;
    live_credit_.cancel(); // queued door event takes next camera boundary
    const UBaseType_t used = cfg::EVENT_QUEUE_SIZE - uxQueueSpacesAvailable(queue_);
    if (used > queue_high_water_.load()) queue_high_water_.store(used);
    return PushResult::Accepted;
}

bool EventRuntime::requestLiveCapture(uint32_t generation) {
#ifdef SNAPDOOR_LIVE_TEST_PROFILE
    constexpr bool testProfile = true;
#else
    constexpr bool testProfile = false;
#endif
    if ((!cfg::LIVE_CAMERA_ENABLED && !testProfile) || !ready() || !live_sink_ || !generation ||
        !capture_allowed_.load() ||
        !live_sink_->allowed(generation) || uxQueueMessagesWaiting(queue_) ||
        uxQueueMessagesWaiting(remote_queue_)) return false;
    return live_credit_.request(generation);
}

bool EventRuntime::priorityCaptureActive() const {
    return processing_priority_.load() ||
           (queue_ && uxQueueMessagesWaiting(queue_) != 0) ||
           (remote_queue_ && uxQueueMessagesWaiting(remote_queue_) != 0);
}

bool EventRuntime::capture(CameraFrame& frame) {
    if (!capture_allowed_.load()) {
        if (active_remote_) remote_abort_ = ExecutionDecision::PolicyBlocked;
        return false;
    }
    if (active_remote_ &&
        (remote_abort_ = checkRemote(*active_remote_)) != ExecutionDecision::Allowed) return false;
    if (!camera_.ready() && camera_.begin() != CameraResult::Ok) return false;
    if (!capture_allowed_.load()) {
        if (active_remote_) remote_abort_ = ExecutionDecision::PolicyBlocked;
        return false;
    }
    if (active_remote_ &&
        (remote_abort_ = checkRemote(*active_remote_)) != ExecutionDecision::Allowed) return false;
    return camera_.capture(frame) == CameraResult::Ok;
}

void EventRuntime::taskEntry(void* arg) { static_cast<EventRuntime*>(arg)->run(); }

void EventRuntime::run() {
    // SD initialization/recovery is worker-only; never a control-loop operation.
    const SdInitResult sdResult = sd_.begin();
    if (sdResult == SdInitResult::Ok) {
        const RecoveryReport recovery = sd_.recover();
        Serial.printf("SD_RECOVERY ready=%lu acked=%lu blocked=%lu invalid=%lu unfinished=%lu\n",
                      static_cast<unsigned long>(recovery.ready),
                      static_cast<unsigned long>(recovery.acknowledged),
                      static_cast<unsigned long>(recovery.blocked),
                      static_cast<unsigned long>(recovery.invalidReady),
                      static_cast<unsigned long>(recovery.unfinishedFiles));
    } else {
        Serial.printf("SD_INIT_ERROR=%u\n", static_cast<unsigned>(sdResult));
    }
    CaptureWorker pipeline(*this, handoff_);
    EventRecord event;
    for (;;) {
#ifdef SNAPDOOR_HW_TEST_PROFILE
        const HardwareDiagnostic command = diagnostic_.exchange(HardwareDiagnostic::None);
        if (command != HardwareDiagnostic::None) {
            runDiagnostic(command);
            stack_high_water_.store(uxTaskGetStackHighWaterMark(nullptr));
            continue;
        }
#endif
        // Door event first, then remote capture, then at most one Live credit.
        const CapturePriority priority = nextCapture(
            uxQueueMessagesWaiting(queue_) != 0,
            remote_queue_ && uxQueueMessagesWaiting(remote_queue_) != 0,
            live_credit_.pending() != 0);
        if (priority == CapturePriority::DoorEvent &&
            xQueueReceive(queue_, &event, 0) == pdTRUE) {
            processing_priority_.store(true);
            const CaptureProcessResult result = pipeline.process(event, millis());
            processing_priority_.store(false);
            processed_.fetch_add(1);
            if (result != CaptureProcessResult::Accepted) rejected_.fetch_add(1);
            stack_high_water_.store(uxTaskGetStackHighWaterMark(nullptr));
            Serial.printf("EVENT_WORKER id=%s result=%u image=%u sync=%u\n",
                          event.event_id, static_cast<unsigned>(result),
                          static_cast<unsigned>(event.image_status),
                          static_cast<unsigned>(event.sync_status));
            continue;
        }
        RemoteRequest remote{};
        if (priority == CapturePriority::Remote && !uxQueueMessagesWaiting(queue_) &&
            remote_queue_ &&
            xQueueReceive(remote_queue_, &remote, 0) == pdTRUE) {
            remote_abort_ = checkRemote(remote);
            active_remote_ = remote_abort_ == ExecutionDecision::Allowed ? &remote : nullptr;
            processing_priority_.store(true);
            const CaptureProcessResult result = active_remote_
                ? pipeline.process(remote.event, millis()) : CaptureProcessResult::Aborted;
            processing_priority_.store(false);
            active_remote_ = nullptr;
            RemoteCaptureCompletion completion{};
            strcpy(completion.command_id, remote.command_id);
            completion.process = result;
            completion.image = remote.event.image_status;
            completion.sync = remote.event.sync_status;
            if (remote_abort_ != ExecutionDecision::Allowed)
                strcpy(completion.error_code, CommandManager::executionError(remote_abort_));
            if (!remote_sink_->completeRemoteCapture(completion))
                Serial.printf("REMOTE_CAPTURE_RESULT_LOST id=%s\n", remote.command_id);
            stack_high_water_.store(uxTaskGetStackHighWaterMark(nullptr));
            continue;
        }
        if (priority == CapturePriority::Live) {
            const uint32_t generation = live_credit_.take();
            if (generation && live_sink_ && capture_allowed_.load() &&
                live_sink_->allowed(generation) &&
                !uxQueueMessagesWaiting(queue_) && !uxQueueMessagesWaiting(remote_queue_)) {
                CameraFrame frame;
                if ((!camera_.ready() && camera_.begin() != CameraResult::Ok) ||
                    camera_.capture(frame) != CameraResult::Ok) {
                    frame.reset();
                    live_sink_->captureFailed(generation);
                } else if (capture_allowed_.load() && live_sink_->allowed(generation) &&
                           !uxQueueMessagesWaiting(queue_) &&
                           !uxQueueMessagesWaiting(remote_queue_)) {
                    // accept() copies to its own slot; framebuffer is never sent.
                    live_sink_->accept(frame, generation);
                    frame.reset();
                } else {
                    // Priority or permission changed while the driver was busy.
                    frame.reset();
                }
            }
            continue;
        }
        // Bounded wait. A newly arriving door event is processed immediately.
        if (xQueueReceive(queue_, &event, pdMS_TO_TICKS(cfg::NETWORK_TICK_MS)) == pdTRUE) {
            processing_priority_.store(true);
            const CaptureProcessResult result = pipeline.process(event, millis());
            processing_priority_.store(false);
            processed_.fetch_add(1);
            if (result != CaptureProcessResult::Accepted) rejected_.fetch_add(1);
            stack_high_water_.store(uxTaskGetStackHighWaterMark(nullptr));
            Serial.printf("EVENT_WORKER id=%s result=%u image=%u sync=%u\n",
                          event.event_id, static_cast<unsigned>(result),
                          static_cast<unsigned>(event.image_status),
                          static_cast<unsigned>(event.sync_status));
        }
    }
}

} // namespace snapdoor
