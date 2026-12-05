#include <unity.h>
#include <string>
#include <string.h>
#include "network/NetworkPolicy.h"
#include "network/HttpsTransport.h"
#include "services/EventPipeline.h"
#include "config.h"

using namespace snapdoor;

static void test_wifi_unconfigured_and_connect() {
    WifiStateMachine state;
    state.configure(false, 100);
    TEST_ASSERT_EQUAL(WifiPhase::Unconfigured, state.phase());
    TEST_ASSERT_FALSE(state.step(100, false, 0));
    state.configure(true, 100);
    TEST_ASSERT_TRUE(state.step(100, false, 0));
    TEST_ASSERT_EQUAL(WifiPhase::Connecting, state.phase());
    TEST_ASSERT_FALSE(state.step(101, true, 0));
    TEST_ASSERT_EQUAL(WifiPhase::Connected, state.phase());
    TEST_ASSERT_EQUAL_UINT32(1, state.counters().attempts);
}

static void test_wifi_timeout_backoff_jitter_and_reconnect() {
    WifiStateMachine state; state.configure(true, 0);
    TEST_ASSERT_TRUE(state.step(0, false, 0));
    TEST_ASSERT_FALSE(state.step(cfg::WIFI_CONNECT_TIMEOUT_MS - 1, false, 0));
    TEST_ASSERT_EQUAL(WifiPhase::Connecting, state.phase());
    TEST_ASSERT_FALSE(state.step(cfg::WIFI_CONNECT_TIMEOUT_MS, false, 100));
    TEST_ASSERT_EQUAL(WifiPhase::WaitingRetry, state.phase());
    TEST_ASSERT_TRUE(state.retryDelayMs() >= cfg::RETRY_INITIAL_DELAY_MS);
    TEST_ASSERT_TRUE(state.retryDelayMs() <= cfg::RETRY_INITIAL_DELAY_MS * 5 / 4);
    const uint32_t due = cfg::WIFI_CONNECT_TIMEOUT_MS + state.retryDelayMs();
    TEST_ASSERT_FALSE(state.step(due - 1, false, 0));
    TEST_ASSERT_TRUE(state.step(due, false, 0));
    TEST_ASSERT_EQUAL_UINT32(2, state.counters().attempts);
    TEST_ASSERT_EQUAL_UINT32(1, state.counters().timeouts);
    TEST_ASSERT_FALSE(state.step(due + 1, true, 0));
    TEST_ASSERT_EQUAL(WifiPhase::Connected, state.phase());
    TEST_ASSERT_FALSE(state.step(due + 2, false, 0));
    TEST_ASSERT_EQUAL(WifiPhase::Lost, state.phase());
    TEST_ASSERT_FALSE(state.step(due + 3, false, 0));
    TEST_ASSERT_EQUAL(WifiPhase::WaitingRetry, state.phase());
    TEST_ASSERT_EQUAL_UINT32(1, state.counters().losses);
}

static void test_wifi_rollover_and_backoff_cap() {
    WifiStateMachine state; const uint32_t start = UINT32_MAX - 100;
    state.configure(true, start);
    TEST_ASSERT_TRUE(state.step(start, false, 0));
    TEST_ASSERT_FALSE(state.step(start + cfg::WIFI_CONNECT_TIMEOUT_MS, false, UINT32_MAX));
    TEST_ASSERT_TRUE(state.retryDelayMs() <= cfg::RETRY_MAX_DELAY_MS);
    TEST_ASSERT_TRUE(state.step(start + cfg::WIFI_CONNECT_TIMEOUT_MS + state.retryDelayMs(), false, 0));
}

static void test_ntp_validity_holdover_rollback_and_wrap() {
    TimeStateMachine clock;
    TEST_ASSERT_FALSE(clock.estimate(0).valid);
    TEST_ASSERT_FALSE(clock.onNtpSync(1234, 0));
    const uint32_t start = UINT32_MAX - 2000;
    TEST_ASSERT_TRUE(clock.onNtpSync(cfg::NTP_MIN_EPOCH_UTC + 100, start));
    TEST_ASSERT_EQUAL_INT64(cfg::NTP_MIN_EPOCH_UTC + 103, clock.estimate(start + 3000).epoch_seconds);
    TEST_ASSERT_TRUE(clock.onNtpSync(cfg::NTP_MIN_EPOCH_UTC + 90, start + 3000));
    TEST_ASSERT_EQUAL_UINT32(1, clock.rollbacks());
    TEST_ASSERT_TRUE(clock.estimate(start + 3001).valid);
    TEST_ASSERT_FALSE(clock.estimate(start + 3000 + cfg::NTP_HOLDOVER_MS + 1).valid);
    TEST_ASSERT_TRUE(clock.needsResync(start + 3000 + cfg::NTP_RESYNC_INTERVAL_MS));
    clock.expire(start + 3000 + cfg::NTP_HOLDOVER_MS + 1);
    TEST_ASSERT_FALSE(clock.estimate(start + 3001).valid); // cannot revalidate after millis wrap
}

struct FakeWire : IHttpWire {
    std::string incoming, sent;
    size_t offset=0, maxWrite=1024;
    uint32_t clock=0, tickPerByte=0;
    HttpError openResult=HttpError::None;
    bool timeoutRead=false;
    int closes=0, opens=0;
    uint32_t nowMs() const override { return clock; }
    HttpError open(const char*, const char*, uint32_t) override { ++opens; return openResult; }
    size_t write(const uint8_t* data, size_t len) override {
        const size_t n = len < maxWrite ? len : maxWrite;
        sent.append(reinterpret_cast<const char*>(data), n);
        return n;
    }
    WireRead readByte(uint8_t& out, uint32_t timeoutMs) override {
        if (timeoutRead) { clock += timeoutMs; return WireRead::Timeout; }
        if (offset == incoming.size()) return WireRead::Closed;
        clock += tickPerByte;
        out = static_cast<uint8_t>(incoming[offset++]);
        return WireRead::Byte;
    }
    void close() override { ++closes; }
};

static const char* ca = "-----BEGIN CERTIFICATE-----\nFAKE\n-----END CERTIFICATE-----";
static HttpRequest request() {
    HttpRequest r; r.host="primary.example.org"; r.path="/api/events/id";
    r.root_ca=ca; r.bearer_token="device-token"; return r;
}

static void test_https_json_wire_contract_and_ack_boundary() {
    FakeWire wire;
    wire.incoming = "HTTP/1.1 200 OK\r\nContent-Length: 11\r\n\r\n{\"ok\":true}";
    HttpsTransport transport(wire); char out[64]{};
    const HttpResult r = transport.request(request(), out, sizeof(out), true, true);
    TEST_ASSERT_EQUAL(HttpError::AckUnverified, r.error);
    TEST_ASSERT_EQUAL(200, r.status);
    TEST_ASSERT_EQUAL_STRING("{\"ok\":true}", out);
    TEST_ASSERT_TRUE(wire.sent.find("Authorization: Bearer device-token") != std::string::npos);
    TEST_ASSERT_TRUE(wire.sent.find("Connection: close") != std::string::npos);
    TEST_ASSERT_EQUAL(1, wire.closes);
}

static void test_https_binary_upload_partial_write_and_close() {
    FakeWire wire; wire.maxWrite=3;
    wire.incoming="HTTP/1.1 201 Created\r\nContent-Length: 2\r\n\r\n{}";
    static const uint8_t jpeg[]={0xFF,0xD8,0x00,0xFF,0xD9};
    HttpRequest req=request(); req.method=HttpMethod::Put; req.body_type=BodyType::Jpeg;
    req.body=jpeg; req.body_length=sizeof(jpeg);
    HttpsTransport transport(wire); char out[16]{};
    TEST_ASSERT_EQUAL(HttpError::AckUnverified, transport.request(req,out,sizeof(out),true,true).error);
    TEST_ASSERT_TRUE(wire.sent.find("Content-Type: image/jpeg") != std::string::npos);
    TEST_ASSERT_TRUE(wire.sent.find(std::string(reinterpret_cast<const char*>(jpeg),sizeof(jpeg))) != std::string::npos);
    TEST_ASSERT_EQUAL(1, wire.closes);
}

static void test_https_json_post_and_partial_write_failure() {
    FakeWire wire;
    wire.incoming="HTTP/1.1 202 Accepted\r\nContent-Length: 2\r\n\r\n{}";
    static const uint8_t body[]={'{','"','x','"',':','1','}'};
    HttpRequest req=request(); req.method=HttpMethod::Post;
    req.body_type=BodyType::Json; req.body=body; req.body_length=sizeof(body);
    HttpsTransport transport(wire); char out[16]{};
    TEST_ASSERT_EQUAL(HttpError::AckUnverified,transport.request(req,out,sizeof(out),true,true).error);
    TEST_ASSERT_TRUE(wire.sent.find("Content-Type: application/json") != std::string::npos);
    TEST_ASSERT_TRUE(wire.sent.find(std::string(reinterpret_cast<const char*>(body),sizeof(body))) != std::string::npos);
    wire.maxWrite=0;
    TEST_ASSERT_EQUAL(HttpError::PartialWrite,transport.request(req,out,sizeof(out),true,true).error);
    TEST_ASSERT_EQUAL(2,wire.closes);
}

static void test_https_guards_no_network_attempt() {
    FakeWire wire; HttpsTransport transport(wire); char out[16]{};
    HttpRequest req=request();
    TEST_ASSERT_EQUAL(HttpError::WifiUnavailable, transport.request(req,out,sizeof(out),false,true).error);
    TEST_ASSERT_EQUAL(HttpError::TimeInvalid, transport.request(req,out,sizeof(out),true,false).error);
    req.root_ca="";
    TEST_ASSERT_EQUAL(HttpError::MissingTrustAnchor, transport.request(req,out,sizeof(out),true,true).error);
    req.root_ca=ca; req.path="/x\r\nHost: evil.test";
    TEST_ASSERT_EQUAL(HttpError::InvalidEndpoint, transport.request(req,out,sizeof(out),true,true).error);
    req.path="/x"; req.bearer_token="abc\r\nInjected: yes";
    TEST_ASSERT_EQUAL(HttpError::InvalidEndpoint, transport.request(req,out,sizeof(out),true,true).error);
    req.bearer_token="REPLACE_WITH_PER_DEVICE_TOKEN";
    TEST_ASSERT_EQUAL(HttpError::InvalidEndpoint, transport.request(req,out,sizeof(out),true,true).error);
    req.bearer_token="real-token"; req.host="primary.example.invalid";
    TEST_ASSERT_EQUAL(HttpError::InvalidEndpoint, transport.request(req,out,sizeof(out),true,true).error);
    TEST_ASSERT_EQUAL(0, wire.opens);
}

static void test_https_dns_tls_and_timeout_close() {
    FakeWire wire; HttpsTransport transport(wire); char out[16]{};
    wire.openResult=HttpError::DnsFailure;
    TEST_ASSERT_EQUAL(HttpError::DnsFailure, transport.request(request(),out,sizeof(out),true,true).error);
    TEST_ASSERT_EQUAL(1, wire.closes);
    wire.openResult=HttpError::InvalidCertificate;
    TEST_ASSERT_EQUAL(HttpError::InvalidCertificate, transport.request(request(),out,sizeof(out),true,true).error);
    wire.openResult=HttpError::None; wire.timeoutRead=true;
    TEST_ASSERT_EQUAL(HttpError::ReadTimeout, transport.request(request(),out,sizeof(out),true,true).error);
    TEST_ASSERT_EQUAL(3, wire.closes);
}

static void test_https_total_budget_and_interrupted_body() {
    FakeWire wire; HttpsTransport transport(wire); char out[32]{};
    wire.incoming="HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\n{}";
    wire.tickPerByte=600;
    TEST_ASSERT_EQUAL(HttpError::ReadTimeout,transport.request(request(),out,sizeof(out),true,true).error);
    wire.clock=0; wire.tickPerByte=0; wire.offset=0;
    wire.incoming="HTTP/1.1 200 OK\r\nContent-Length: 20\r\n\r\n{}";
    TEST_ASSERT_EQUAL(HttpError::Interrupted,transport.request(request(),out,sizeof(out),true,true).error);
    TEST_ASSERT_EQUAL(2,wire.closes);
}

static void test_https_status_retry_after_and_redirect() {
    FakeWire wire; HttpsTransport transport(wire); char out[32]{};
    wire.incoming="HTTP/1.1 429 Too Many Requests\r\nRetry-After: 12\r\nContent-Length: 0\r\n\r\n";
    HttpResult r=transport.request(request(),out,sizeof(out),true,true);
    TEST_ASSERT_EQUAL(HttpError::RateLimited,r.error);
    TEST_ASSERT_EQUAL_UINT32(12,r.retry_after_sec);
    TEST_ASSERT_EQUAL(RetryClass::Transient,retryClass(r.error));
    wire.incoming="HTTP/1.1 302 Found\r\nLocation: https://evil.test\r\nContent-Length: 0\r\n\r\n"; wire.offset=0;
    r=transport.request(request(),out,sizeof(out),true,true);
    TEST_ASSERT_EQUAL(HttpError::OtherHttpError,r.error);
    TEST_ASSERT_EQUAL(2,wire.opens); // no redirect follow
}

static void test_https_oversize_malformed_chunked_and_auth() {
    FakeWire wire; HttpsTransport transport(wire); char out[24]{};
    wire.incoming="HTTP/1.1 200 OK\r\nContent-Length: 100\r\n\r\n";
    TEST_ASSERT_EQUAL(HttpError::ResponseTooLarge,transport.request(request(),out,sizeof(out),true,true).error);
    wire.incoming="HTTP/1.1 200 OK\r\nContent-Length: 3\r\n\r\nBAD"; wire.offset=0;
    TEST_ASSERT_EQUAL(HttpError::InvalidResponse,transport.request(request(),out,sizeof(out),true,true).error);
    wire.incoming="HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n2\r\n{}\r\n0\r\n\r\n"; wire.offset=0;
    TEST_ASSERT_EQUAL(HttpError::AckUnverified,transport.request(request(),out,sizeof(out),true,true).error);
    wire.incoming="HTTP/1.1 401 Unauthorized\r\nContent-Length: 3\r\n\r\nBAD"; wire.offset=0;
    TEST_ASSERT_EQUAL(HttpError::Unauthorized,transport.request(request(),out,sizeof(out),true,true).error);
    TEST_ASSERT_EQUAL(RetryClass::Authentication,retryClass(HttpError::Unauthorized));
}

static void test_http_classification_and_retry_after_limits() {
    TEST_ASSERT_EQUAL(HttpError::Forbidden,classifyStatus(403));
    TEST_ASSERT_EQUAL(HttpError::Conflict,classifyStatus(409));
    TEST_ASSERT_EQUAL(HttpError::PayloadTooLarge,classifyStatus(413));
    TEST_ASSERT_EQUAL(HttpError::ServerError,classifyStatus(503));
    TEST_ASSERT_EQUAL(RetryClass::Business,retryClass(HttpError::BadRequest));
    TEST_ASSERT_EQUAL(RetryClass::Configuration,retryClass(HttpError::HostnameMismatch));
    TEST_ASSERT_EQUAL_UINT32(0,parseRetryAfterSeconds("120"));
    TEST_ASSERT_EQUAL_UINT32(0,parseRetryAfterSeconds("Wed, 01 Jan"));
}

struct EpochStore : IEpochStore {
    bool advance(uint64_t& epoch) override { epoch=7; return true; }
};
struct EventQueue : IEventQueue {
    EventRecord copy{};
    PushResult push(const EventRecord& event) override { copy=event; return PushResult::Accepted; }
};
static void test_event_timestamp_snapshot_does_not_rewrite_history() {
    EpochStore store; EventIdGenerator ids(store); EventQueue queue;
    TEST_ASSERT_TRUE(ids.begin("SD-1"));
    EventManager manager(ids, queue); manager.begin(DoorState::Closed);
    ConfigSnapshot config{ArmMode::Armed,false,30,false,1};
    EventTime invalid;
    auto first=manager.transition(DoorTransition::Opened,config,defaultPolicySettings(),1,2,invalid);
    TEST_ASSERT_EQUAL(DispatchResult::Accepted,first.result);
    TEST_ASSERT_FALSE(queue.copy.time_valid);
    TEST_ASSERT_EQUAL_STRING("",queue.copy.timestamp_utc);
    manager.transition(DoorTransition::Closed,config,defaultPolicySettings(),3,4);
    EventTime valid; valid.valid=true;
    strcpy(valid.utc,"2026-12-03T12:00:00Z");
    auto second=manager.transition(DoorTransition::Opened,config,defaultPolicySettings(),5,6,valid);
    TEST_ASSERT_EQUAL(DispatchResult::Accepted,second.result);
    TEST_ASSERT_TRUE(queue.copy.time_valid);
    TEST_ASSERT_EQUAL_STRING("2026-12-03T12:00:00Z",queue.copy.timestamp_utc);
    TEST_ASSERT_FALSE(first.event.time_valid);
    TEST_ASSERT_NOT_EQUAL(0,strcmp(first.event.event_id,second.event.event_id));
}

int main(int,char**) {
    UNITY_BEGIN();
    RUN_TEST(test_wifi_unconfigured_and_connect);
    RUN_TEST(test_wifi_timeout_backoff_jitter_and_reconnect);
    RUN_TEST(test_wifi_rollover_and_backoff_cap);
    RUN_TEST(test_ntp_validity_holdover_rollback_and_wrap);
    RUN_TEST(test_https_json_wire_contract_and_ack_boundary);
    RUN_TEST(test_https_binary_upload_partial_write_and_close);
    RUN_TEST(test_https_json_post_and_partial_write_failure);
    RUN_TEST(test_https_guards_no_network_attempt);
    RUN_TEST(test_https_dns_tls_and_timeout_close);
    RUN_TEST(test_https_total_budget_and_interrupted_body);
    RUN_TEST(test_https_status_retry_after_and_redirect);
    RUN_TEST(test_https_oversize_malformed_chunked_and_auth);
    RUN_TEST(test_http_classification_and_retry_after_limits);
    RUN_TEST(test_event_timestamp_snapshot_does_not_rewrite_history);
    return UNITY_END();
}
