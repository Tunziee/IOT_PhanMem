#include <unity.h>
#include <string.h>
#include <stdint.h>
#include "services/EventPipeline.h"
#include "services/CaptureWorker.h"
#include "storage/PendingStore.h"
#include "config.h"

using namespace snapdoor;

struct Epoch : IEpochStore {
    uint64_t value = 0;
    bool fail = false;
    bool advance(uint64_t& out) override {
        if (fail || value == UINT64_MAX) return false;
        out = ++value;
        return true;
    }
};

struct Queue : IEventQueue {
    EventRecord items[cfg::EVENT_QUEUE_SIZE]{};
    size_t count = 0;
    PushResult push(const EventRecord& e) override {
        if (count == cfg::EVENT_QUEUE_SIZE) return PushResult::Full;
        items[count++] = e;
        return PushResult::Accepted;
    }
};

struct UnavailableQueue : IEventQueue {
    PushResult push(const EventRecord&) override { return PushResult::Unavailable; }
};

static ConfigSnapshot armed(uint32_t version = 1) {
    return {ArmMode::Armed, true, 30, true, version};
}

static void test_id_restart_and_validation() {
    Epoch durable;
    EventIdGenerator first(durable), second(durable);
    char a[64]{}, b[64]{};
    TEST_ASSERT_TRUE(first.begin("SD-1234"));
    TEST_ASSERT_TRUE(first.next(a, sizeof(a)));
    TEST_ASSERT_TRUE(PendingStore::validId(a));
    TEST_ASSERT_TRUE(second.begin("SD-1234"));
    TEST_ASSERT_TRUE(second.next(b, sizeof(b)));
    TEST_ASSERT_NOT_EQUAL(0, strcmp(a, b));
    TEST_ASSERT_NOT_EQUAL(0, strcmp(first.bootId(), second.bootId()));
}

static void test_id_fail_closed_and_rollover() {
    Epoch durable;
    durable.fail = true;
    EventIdGenerator ids(durable);
    char id[64]{};
    TEST_ASSERT_FALSE(ids.begin("SD-1234"));
    TEST_ASSERT_FALSE(ids.next(id, sizeof(id)));
    durable.fail = false;
    TEST_ASSERT_FALSE(ids.begin("bad/path"));
    TEST_ASSERT_TRUE(ids.begin("SD-1234"));
    TEST_ASSERT_FALSE(ids.next(id, 4));
    TEST_ASSERT_TRUE(ids.next(id, sizeof(id))); // failed formatting did not consume ID
    TEST_ASSERT_TRUE(EventIdGenerator::counterAvailable(UINT32_MAX));
    TEST_ASSERT_FALSE(EventIdGenerator::counterAvailable(uint64_t(UINT32_MAX) + 1));
    durable.value = UINT64_MAX;
    TEST_ASSERT_FALSE(ids.begin("SD-1234"));
}

static void test_event_snapshot_no_duplicate_and_reopen() {
    Epoch durable; EventIdGenerator ids(durable); Queue queue;
    TEST_ASSERT_TRUE(ids.begin("SD-1"));
    EventManager manager(ids, queue); manager.begin(DoorState::Closed);
    ConfigSnapshot snapshot = armed(5);
    auto first = manager.transition(DoorTransition::Opened, snapshot,
                                    defaultPolicySettings(), 100, 150);
    TEST_ASSERT_EQUAL(DispatchResult::Accepted, first.result);
    TEST_ASSERT_EQUAL_UINT32(5, queue.items[0].config.config_version);
    TEST_ASSERT_FALSE(queue.items[0].time_valid);
    TEST_ASSERT_EQUAL(SyncStatus::New, queue.items[0].sync_status);
    TEST_ASSERT_EQUAL(ImageStatus::None, queue.items[0].image_status);
    snapshot.config_version = 6;
    TEST_ASSERT_EQUAL(DispatchResult::NoEvent,
        manager.transition(DoorTransition::Opened, snapshot, defaultPolicySettings(), 200, 250).result);
    manager.transition(DoorTransition::Closed, snapshot, defaultPolicySettings(), 300, 350);
    auto second = manager.transition(DoorTransition::Opened, snapshot,
                                     defaultPolicySettings(), 400, 450);
    TEST_ASSERT_EQUAL(DispatchResult::Accepted, second.result);
    TEST_ASSERT_NOT_EQUAL(0, strcmp(first.event.event_id, second.event.event_id));
    TEST_ASSERT_EQUAL_UINT32(5, queue.items[0].config.config_version);
    TEST_ASSERT_EQUAL_UINT32(6, queue.items[1].config.config_version);
}

static void test_boot_open_and_disarmed_deferred() {
    Epoch durable; EventIdGenerator ids(durable); Queue queue;
    TEST_ASSERT_TRUE(ids.begin("SD-1"));
    EventManager manager(ids, queue); manager.begin(DoorState::Open);
    TEST_ASSERT_EQUAL(DispatchResult::NoEvent,
        manager.transition(DoorTransition::Opened, armed(), defaultPolicySettings(), 1, 2).result);
    manager.transition(DoorTransition::Closed, armed(), defaultPolicySettings(), 3, 4);
    auto disarmed = armed(); disarmed.mode = ArmMode::Disarmed;
    auto out = manager.transition(DoorTransition::Opened, disarmed, defaultPolicySettings(), 5, 6);
    TEST_ASSERT_EQUAL(DispatchResult::PolicyDeferred, out.result);
    TEST_ASSERT_FALSE(out.actions.capture_image);
    TEST_ASSERT_EQUAL(0, queue.count);
}

static void test_queue_full_and_alarm_intent_survives() {
    Epoch durable; EventIdGenerator ids(durable); Queue queue;
    TEST_ASSERT_TRUE(ids.begin("SD-1"));
    EventManager manager(ids, queue); manager.begin(DoorState::Closed);
    for (size_t i=0; i<cfg::EVENT_QUEUE_SIZE; ++i) {
        TEST_ASSERT_EQUAL(DispatchResult::Accepted,
            manager.transition(DoorTransition::Opened, armed(), defaultPolicySettings(), i, i).result);
        manager.transition(DoorTransition::Closed, armed(), defaultPolicySettings(), i, i);
    }
    auto overflow = manager.transition(DoorTransition::Opened, armed(), defaultPolicySettings(), 9, 9);
    TEST_ASSERT_EQUAL(DispatchResult::QueueFull, overflow.result);
    TEST_ASSERT_TRUE(overflow.actions.start_buzzer);
    TEST_ASSERT_EQUAL_UINT32(1, manager.overflow());
    TEST_ASSERT_EQUAL_UINT32(1, manager.rejected());
    TEST_ASSERT_EQUAL(cfg::EVENT_QUEUE_SIZE, queue.count);
}

static void test_queue_initialization_failure_is_not_overflow() {
    Epoch durable; EventIdGenerator ids(durable); UnavailableQueue queue;
    TEST_ASSERT_TRUE(ids.begin("SD-1"));
    EventManager manager(ids, queue); manager.begin(DoorState::Closed);
    auto outcome = manager.transition(DoorTransition::Opened, armed(), defaultPolicySettings(), 1, 2);
    TEST_ASSERT_EQUAL(DispatchResult::QueueUnavailable, outcome.result);
    TEST_ASSERT_TRUE(outcome.actions.start_buzzer);
    TEST_ASSERT_EQUAL_UINT32(1, manager.rejected());
    TEST_ASSERT_EQUAL_UINT32(0, manager.overflow());
}

static int releases = 0;
static void release(void*, void*) { ++releases; }
static const uint8_t jpeg[] = {0xFF,0xD8,0x11,0xFF,0xD9};

struct FakeCamera : ICaptureSource {
    int calls = 0;
    bool fail = false;
    bool abort = false;
    bool aborted() const override { return abort; }
    bool capture(CameraFrame& frame) override {
        if (abort) return false; // Execution guard rejected before driver call.
        ++calls;
        if (fail) return false;
        frame = CameraFrame::adopt(jpeg, sizeof(jpeg), this, nullptr, release);
        return true;
    }
};

struct FakeHandoff : IEventHandoff {
    bool available = true;
    bool validEvent = true;
    bool canReserve = true;
    HandoffResult result = HandoffResult::Accepted;
    int calls = 0;
    int reservations = 0, releases = 0;
    ImageStatus observed = ImageStatus::None;
    bool sawFrame = false;
    bool ready() const override { return available; }
    bool readyFor(const EventRecord&) const override { return available && validEvent; }
    bool reserve() override { ++reservations; return canReserve; }
    void release() override { ++releases; }
    HandoffResult submit(EventRecord& event, const CameraFrame* frame) override {
        ++calls; observed = event.image_status; sawFrame = frame && frame->valid();
        return result;
    }
};

static void test_consumer_unavailable_never_captures() {
    FakeCamera camera; FakeHandoff sink; sink.available = false;
    EventRecord event; event.capture_requested = true;
    CaptureWorker worker(camera, &sink);
    TEST_ASSERT_EQUAL(CaptureProcessResult::NoConsumer, worker.process(event, 9));
    TEST_ASSERT_EQUAL(0, camera.calls);
    TEST_ASSERT_EQUAL(0, sink.calls);
}

static void test_capture_failure_metadata_only() {
    FakeCamera camera; camera.fail = true; FakeHandoff sink;
    EventRecord event; event.capture_requested = true;
    CaptureWorker worker(camera, &sink);
    TEST_ASSERT_EQUAL(CaptureProcessResult::CaptureError, worker.process(event, 9));
    TEST_ASSERT_EQUAL(ImageStatus::Error, sink.observed);
    TEST_ASSERT_FALSE(sink.sawFrame);
    TEST_ASSERT_EQUAL(SyncStatus::New, event.sync_status);
}

static void test_remote_deadline_abort_skips_driver_and_cloud_handoff() {
    FakeCamera camera; camera.abort = true; FakeHandoff sink;
    EventRecord event; event.type = EventType::TestCapture; event.capture_requested = true;
    CaptureWorker worker(camera, &sink);
    TEST_ASSERT_EQUAL(CaptureProcessResult::Aborted, worker.process(event, 9));
    TEST_ASSERT_EQUAL(0, camera.calls);
    TEST_ASSERT_EQUAL(0, sink.calls);
    TEST_ASSERT_EQUAL(1, sink.releases);
}

static void test_frame_ownership_and_storage_failure() {
    releases = 0;
    FakeCamera camera; FakeHandoff sink; sink.result = HandoffResult::StorageError;
    EventRecord event; event.capture_requested = true;
    CaptureWorker worker(camera, &sink);
    TEST_ASSERT_EQUAL(CaptureProcessResult::StorageError, worker.process(event, 99));
    TEST_ASSERT_TRUE(sink.sawFrame);
    TEST_ASSERT_EQUAL(ImageStatus::Ok, sink.observed);
    TEST_ASSERT_EQUAL_UINT32(99, event.image_ready_ms);
    TEST_ASSERT_EQUAL(1, releases);
    TEST_ASSERT_EQUAL(SyncStatus::New, event.sync_status);
}

static void test_null_handoff_and_no_image() {
    FakeCamera camera; EventRecord event; event.capture_requested = true;
    CaptureWorker unavailable(camera, nullptr);
    TEST_ASSERT_EQUAL(CaptureProcessResult::NoConsumer, unavailable.process(event, 9));
    FakeHandoff sink; event.capture_requested = false;
    CaptureWorker available(camera, &sink);
    TEST_ASSERT_EQUAL(CaptureProcessResult::Accepted, available.process(event, 9));
    TEST_ASSERT_EQUAL(0, camera.calls);
    TEST_ASSERT_FALSE(sink.sawFrame);
}

static void test_reservation_failure_never_captures() {
    FakeCamera camera; FakeHandoff sink; sink.canReserve = false;
    EventRecord event; event.capture_requested = true;
    CaptureWorker worker(camera, &sink);
    TEST_ASSERT_EQUAL(CaptureProcessResult::HandoffError, worker.process(event, 9));
    TEST_ASSERT_EQUAL(0, camera.calls);
    TEST_ASSERT_EQUAL(0, sink.calls);
    TEST_ASSERT_EQUAL(0, sink.releases);
}

static void test_invalid_cloud_identity_never_captures() {
    FakeCamera camera; FakeHandoff sink; sink.validEvent = false;
    EventRecord event; event.capture_requested = true;
    CaptureWorker worker(camera, &sink);
    TEST_ASSERT_EQUAL(CaptureProcessResult::NoConsumer, worker.process(event, 9));
    TEST_ASSERT_EQUAL(0, camera.calls);
    TEST_ASSERT_EQUAL(0, sink.reservations);
}

static void test_handoff_failure_releases_frame_and_permit_once() {
    releases = 0;
    FakeCamera camera; FakeHandoff sink; sink.result = HandoffResult::Failed;
    EventRecord event; event.capture_requested = true;
    CaptureWorker worker(camera, &sink);
    TEST_ASSERT_EQUAL(CaptureProcessResult::HandoffError, worker.process(event, 9));
    TEST_ASSERT_EQUAL(1, releases);
    TEST_ASSERT_EQUAL(1, sink.releases);
    TEST_ASSERT_EQUAL(1, sink.calls);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_id_restart_and_validation);
    RUN_TEST(test_id_fail_closed_and_rollover);
    RUN_TEST(test_event_snapshot_no_duplicate_and_reopen);
    RUN_TEST(test_boot_open_and_disarmed_deferred);
    RUN_TEST(test_queue_full_and_alarm_intent_survives);
    RUN_TEST(test_queue_initialization_failure_is_not_overflow);
    RUN_TEST(test_consumer_unavailable_never_captures);
    RUN_TEST(test_capture_failure_metadata_only);
    RUN_TEST(test_remote_deadline_abort_skips_driver_and_cloud_handoff);
    RUN_TEST(test_frame_ownership_and_storage_failure);
    RUN_TEST(test_null_handoff_and_no_image);
    RUN_TEST(test_reservation_failure_never_captures);
    RUN_TEST(test_invalid_cloud_identity_never_captures);
    RUN_TEST(test_handoff_failure_releases_frame_and_permit_once);
    return UNITY_END();
}
