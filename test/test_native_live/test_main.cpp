#include <unity.h>
#include <string.h>
#include <stdio.h>
#include "services/StreamAuth.h"
#include "services/StreamSessionManager.h"
#include "services/LiveFrameSlot.h"
#include "services/CapturePriority.h"
#include "services/LiveCaptureCredit.h"

using namespace snapdoor;
void setUp() {}
void tearDown() {}

static uint8_t key[65], signature[64];
static const char* keyHex = "046b17d1f2e12c4247f8bce6e563a440f277037d812deb33a0f4a13945d898c2964fe342e2fe1a7f9b8ee7eb4a7c0f9e162bce33576b315ececbb6406837bf51f5";
static const char* sigHex = "3b64f9ba61c5e22adb477baf6ca6351d0b0e3ef56d7393b80dfb97b2fd194aa849502b7a718071ba525ba381728dfdbc8c0b63e69ee481f4af158435e9bf0e04";
static const char* wrongScopeSigHex = "ca578adefa955ab5a44f70c81cc42edf4a8d7da9dc795f34d22c8991f65c08973ac831a579f015c6a7fc3c012ed3962f1b0143b026a71a8dd15375b825b2d850";
static const char* noPermissionSigHex = "6300ef766ace8b5138b9b1edff43e79422a1812a14d87d24ba02a6003674f56e2b805f1775e3e75d584df84b3aca75ba52935735b419aed6b93c515bdaecacc8";
static int digit(char c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; }
static void decode(const char* hex, uint8_t* out, size_t n) {
    for (size_t i = 0; i < n; ++i) out[i] = uint8_t((digit(hex[i * 2]) << 4) | digit(hex[i * 2 + 1]));
}
static StreamCapability capability() {
    return {"test-issuer", "snapdoor-live", "SD-TEST", "BOOT-1", "live:view",
            "S-1", "J-1", 100, 160, true, signature, sizeof(signature)};
}
static StreamAuthContext context() {
    return {"test-issuer", "SD-TEST", "BOOT-1", 120, true, true, false, false};
}

void test_real_p256_signature_and_claims() {
    decode(keyHex, key, sizeof(key)); decode(sigHex, signature, sizeof(signature));
    auto c = capability(); auto ctx = context();
    TEST_ASSERT_EQUAL(StreamAuthResult::Allowed, StreamAuth::verify(c, ctx, key));
    signature[0] ^= 1;
    TEST_ASSERT_EQUAL(StreamAuthResult::BadSignature, StreamAuth::verify(c, ctx, key));
    signature[0] ^= 1;
    c.device_id = "OTHER";
    TEST_ASSERT_EQUAL(StreamAuthResult::BadSignature, StreamAuth::verify(c, ctx, key));
}

void test_claim_context_and_boundaries() {
    auto c = capability(); auto ctx = context();
    ctx.device_id = "OTHER";
    TEST_ASSERT_EQUAL(StreamAuthResult::WrongDevice, StreamAuth::verify(c, ctx, key));
    ctx = context(); ctx.boot_id = "OLD";
    TEST_ASSERT_EQUAL(StreamAuthResult::WrongBoot, StreamAuth::verify(c, ctx, key));
    ctx = context(); ctx.now_utc = 99;
    TEST_ASSERT_EQUAL(StreamAuthResult::NotYetValid, StreamAuth::verify(c, ctx, key));
    ctx.now_utc = 160;
    TEST_ASSERT_EQUAL(StreamAuthResult::Expired, StreamAuth::verify(c, ctx, key));
    ctx = context(); ctx.trusted_time = false;
    TEST_ASSERT_EQUAL(StreamAuthResult::TimeInvalid, StreamAuth::verify(c, ctx, key));
    ctx = context(); ctx.revocation_fresh = false;
    TEST_ASSERT_EQUAL(StreamAuthResult::RevocationStale, StreamAuth::verify(c, ctx, key));
    ctx = context(); ctx.revoked = true;
    TEST_ASSERT_EQUAL(StreamAuthResult::Revoked, StreamAuth::verify(c, ctx, key));
    ctx = context(); ctx.jti_used_for_other_session = true;
    TEST_ASSERT_EQUAL(StreamAuthResult::Replay, StreamAuth::verify(c, ctx, key));
}

void test_signed_wrong_scope_and_permission() {
    uint8_t variant[64]{};
    auto c = capability(); auto ctx = context();
    decode(wrongScopeSigHex, variant, sizeof(variant));
    c.scope = "live:admin"; c.signature = variant;
    TEST_ASSERT_EQUAL(StreamAuthResult::WrongScope, StreamAuth::verify(c, ctx, key));
    decode(noPermissionSigHex, variant, sizeof(variant));
    c.scope = "live:view"; c.camera_view = false;
    TEST_ASSERT_EQUAL(StreamAuthResult::PermissionDenied, StreamAuth::verify(c, ctx, key));
}

void test_session_duplicate_busy_and_stop() {
    StreamSessionManager s;
    TEST_ASSERT_EQUAL(StreamState::Disabled, s.state());
    s.setGate(true);
    StreamGrant a{"S-1", "J-1", 160, 1000, true};
    TEST_ASSERT_EQUAL(StreamStart::Started, s.start(a, 120, true, 1000));
    const uint32_t g = s.generation();
    TEST_ASSERT_TRUE(s.started(g));
    TEST_ASSERT_EQUAL(StreamStart::Duplicate, s.start(a, 121, true, 2000));
    StreamGrant b{"S-2", "J-2", 160, 1000, true};
    TEST_ASSERT_EQUAL(StreamStart::Rejected, s.start(b, 121, true, 2000));
    TEST_ASSERT_EQUAL(StreamReason::Busy, s.reason());
    s.stop(StreamReason::Stopped); s.stop(StreamReason::Revoked);
    TEST_ASSERT_EQUAL(StreamState::Stopping, s.state());
    TEST_ASSERT_FALSE(s.frameAllowed(g));
    TEST_ASSERT_EQUAL(StreamReason::Stopped, s.reason());
    s.cleanup();
    TEST_ASSERT_EQUAL(StreamState::Idle, s.state());
    TEST_ASSERT_EQUAL(StreamStart::Rejected, s.start(a, 122, true, 3000));
    TEST_ASSERT_EQUAL(StreamReason::Replay, s.reason());
}

void test_pause_expiry_rollover_and_gate() {
    StreamSessionManager s; s.setGate(true);
    StreamGrant a{"S-1", "J-1", 160, 0xFFFFFFF0u, true};
    TEST_ASSERT_EQUAL(StreamStart::Started, s.start(a, 120, true, 0xFFFFFFF0u));
    const uint32_t g = s.generation(); s.started(g);
    TEST_ASSERT_TRUE(s.pauseForEvent());
    TEST_ASSERT_FALSE(s.frameAllowed(g));
    TEST_ASSERT_TRUE(s.resume(g, 121, true, 0x10u));
    s.tick(159, true, 0x20u);
    TEST_ASSERT_TRUE(s.frameAllowed(g));
    s.tick(160, true, 0x30u);
    TEST_ASSERT_EQUAL(StreamState::Stopping, s.state());
    s.setGate(false); s.cleanup();
    TEST_ASSERT_EQUAL(StreamState::Disabled, s.state());
}

void test_clock_rollback_and_camera_error() {
    StreamSessionManager s; s.setGate(true);
    StreamGrant a{"S", "J", 160, 1000, true};
    s.start(a, 120, true, 1000); s.started(s.generation());
    s.tick(121, true, 1100);
    s.tick(119, true, 1200);
    TEST_ASSERT_EQUAL(StreamReason::TimeInvalid, s.reason());
    s.cleanup();
    StreamGrant b{"S", "J-2", 160, 2000, true};
    s.start(b, 120, true, 2000);
    s.fail(StreamReason::CameraFailed);
    TEST_ASSERT_EQUAL(StreamState::Error, s.state());
    TEST_ASSERT_EQUAL(StreamReason::CameraFailed, s.reason());
    s.cleanup();
    TEST_ASSERT_EQUAL(StreamState::Idle, s.state());
}

void test_disconnect_disarm_revoke_wifi_reboot() {
    StreamReason reasons[] = {StreamReason::Disconnected, StreamReason::Disarmed,
                              StreamReason::Revoked, StreamReason::WifiLost};
    for (auto reason : reasons) {
        StreamSessionManager s; s.setGate(true);
        StreamGrant a{"S", "J", 160, 1000, true};
        s.start(a, 120, true, 1000); s.started(s.generation());
        s.stop(reason);
        TEST_ASSERT_EQUAL(reason, s.reason());
        TEST_ASSERT_EQUAL(StreamState::Stopping, s.state());
        s.cleanup();
        TEST_ASSERT_EQUAL(StreamState::Idle, s.state());
    }
    StreamSessionManager s; s.setGate(true);
    StreamGrant a{"S", "J", 160, 1000, true};
    s.start(a, 120, true, 1000);
    s.reboot();
    TEST_ASSERT_EQUAL(StreamState::Disabled, s.state());
    TEST_ASSERT_EQUAL_STRING("", s.sessionId());
}

struct TestAllocator : ILiveBufferAllocator {
    uint8_t bytes[16]{};
    bool fail = false;
    int frees = 0;
    uint8_t* allocate(size_t n) override { return fail || n > sizeof(bytes) ? nullptr : bytes; }
    void release(uint8_t*) override { ++frees; }
};
static void countRelease(void* context, void*) { ++*static_cast<int*>(context); }
static CameraFrame sampleFrame(int& releases) {
    static const uint8_t jpeg[] = {0xFF, 0xD8, 0x01, 0xFF, 0xD9};
    return CameraFrame::adopt(jpeg, sizeof(jpeg), reinterpret_cast<void*>(1),
                              &releases, countRelease);
}

void test_slot_copy_releases_driver_before_sender() {
    TestAllocator allocator;
    LiveFrameSlot slot(allocator);
    TEST_ASSERT_TRUE(slot.begin(16));
    int returns = 0;
    CameraFrame frame = sampleFrame(returns);
    TEST_ASSERT_EQUAL(LiveSlotResult::Ready, slot.publish(frame, 7, 7));
    TEST_ASSERT_EQUAL_INT(1, returns);
    TEST_ASSERT_FALSE(frame.valid());
    LiveFrameView view{};
    TEST_ASSERT_TRUE(slot.take(7, view));
    TEST_ASSERT_EQUAL_PTR(allocator.bytes, view.data);
    TEST_ASSERT_EQUAL_UINT32(5, view.size);
    TEST_ASSERT_EQUAL_HEX8(0xD9, view.data[4]);
    TEST_ASSERT_FALSE(slot.end()); // sender still owns copy
    TEST_ASSERT_EQUAL_INT(0, allocator.frees);
    slot.release();
    TEST_ASSERT_EQUAL_INT(1, allocator.frees);
}

void test_slot_busy_stale_and_allocation_failure() {
    TestAllocator allocator; allocator.fail = true;
    LiveFrameSlot slot(allocator);
    TEST_ASSERT_FALSE(slot.begin(16));
    int returns = 0;
    CameraFrame first = sampleFrame(returns);
    TEST_ASSERT_EQUAL(LiveSlotResult::NotAllocated, slot.publish(first, 1, 1));
    TEST_ASSERT_EQUAL_INT(1, returns);
    allocator.fail = false;
    TEST_ASSERT_TRUE(slot.begin(16));
    CameraFrame stale = sampleFrame(returns);
    TEST_ASSERT_EQUAL(LiveSlotResult::StaleGeneration, slot.publish(stale, 1, 2));
    CameraFrame ready = sampleFrame(returns);
    TEST_ASSERT_EQUAL(LiveSlotResult::Ready, slot.publish(ready, 2, 2));
    CameraFrame busy = sampleFrame(returns);
    TEST_ASSERT_EQUAL(LiveSlotResult::Busy, slot.publish(busy, 2, 2));
    TEST_ASSERT_EQUAL_INT(4, returns);
    slot.cancel(2);
    TEST_ASSERT_FALSE(slot.busy());
    TEST_ASSERT_TRUE(slot.end());
}

void test_slot_rejects_bad_and_oversize_jpeg() {
    TestAllocator allocator; LiveFrameSlot slot(allocator);
    TEST_ASSERT_TRUE(slot.begin(4));
    int returns = 0;
    CameraFrame large = sampleFrame(returns);
    TEST_ASSERT_EQUAL(LiveSlotResult::TooLarge, slot.publish(large, 1, 1));
    TEST_ASSERT_EQUAL_INT(1, returns);
    slot.end(); TEST_ASSERT_TRUE(slot.begin(16));
    const uint8_t invalid[] = {0xFF, 0xD8, 1, 2, 3};
    CameraFrame bad = CameraFrame::adopt(invalid, sizeof(invalid), reinterpret_cast<void*>(1),
                                         &returns, countRelease);
    TEST_ASSERT_EQUAL(LiveSlotResult::InvalidJpeg, slot.publish(bad, 1, 1));
    TEST_ASSERT_EQUAL_INT(2, returns);
    TEST_ASSERT_FALSE(slot.busy());
}

void test_priority_order() {
    TEST_ASSERT_EQUAL(CapturePriority::DoorEvent, nextCapture(true, true, true));
    TEST_ASSERT_EQUAL(CapturePriority::Remote, nextCapture(false, true, true));
    TEST_ASSERT_EQUAL(CapturePriority::Live, nextCapture(false, false, true));
    TEST_ASSERT_EQUAL(CapturePriority::None, nextCapture(false, false, false));
}

void test_replay_ledger_fails_closed_when_full() {
    StreamSessionManager s; s.setGate(true);
    char ids[16][8]{};
    for (unsigned i = 0; i < 16; ++i) {
        snprintf(ids[i], sizeof(ids[i]), "J-%u", i);
        StreamGrant grant{"S", ids[i], 160, 1000, true};
        TEST_ASSERT_EQUAL(StreamStart::Started, s.start(grant, 120, true, 1000));
        s.stop(StreamReason::Stopped); s.cleanup();
    }
    StreamGrant extra{"S", "J-16", 160, 1000, true};
    TEST_ASSERT_EQUAL(StreamStart::Rejected, s.start(extra, 120, true, 1000));
    TEST_ASSERT_EQUAL(StreamReason::LedgerFull, s.reason());
}

void test_live_credit_coalesces_and_cancels() {
    LiveCaptureCredit credit;
    TEST_ASSERT_TRUE(credit.request(7));
    TEST_ASSERT_FALSE(credit.request(8));
    TEST_ASSERT_EQUAL_UINT32(7, credit.take());
    TEST_ASSERT_EQUAL_UINT32(0, credit.take());
    TEST_ASSERT_TRUE(credit.request(8));
    credit.cancel();
    TEST_ASSERT_EQUAL_UINT32(0, credit.pending());
    TEST_ASSERT_FALSE(credit.request(0));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_real_p256_signature_and_claims);
    RUN_TEST(test_claim_context_and_boundaries);
    RUN_TEST(test_signed_wrong_scope_and_permission);
    RUN_TEST(test_session_duplicate_busy_and_stop);
    RUN_TEST(test_pause_expiry_rollover_and_gate);
    RUN_TEST(test_clock_rollback_and_camera_error);
    RUN_TEST(test_disconnect_disarm_revoke_wifi_reboot);
    RUN_TEST(test_slot_copy_releases_driver_before_sender);
    RUN_TEST(test_slot_busy_stale_and_allocation_failure);
    RUN_TEST(test_slot_rejects_bad_and_oversize_jpeg);
    RUN_TEST(test_priority_order);
    RUN_TEST(test_replay_ledger_fails_closed_when_full);
    RUN_TEST(test_live_credit_coalesces_and_cancels);
    return UNITY_END();
}
