#include <unity.h>
#include <string.h>
#include <string>
#include <new>
#include "services/LiveTransportCore.h"
#include "services/LiveSendPolicy.h"
#include "services/LiveRequestCodec.h"
#include "config.h"

using namespace snapdoor;
void setUp() {}
void tearDown() {}

static int digit(char c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; }
static void unhex(const char* hex, uint8_t* out, size_t n) {
    for (size_t i = 0; i < n; ++i) out[i] = uint8_t((digit(hex[i*2]) << 4) | digit(hex[i*2+1]));
}
static const char* keyHex = "046b17d1f2e12c4247f8bce6e563a440f277037d812deb33a0f4a13945d898c2964fe342e2fe1a7f9b8ee7eb4a7c0f9e162bce33576b315ececbb6406837bf51f5";
static const char* sigHex = "3b64f9ba61c5e22adb477baf6ca6351d0b0e3ef56d7393b80dfb97b2fd194aa849502b7a718071ba525ba381728dfdbc8c0b63e69ee481f4af158435e9bf0e04";
static std::string encode(const uint8_t* data, size_t length) {
    static const char abc[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::string result;
    uint32_t bits = 0; unsigned count = 0;
    for (size_t i = 0; i < length; ++i) {
        bits = (bits << 8) | data[i]; count += 8;
        while (count >= 6) { count -= 6; result += abc[(bits >> count) & 63]; }
        bits &= (1U << count) - 1U;
    }
    if (count) result += abc[(bits << (6 - count)) & 63];
    return result;
}
static std::string tokenFor(const char* json) {
    uint8_t sig[64]; unhex(sigHex, sig, sizeof(sig));
    return encode(reinterpret_cast<const uint8_t*>(json), strlen(json)) + "." + encode(sig, sizeof(sig));
}
static std::string token() {
    return tokenFor("{\"iss\":\"test-issuer\",\"aud\":\"snapdoor-live\",\"device_id\":\"SD-TEST\",\"boot_id\":\"BOOT-1\",\"scope\":\"live:view\",\"session_id\":\"S-1\",\"jti\":\"J-1\",\"nbf\":100,\"exp\":160,\"camera_view\":true}");
}
static LiveRuntimeFacts facts() { return {120, 1000, true, true, true, true, false}; }
struct HeapAllocator : ILiveBufferAllocator {
    bool fail = false; int allocs = 0, frees = 0;
    uint8_t* allocate(size_t n) override { if (fail) return nullptr; ++allocs; return new(std::nothrow) uint8_t[n]; }
    void release(uint8_t* p) override { ++frees; delete[] p; }
};
static void init(LiveTransportCore& core) {
    uint8_t key[65]; unhex(keyHex, key, sizeof(key));
    TEST_ASSERT_TRUE(core.configure("test-issuer", "SD-TEST", "BOOT-1", key));
}
static void frameReturn(void* context, void*) { ++*static_cast<int*>(context); }
static CameraFrame jpeg(int& returns) {
    static const uint8_t data[] = {0xff,0xd8,1,2,0xff,0xd9};
    return CameraFrame::adopt(data, sizeof(data), reinterpret_cast<void*>(1), &returns, frameReturn);
}

void test_decoder_and_real_signature() {
    const std::string signedToken = token();
    DecodedStreamCapability decoded;
    TEST_ASSERT_TRUE(StreamCapabilityCodec::decode(signedToken.c_str(), signedToken.size(), decoded));
    TEST_ASSERT_EQUAL_STRING("S-1", decoded.session_id);
    HeapAllocator allocator; LiveTransportCore core(allocator); init(core);
    TEST_ASSERT_EQUAL(LiveResult::Ok, core.capabilities(signedToken.c_str(), signedToken.size(), facts()));
    std::string bad = signedToken; bad.back() = bad.back() == 'A' ? 'B' : 'A';
    TEST_ASSERT_EQUAL(LiveResult::Unauthorized, core.capabilities(bad.c_str(), bad.size(), facts()));
}

void test_duplicate_capability_claim_rejected() {
    const std::string duplicate = tokenFor("{\"iss\":\"test-issuer\",\"aud\":\"snapdoor-live\",\"device_id\":\"SD-TEST\",\"boot_id\":\"BOOT-1\",\"scope\":\"live:view\",\"session_id\":\"S-1\",\"jti\":\"J-1\",\"nbf\":100,\"exp\":160,\"camera_view\":false,\"camera_view\":true}");
    DecodedStreamCapability decoded;
    TEST_ASSERT_FALSE(StreamCapabilityCodec::decode(duplicate.c_str(), duplicate.size(), decoded));
}

void test_decoder_rejects_escaped_duplicate_and_unknown_claim() {
    const std::string escaped = tokenFor("{\"iss\":\"test-issuer\",\"\\u0069ss\":\"evil\",\"aud\":\"snapdoor-live\",\"device_id\":\"SD-TEST\",\"boot_id\":\"BOOT-1\",\"scope\":\"live:view\",\"session_id\":\"S-1\",\"jti\":\"J-1\",\"nbf\":100,\"exp\":160,\"camera_view\":true}");
    const std::string extra = tokenFor("{\"iss\":\"test-issuer\",\"aud\":\"snapdoor-live\",\"device_id\":\"SD-TEST\",\"boot_id\":\"BOOT-1\",\"scope\":\"live:view\",\"session_id\":\"S-1\",\"jti\":\"J-1\",\"nbf\":100,\"exp\":160,\"camera_view\":true,\"admin\":true}");
    DecodedStreamCapability decoded;
    TEST_ASSERT_FALSE(StreamCapabilityCodec::decode(escaped.c_str(), escaped.size(), decoded));
    TEST_ASSERT_FALSE(StreamCapabilityCodec::decode(extra.c_str(), extra.size(), decoded));
}

void test_decoder_rejects_malformed_base64_and_wrong_types() {
    DecodedStreamCapability decoded;
    const std::string signedToken = token();
    std::string malformed = signedToken; malformed[0] = '+';
    TEST_ASSERT_FALSE(StreamCapabilityCodec::decode(malformed.c_str(), malformed.size(), decoded));
    malformed = signedToken; malformed.push_back('=');
    TEST_ASSERT_FALSE(StreamCapabilityCodec::decode(malformed.c_str(), malformed.size(), decoded));
    const std::string wrongType = tokenFor("{\"iss\":\"test-issuer\",\"aud\":\"snapdoor-live\",\"device_id\":\"SD-TEST\",\"boot_id\":\"BOOT-1\",\"scope\":\"live:view\",\"session_id\":\"S-1\",\"jti\":\"J-1\",\"nbf\":\"100\",\"exp\":160,\"camera_view\":true}");
    TEST_ASSERT_FALSE(StreamCapabilityCodec::decode(wrongType.c_str(), wrongType.size(), decoded));
}

void test_start_body_boundaries_and_duplicate_keys() {
    char id[48]{}, profile[16]{};
    const std::string valid = "{\"session_id\":\"S-1\",\"profile\":\"vga-jpeg\"}";
    TEST_ASSERT_TRUE(LiveRequestCodec::startBody(valid.c_str(), valid.size(), id, profile));
    TEST_ASSERT_EQUAL_STRING("S-1", id);
    TEST_ASSERT_EQUAL_STRING("vga-jpeg", profile);
    for (size_t length : {size_t(255), size_t(256)}) {
        const std::string padded = valid + std::string(length - valid.size(), ' ');
        TEST_ASSERT_TRUE(LiveRequestCodec::startBody(padded.c_str(), padded.size(), id, profile));
    }
    const std::string tooLong = valid + std::string(257 - valid.size(), ' ');
    TEST_ASSERT_FALSE(LiveRequestCodec::startBody(tooLong.c_str(), tooLong.size(), id, profile));
    const std::string duplicate = "{\"session_id\":\"S-1\",\"profile\":\"bad\",\"profile\":\"vga-jpeg\"}";
    TEST_ASSERT_FALSE(LiveRequestCodec::startBody(duplicate.c_str(), duplicate.size(), id, profile));
    const std::string escaped = "{\"session_id\":\"S-1\",\"\\u0070rofile\":\"bad\",\"profile\":\"vga-jpeg\"}";
    TEST_ASSERT_FALSE(LiveRequestCodec::startBody(escaped.c_str(), escaped.size(), id, profile));
}

void test_start_body_and_path_reject_bad_requests() {
    char id[48]{}, profile[16]{};
    const char* cases[] = {"", "{}", "{bad}", "{\"session_id\":\"S-1\"}",
        "{\"session_id\":\"S-1\",\"profile\":42}",
        "{\"session_id\":\"S-1\",\"profile\":\"vga-jpeg\",\"extra\":1}",
        "{\"session_id\":{\"nested\":1},\"profile\":\"vga-jpeg\"}"};
    for (const char* body : cases)
        TEST_ASSERT_FALSE(LiveRequestCodec::startBody(body, strlen(body), id, profile));
    TEST_ASSERT_TRUE(LiveRequestCodec::pathSession("/v1/live/sessions/S-1", false, id));
    TEST_ASSERT_EQUAL_STRING("S-1", id);
    TEST_ASSERT_TRUE(LiveRequestCodec::pathSession("/v1/live/sessions/S-1/mjpeg", true, id));
    TEST_ASSERT_FALSE(LiveRequestCodec::pathSession("/v1/live/sessions/S-1?token=leak", false, id));
    TEST_ASSERT_FALSE(LiveRequestCodec::pathSession("/v1/live/sessions/S-1/extra", false, id));
    TEST_ASSERT_FALSE(LiveRequestCodec::pathSession("/v1/live/sessions/S-1/mjpeg/extra", true, id));
}

void test_bearer_header_exact_scheme_and_limit() {
    char valid[] = "Bearer abc.def"; size_t length = 0;
    TEST_ASSERT_TRUE(LiveRequestCodec::bearer(valid, strlen(valid), sizeof(valid), length));
    TEST_ASSERT_EQUAL_STRING("abc.def", valid);
    TEST_ASSERT_EQUAL_INT(7, length);
    char wrong[] = "bearer abc.def";
    TEST_ASSERT_FALSE(LiveRequestCodec::bearer(wrong, strlen(wrong), sizeof(wrong), length));
    char empty[] = "Bearer ";
    TEST_ASSERT_FALSE(LiveRequestCodec::bearer(empty, strlen(empty), sizeof(empty), length));
    std::string longHeader = "Bearer " + std::string(cfg::LIVE_MAX_CAPABILITY_BYTES + 1, 'a');
    TEST_ASSERT_FALSE(LiveRequestCodec::bearer(&longHeader[0], longHeader.size(), longHeader.size() + 1, length));
}

void test_send_deadline_before_at_after_and_rollover() {
    char bytes[3] = {'a','b','c'}; uint32_t now = 100; int writes = 0;
    auto clock = [&] { return now; };
    auto allowed = [] { return true; };
    auto writer = [&](const char*, size_t) { ++writes; return true; };
    const uint32_t start = now - cfg::LIVE_FRAME_SEND_DEADLINE_MS;
    TEST_ASSERT_EQUAL(LiveSendResult::Deadline,
        LiveSendPolicy::send(bytes, sizeof(bytes), start, clock, allowed, writer));
    TEST_ASSERT_EQUAL_INT(0, writes);
    now = 0xfffffff0U; const uint32_t wrappedStart = now;
    now += cfg::LIVE_FRAME_SEND_DEADLINE_MS - 1;
    TEST_ASSERT_EQUAL(LiveSendResult::Ok,
        LiveSendPolicy::send(bytes, sizeof(bytes), wrappedStart, clock, allowed, writer));
    now += 2;
    TEST_ASSERT_EQUAL(LiveSendResult::Deadline,
        LiveSendPolicy::send(bytes, sizeof(bytes), wrappedStart, clock, allowed, writer));
}

void test_start_status_stop_replay_and_ownership() {
    HeapAllocator allocator; LiveTransportCore core(allocator); init(core);
    const std::string signedToken = token(); const auto now = facts();
    TEST_ASSERT_EQUAL(LiveResult::Created, core.start(signedToken.c_str(), signedToken.size(), "S-1", "vga-jpeg", now));
    TEST_ASSERT_EQUAL(LiveResult::Duplicate, core.start(signedToken.c_str(), signedToken.size(), "S-1", "vga-jpeg", now));
    LiveStatus status;
    TEST_ASSERT_EQUAL(LiveResult::Ok, core.status(signedToken.c_str(), signedToken.size(), "S-1", now, status));
    TEST_ASSERT_EQUAL(StreamState::Starting, status.state);
    uint32_t generation = 0;
    TEST_ASSERT_EQUAL(LiveResult::Ok, core.openViewer(signedToken.c_str(), signedToken.size(), "S-1", now, generation));
    TEST_ASSERT_EQUAL(LiveResult::Busy, core.openViewer(signedToken.c_str(), signedToken.size(), "S-1", now, generation));
    generation = core.snapshot().generation;
    int returns = 0;
    CameraFrame frame = jpeg(returns);
    TEST_ASSERT_EQUAL(LiveSlotResult::Ready, core.offer(frame, generation));
    TEST_ASSERT_EQUAL_INT(1, returns);
    LiveFrameView view;
    TEST_ASSERT_TRUE(core.take(generation, view));
    TEST_ASSERT_EQUAL_HEX8(0xd9, view.data[5]);
    TEST_ASSERT_EQUAL(LiveResult::Stopping, core.stop(signedToken.c_str(), signedToken.size(), "S-1", now));
    TEST_ASSERT_EQUAL_INT(0, allocator.frees); // sender still owns copy
    TEST_ASSERT_EQUAL_HEX8(0xd9, view.data[5]);
    core.releaseFrame(false);
    core.closeViewer();
    TEST_ASSERT_EQUAL_INT(1, allocator.frees);
    TEST_ASSERT_EQUAL(LiveResult::Duplicate, core.stop(signedToken.c_str(), signedToken.size(), "S-1", now));
    TEST_ASSERT_EQUAL(LiveResult::Expired, core.start(signedToken.c_str(), signedToken.size(), "S-1", "vga-jpeg", now));
}

void test_malformed_missing_auth_and_policy() {
    HeapAllocator allocator; LiveTransportCore core(allocator); init(core);
    const std::string signedToken = token(); auto now = facts();
    TEST_ASSERT_EQUAL(LiveResult::Unauthorized, core.start("", 0, "S-1", "vga-jpeg", now));
    TEST_ASSERT_EQUAL(LiveResult::Unauthorized, core.start("bad.token", 9, "S-1", "vga-jpeg", now));
    TEST_ASSERT_EQUAL(LiveResult::BadRequest, core.start(signedToken.c_str(), signedToken.size(), "OTHER", "vga-jpeg", now));
    now.armed = false;
    TEST_ASSERT_EQUAL(LiveResult::Forbidden, core.start(signedToken.c_str(), signedToken.size(), "S-1", "vga-jpeg", now));
    now = facts(); now.revocation_fresh = false;
    TEST_ASSERT_EQUAL(LiveResult::Unavailable, core.start(signedToken.c_str(), signedToken.size(), "S-1", "vga-jpeg", now));
    now = facts(); now.utc = 160;
    TEST_ASSERT_EQUAL(LiveResult::Expired, core.start(signedToken.c_str(), signedToken.size(), "S-1", "vga-jpeg", now));
    std::string huge(cfg::LIVE_MAX_CAPABILITY_BYTES + 1, 'A');
    TEST_ASSERT_EQUAL(LiveResult::Unauthorized, core.capabilities(huge.c_str(), huge.size(), facts()));
    TEST_ASSERT_EQUAL_INT(0, allocator.allocs);
}

void test_disconnect_wifi_and_allocation_failure() {
    HeapAllocator allocator; allocator.fail = true; LiveTransportCore core(allocator); init(core);
    const std::string signedToken = token(); auto now = facts();
    TEST_ASSERT_EQUAL(LiveResult::Unavailable, core.start(signedToken.c_str(), signedToken.size(), "S-1", "vga-jpeg", now));
    allocator.fail = false;
    TEST_ASSERT_EQUAL(LiveResult::Created, core.start(signedToken.c_str(), signedToken.size(), "S-1", "vga-jpeg", now));
    uint32_t g = 0;
    TEST_ASSERT_EQUAL(LiveResult::Ok, core.openViewer(signedToken.c_str(), signedToken.size(), "S-1", now, g));
    now.wifi_connected = false; now.ms = 1100;
    core.tick(now);
    TEST_ASSERT_FALSE(core.frameAllowed(g));
    core.closeViewer();
    TEST_ASSERT_EQUAL(StreamState::Disabled, core.snapshot().state);
    TEST_ASSERT_EQUAL_INT(1, allocator.frees);
}

void test_request_revocation_does_not_stop_other_session() {
    HeapAllocator allocator; LiveTransportCore core(allocator); init(core);
    const std::string signedToken = token(); auto now = facts();
    TEST_ASSERT_EQUAL(LiveResult::Created, core.start(signedToken.c_str(), signedToken.size(), "S-1", "vga-jpeg", now));
    now.revoked = true; // request token is revoked; session tick uses its own JTI proof
    TEST_ASSERT_EQUAL(LiveResult::Forbidden, core.capabilities(signedToken.c_str(), signedToken.size(), now));
    TEST_ASSERT_EQUAL(StreamState::Starting, core.snapshot().state);
    now = facts(); now.revoked = true;
    core.tick(now); // session's own JTI is revoked
    TEST_ASSERT_EQUAL(StreamState::Disabled, core.snapshot().state);
    TEST_ASSERT_EQUAL_INT(1, allocator.frees);
}

void test_priority_and_invalid_frame() {
    HeapAllocator allocator; LiveTransportCore core(allocator); init(core);
    const std::string signedToken = token(); auto now = facts();
    TEST_ASSERT_EQUAL(LiveResult::Created, core.start(signedToken.c_str(), signedToken.size(), "S-1", "vga-jpeg", now));
    uint32_t g = 0;
    TEST_ASSERT_EQUAL(LiveResult::Ok, core.openViewer(signedToken.c_str(), signedToken.size(), "S-1", now, g));
    core.pauseForPriority();
    TEST_ASSERT_FALSE(core.frameAllowed(g));
    int returns = 0;
    CameraFrame frame = jpeg(returns);
    TEST_ASSERT_EQUAL(LiveSlotResult::StaleGeneration, core.offer(frame, g));
    TEST_ASSERT_EQUAL_INT(1, returns);
    core.resumeAfterPriority(now);
    TEST_ASSERT_TRUE(core.frameAllowed(g));
    static const uint8_t invalid[] = {1, 2, 3, 4};
    CameraFrame bad = CameraFrame::adopt(invalid, sizeof(invalid), reinterpret_cast<void*>(1), &returns, frameReturn);
    TEST_ASSERT_EQUAL(LiveSlotResult::InvalidJpeg, core.offer(bad, g));
    TEST_ASSERT_EQUAL_INT(2, returns);
    core.closeViewer();
    TEST_ASSERT_EQUAL_INT(1, allocator.frees);
}

void test_disarm_and_monotonic_session_deadline() {
    HeapAllocator allocator; LiveTransportCore core(allocator); init(core);
    const std::string signedToken = token(); auto now = facts();
    TEST_ASSERT_EQUAL(LiveResult::Created, core.start(signedToken.c_str(), signedToken.size(), "S-1", "vga-jpeg", now));
    now.ms += cfg::LIVE_MAX_SESSION_MS;
    core.tick(now);
    TEST_ASSERT_EQUAL(StreamState::Idle, core.snapshot().state);
    TEST_ASSERT_EQUAL(StreamReason::Expired, core.snapshot().reason);
    TEST_ASSERT_EQUAL_INT(1, allocator.frees);
    now = facts(); now.armed = false;
    core.tick(now);
    TEST_ASSERT_EQUAL(StreamState::Disabled, core.snapshot().state);
}

void test_slot_busy_and_generation_cancel() {
    HeapAllocator allocator; LiveTransportCore core(allocator); init(core);
    const std::string signedToken = token(); auto now = facts();
    TEST_ASSERT_EQUAL(LiveResult::Created, core.start(signedToken.c_str(), signedToken.size(), "S-1", "vga-jpeg", now));
    uint32_t g = 0;
    TEST_ASSERT_EQUAL(LiveResult::Ok, core.openViewer(signedToken.c_str(), signedToken.size(), "S-1", now, g));
    int returns = 0;
    CameraFrame first = jpeg(returns);
    TEST_ASSERT_EQUAL(LiveSlotResult::Ready, core.offer(first, g));
    CameraFrame second = jpeg(returns);
    TEST_ASSERT_EQUAL(LiveSlotResult::StaleGeneration, core.offer(second, g));
    TEST_ASSERT_EQUAL_INT(2, returns);
    LiveFrameView view;
    TEST_ASSERT_TRUE(core.take(g, view));
    core.abort(StreamReason::Stopped);
    TEST_ASSERT_FALSE(core.frameAllowed(g));
    TEST_ASSERT_EQUAL_INT(0, allocator.frees);
    core.releaseFrame(false);
    TEST_ASSERT_EQUAL_INT(1, allocator.frees);
    core.closeViewer();
    TEST_ASSERT_EQUAL_INT(1, allocator.frees);
}

void test_send_policy_chunks_and_socket_failure_mock() {
    std::string body(cfg::LIVE_SEND_CHUNK_BYTES * 2 + 1, 'x');
    uint32_t now = 100; int writes = 0; size_t total = 0;
    auto clock = [&] { return now; };
    auto allowed = [] { return true; };
    auto write = [&](const char*, size_t n) { ++writes; total += n; return true; };
    TEST_ASSERT_EQUAL(LiveSendResult::Ok,
                      LiveSendPolicy::send(body.data(), body.size(), now, clock, allowed, write));
    TEST_ASSERT_EQUAL_INT(3, writes);
    TEST_ASSERT_EQUAL(body.size(), total);
    writes = 0;
    auto fail = [&](const char*, size_t) { return ++writes != 2; };
    TEST_ASSERT_EQUAL(LiveSendResult::SocketError,
                      LiveSendPolicy::send(body.data(), body.size(), now, clock, allowed, fail));
    TEST_ASSERT_EQUAL_INT(2, writes);
}

void test_send_policy_deadline_and_cancel_mock() {
    std::string body(cfg::LIVE_SEND_CHUNK_BYTES + 1, 'x');
    uint32_t now = 0xfffffff0U; const uint32_t start = now;
    int writes = 0;
    auto clock = [&] { return now; };
    auto allowed = [] { return true; };
    auto slow = [&](const char*, size_t) {
        ++writes; now += cfg::LIVE_FRAME_SEND_DEADLINE_MS;
        return true;
    };
    TEST_ASSERT_EQUAL(LiveSendResult::Deadline,
                      LiveSendPolicy::send(body.data(), body.size(), start, clock, allowed, slow));
    TEST_ASSERT_EQUAL_INT(1, writes);
    now = start; writes = 0;
    auto canceled = [] { return false; };
    TEST_ASSERT_EQUAL(LiveSendResult::Canceled,
                      LiveSendPolicy::send(body.data(), body.size(), start, clock, canceled, slow));
    TEST_ASSERT_EQUAL_INT(0, writes);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_decoder_and_real_signature);
    RUN_TEST(test_duplicate_capability_claim_rejected);
    RUN_TEST(test_decoder_rejects_escaped_duplicate_and_unknown_claim);
    RUN_TEST(test_decoder_rejects_malformed_base64_and_wrong_types);
    RUN_TEST(test_start_body_boundaries_and_duplicate_keys);
    RUN_TEST(test_start_body_and_path_reject_bad_requests);
    RUN_TEST(test_bearer_header_exact_scheme_and_limit);
    RUN_TEST(test_send_deadline_before_at_after_and_rollover);
    RUN_TEST(test_start_status_stop_replay_and_ownership);
    RUN_TEST(test_malformed_missing_auth_and_policy);
    RUN_TEST(test_disconnect_wifi_and_allocation_failure);
    RUN_TEST(test_request_revocation_does_not_stop_other_session);
    RUN_TEST(test_priority_and_invalid_frame);
    RUN_TEST(test_disarm_and_monotonic_session_deadline);
    RUN_TEST(test_slot_busy_and_generation_cancel);
    RUN_TEST(test_send_policy_chunks_and_socket_failure_mock);
    RUN_TEST(test_send_policy_deadline_and_cancel_mock);
    return UNITY_END();
}
