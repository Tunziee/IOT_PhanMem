#include <unity.h>
#include <ArduinoJson.h>
#include <string.h>
#include <string>
#include <vector>
#include "services/RemoteControl.h"
#include "services/EventPipeline.h"
#include "config.h"

using namespace snapdoor;
static const char* commandJson =
    "{\"command_id\":\"CMD-1\",\"device_id\":\"SD001\",\"type\":\"TEST_BUZZER\","
    "\"issued_at\":\"2026-12-04T10:00:00Z\",\"expires_at\":\"2026-12-04T10:01:00Z\"}";
static const char* nowUtc = "2026-12-04T10:00:10Z";

struct MemoryLedger : ICommandLedger {
    CommandEntry entries[2]{};
    int count = 0, writes = 0;
    bool fail = false;
    LedgerRead find(const char* id, CommandEntry& out) override {
        if (fail) return LedgerRead::Error;
        for (int i=0;i<count;++i)
            if (!strcmp(entries[i].command_id,id)) { out=entries[i]; return LedgerRead::Found; }
        return LedgerRead::Missing;
    }
    bool save(const CommandEntry& entry) override {
        if (fail) return false;
        for (int i=0;i<count;++i)
            if (!strcmp(entries[i].command_id,entry.command_id)) {
                entries[i]=entry; ++writes; return true;
            }
        if (count==2) return false;
        entries[count++]=entry; ++writes; return true;
    }
    bool full() const override { return count==2; }
};

struct FakeHttp : IHttpTransport {
    struct Reply { HttpError error; int status; std::string body; };
    std::vector<Reply> replies;
    size_t index=0;
    std::string path, body;
    HttpResult request(const HttpRequest& req,char* response,size_t capacity,bool,bool) override {
        TEST_ASSERT_TRUE(index<replies.size());
        path=req.path;
        body.assign(req.body ? reinterpret_cast<const char*>(req.body) : "",req.body_length);
        const Reply& r=replies[index++];
        TEST_ASSERT_TRUE(r.body.size()<capacity);
        memcpy(response,r.body.c_str(),r.body.size()+1);
        HttpResult out; out.error=r.error; out.status=r.status;
        out.response_length=r.body.size(); return out;
    }
};

void setUp() {}
void tearDown() {}

static RemoteCommand parsed() {
    RemoteCommand command{};
    TEST_ASSERT_TRUE(CommandManager::parse(commandJson,command));
    return command;
}

static CloudEndpoint endpoint() {
    return {"primary.example.org","-----BEGIN CERTIFICATE-----\nTEST\n-----END CERTIFICATE-----",
            "device-token","SD001"};
}

static CommandDeadline acceptedDeadline(uint32_t acceptedMs = 1000) {
    RemoteCommand command = parsed();
    CommandDeadline deadline{};
    TEST_ASSERT_TRUE(CommandManager::makeDeadline(command, nowUtc, acceptedMs, deadline));
    return deadline;
}

static ExecutionDecision attempt(const CommandDeadline& deadline, const char* utc,
                                 uint32_t ms, bool policy, int& sideEffects) {
    const ExecutionDecision decision = CommandManager::checkExecution(
        deadline, "CMD-1", "SD001", utc, ms, policy);
    if (decision == ExecutionDecision::Allowed) ++sideEffects;
    return decision;
}

void test_deadline_rechecked_at_buzzer_and_capture_boundaries() {
    const CommandDeadline deadline = acceptedDeadline();
    int buzzerStarts = 0, cameraCaptures = 0;
    TEST_ASSERT_EQUAL(ExecutionDecision::Allowed,
        attempt(deadline, "2026-12-04T10:00:11Z", 2000, true, buzzerStarts));
    TEST_ASSERT_EQUAL(1, buzzerStarts);
    // The same production guard is called by control and capture worker.
    TEST_ASSERT_EQUAL(ExecutionDecision::Expired,
        attempt(deadline, "2026-12-04T10:00:59Z", 50000, true, buzzerStarts));
    TEST_ASSERT_EQUAL(ExecutionDecision::Expired,
        attempt(deadline, "2026-12-04T10:01:00Z", 49000, true, cameraCaptures));
    TEST_ASSERT_EQUAL(1, buzzerStarts);
    TEST_ASSERT_EQUAL(0, cameraCaptures);
}

void test_deadline_rejects_untrusted_rollback_and_policy_without_side_effect() {
    const CommandDeadline deadline = acceptedDeadline();
    int sideEffects = 0;
    TEST_ASSERT_EQUAL(ExecutionDecision::ClockInvalid,
        attempt(deadline, nullptr, 2000, true, sideEffects));
    TEST_ASSERT_EQUAL(ExecutionDecision::ClockInvalid,
        attempt(deadline, "2026-12-04T10:00:09Z", 2000, true, sideEffects));
    TEST_ASSERT_EQUAL(ExecutionDecision::PolicyBlocked,
        attempt(deadline, "2026-12-04T10:00:11Z", 2000, false, sideEffects));
    TEST_ASSERT_EQUAL(0, sideEffects);
    TEST_ASSERT_EQUAL_STRING("CLOCK_INVALID", CommandManager::executionError(ExecutionDecision::ClockInvalid));
}

void test_deadline_monotonic_rollover_and_identity() {
    const CommandDeadline deadline = acceptedDeadline(0xfffffff0UL);
    int sideEffects = 0;
    TEST_ASSERT_EQUAL(ExecutionDecision::Allowed,
        attempt(deadline, "2026-12-04T10:00:20Z", uint32_t(0xfffffff0UL + 30000UL), true, sideEffects));
    TEST_ASSERT_EQUAL(ExecutionDecision::Expired,
        attempt(deadline, "2026-12-04T10:00:59Z", uint32_t(0xfffffff0UL + 49000UL), true, sideEffects));
    TEST_ASSERT_EQUAL(1, sideEffects);
    TEST_ASSERT_EQUAL(ExecutionDecision::WrongDevice,
        CommandManager::checkExecution(deadline, "CMD-1", "OTHER",
            "2026-12-04T10:00:20Z", 1000, true));
    TEST_ASSERT_EQUAL(ExecutionDecision::Invalid,
        CommandManager::checkExecution(deadline, "WRONG-ID", "SD001",
            "2026-12-04T10:00:20Z", 1000, true));
}

void test_command_schema_and_type_are_strict() {
    RemoteCommand command=parsed();
    TEST_ASSERT_EQUAL(CommandType::TestBuzzer,command.type);
    const char* capture =
        "{\"command_id\":\"CMD-2\",\"device_id\":\"SD001\",\"type\":\"TEST_CAPTURE\","
        "\"issued_at\":\"2026-12-04T10:00:00Z\",\"expires_at\":\"2026-12-04T10:01:00Z\"}";
    TEST_ASSERT_TRUE(CommandManager::parse(capture,command));
    TEST_ASSERT_EQUAL(CommandType::TestCapture,command.type);
    const char* shell =
        "{\"command_id\":\"CMD-2\",\"device_id\":\"SD001\",\"type\":\"SHELL\","
        "\"issued_at\":\"2026-12-04T10:00:00Z\",\"expires_at\":\"2026-12-04T10:01:00Z\"}";
    TEST_ASSERT_FALSE(CommandManager::parse(shell,command));
    const char* extra =
        "{\"command_id\":\"CMD-2\",\"device_id\":\"SD001\",\"type\":\"TEST_CAPTURE\","
        "\"issued_at\":\"2026-12-04T10:00:00Z\",\"expires_at\":\"2026-12-04T10:01:00Z\","
        "\"shell\":\"x\"}";
    TEST_ASSERT_FALSE(CommandManager::parse(extra,command));
}

void test_fractional_utc_and_payload_boundaries() {
    RemoteCommand command{};
    const char* fractional =
        "{\"command_id\":\"CMD-3\",\"device_id\":\"SD001\",\"type\":\"TEST_CAPTURE\","
        "\"issued_at\":\"2026-12-04T10:00:00.123456Z\","
        "\"expires_at\":\"2026-12-04T10:01:00.123456Z\",\"payload\":{}}";
    TEST_ASSERT_TRUE(CommandManager::parse(fractional,command));
    MemoryLedger ledger; CommandManager manager(ledger); CommandEntry entry{};
    TEST_ASSERT_EQUAL(CommandDecision::Accepted,
                      manager.accept(command,"SD001","2026-12-04T10:00:10Z",entry));
    const char* extraPayload =
        "{\"command_id\":\"CMD-3\",\"device_id\":\"SD001\",\"type\":\"TEST_CAPTURE\","
        "\"issued_at\":\"2026-12-04T10:00:00Z\","
        "\"expires_at\":\"2026-12-04T10:01:00Z\",\"payload\":{\"duration\":60}}";
    TEST_ASSERT_FALSE(CommandManager::parse(extraPayload,command));
    const char* invalidDate =
        "{\"command_id\":\"CMD-3\",\"device_id\":\"SD001\",\"type\":\"TEST_CAPTURE\","
        "\"issued_at\":\"2026-02-30T10:00:00Z\","
        "\"expires_at\":\"2026-02-30T10:01:00Z\"}";
    TEST_ASSERT_FALSE(CommandManager::parse(invalidDate,command));
}

void test_expiry_wrong_device_and_untrusted_clock() {
    MemoryLedger ledger; CommandManager manager(ledger); CommandEntry entry{};
    RemoteCommand command=parsed();
    TEST_ASSERT_EQUAL(CommandDecision::WrongDevice,
                      manager.accept(command,"SD002",nowUtc,entry));
    TEST_ASSERT_EQUAL(CommandDecision::ClockInvalid,
                      manager.accept(command,"SD001",nullptr,entry));
    TEST_ASSERT_EQUAL(CommandDecision::Expired,
                      manager.accept(command,"SD001","2026-12-04T10:01:00Z",entry));
    TEST_ASSERT_EQUAL(CommandDecision::Expired,
                      manager.accept(command,"SD001","2026-12-04T09:59:59Z",entry));
    TEST_ASSERT_EQUAL(0,ledger.writes);
}

void test_durable_marker_precedes_execution_and_duplicate() {
    MemoryLedger ledger; CommandManager manager(ledger); CommandEntry entry{};
    RemoteCommand command=parsed();
    TEST_ASSERT_EQUAL(CommandDecision::Accepted,
                      manager.accept(command,"SD001",nowUtc,entry));
    TEST_ASSERT_EQUAL(1,ledger.writes);
    TEST_ASSERT_EQUAL(CommandStage::InProgress,ledger.entries[0].stage);
    CommandEntry duplicate{};
    TEST_ASSERT_EQUAL(CommandDecision::Duplicate,
                      manager.accept(command,"SD001",nowUtc,duplicate));
    TEST_ASSERT_EQUAL(1,ledger.writes);
    command.fingerprint ^= 1;
    TEST_ASSERT_EQUAL(CommandDecision::Conflict,
                      manager.accept(command,"SD001",nowUtc,duplicate));
}

void test_reboot_in_progress_never_reexecutes() {
    MemoryLedger ledger; CommandManager manager(ledger); CommandEntry entry{};
    RemoteCommand command=parsed();
    TEST_ASSERT_EQUAL(CommandDecision::Accepted,
                      manager.accept(command,"SD001",nowUtc,entry));
    CommandManager afterReboot(ledger);
    CommandEntry recovered{};
    TEST_ASSERT_EQUAL(CommandDecision::Duplicate,
                      afterReboot.accept(command,"SD001",nowUtc,recovered));
    TEST_ASSERT_TRUE(afterReboot.recover(recovered));
    TEST_ASSERT_EQUAL(CommandStage::Unverified,recovered.stage);
    TEST_ASSERT_EQUAL(CommandOutcome::Failed,recovered.outcome);
    TEST_ASSERT_EQUAL_STRING("UNVERIFIED_REBOOT",recovered.error_code);
    TEST_ASSERT_TRUE(afterReboot.markAcked(recovered));
    TEST_ASSERT_EQUAL(CommandStage::Acked,recovered.stage);
}

void test_ledger_failure_blocks_side_effect() {
    MemoryLedger ledger; ledger.fail=true; CommandManager manager(ledger);
    CommandEntry entry{};
    TEST_ASSERT_EQUAL(CommandDecision::LedgerError,
                      manager.accept(parsed(),"SD001",nowUtc,entry));
    TEST_ASSERT_EQUAL(0,ledger.writes);
}

void test_full_ledger_blocks_new_id_without_eviction() {
    MemoryLedger ledger; CommandManager manager(ledger);
    RemoteCommand one=parsed(); CommandEntry entry{};
    TEST_ASSERT_EQUAL(CommandDecision::Accepted,
                      manager.accept(one,"SD001",nowUtc,entry));
    RemoteCommand two=one;
    strcpy(two.command_id,"CMD-2"); two.fingerprint ^= 2;
    TEST_ASSERT_EQUAL(CommandDecision::Accepted,
                      manager.accept(two,"SD001",nowUtc,entry));
    RemoteCommand three=one;
    strcpy(three.command_id,"CMD-3"); three.fingerprint ^= 3;
    TEST_ASSERT_EQUAL(CommandDecision::LedgerFull,
                      manager.accept(three,"SD001",nowUtc,entry));
    TEST_ASSERT_EQUAL(2,ledger.count);
}

void test_finish_then_ack_persists_result() {
    MemoryLedger ledger; CommandManager manager(ledger); CommandEntry entry{};
    TEST_ASSERT_EQUAL(CommandDecision::Accepted,
                      manager.accept(parsed(),"SD001",nowUtc,entry));
    TEST_ASSERT_TRUE(manager.finish(entry,CommandOutcome::Failed,"GPIO12_UNVERIFIED"));
    TEST_ASSERT_EQUAL(CommandStage::Finished,ledger.entries[0].stage);
    TEST_ASSERT_TRUE(manager.markAcked(entry));
    TEST_ASSERT_EQUAL(CommandStage::Acked,ledger.entries[0].stage);
    TEST_ASSERT_EQUAL(3,ledger.writes);
}

void test_heartbeat_never_invents_hardware_health() {
    HeartbeatSnapshot snapshot{};
    strcpy(snapshot.device_id,"SD001");
    strcpy(snapshot.boot_id,"B-0000000000000001");
    snapshot.door=DoorState::Open;
    snapshot.applied={ArmMode::Armed,true,30,true,7};
    snapshot.wifi_connected=true;
    char out[512]{};
    TEST_ASSERT_TRUE(RemoteControlClient::encodeHeartbeat(snapshot,out,sizeof(out)));
    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc,out));
    TEST_ASSERT_EQUAL_STRING("OPEN",doc["door_status"].as<const char*>());
    TEST_ASSERT_TRUE(doc["pending_count"].isNull());
    TEST_ASSERT_TRUE(doc["health"]["camera"].isNull());
    TEST_ASSERT_FALSE(doc["health"]["sd"].as<bool>());
    snapshot.sd_verified=true; snapshot.pending_count=3;
    TEST_ASSERT_TRUE(RemoteControlClient::encodeHeartbeat(snapshot,out,sizeof(out)));
    TEST_ASSERT_FALSE(deserializeJson(doc,out));
    TEST_ASSERT_EQUAL(3,doc["pending_count"].as<int>());
}

void test_ack_requires_matching_command_and_status() {
    FakeHttp http;
    http.replies={{HttpError::AckUnverified,200,
                    "{\"command_id\":\"CMD-1\",\"status\":\"EXECUTED\",\"duplicate\":false}"},
                  {HttpError::AckUnverified,200,
                    "{\"command_id\":\"CMD-other\",\"status\":\"EXECUTED\"}"}};
    RemoteControlClient client(http);
    CommandEntry entry{}; strcpy(entry.command_id,"CMD-1");
    entry.stage=CommandStage::Finished; entry.outcome=CommandOutcome::Executed;
    TEST_ASSERT_EQUAL(HttpError::None,client.sendAck(endpoint(),entry,true,true).error);
    TEST_ASSERT_EQUAL_STRING("/api/commands/CMD-1/ack",http.path.c_str());
    TEST_ASSERT_EQUAL(HttpError::AckUnverified,
                      client.sendAck(endpoint(),entry,true,true).error);
}

void test_rejected_ack_carries_error_code() {
    FakeHttp http;
    http.replies={{HttpError::AckUnverified,200,
                   "{\"command_id\":\"CMD-1\",\"status\":\"REJECTED\"}"}};
    RemoteControlClient client(http);
    CommandEntry entry{}; strcpy(entry.command_id,"CMD-1");
    entry.stage=CommandStage::Finished; entry.outcome=CommandOutcome::Rejected;
    strcpy(entry.error_code,"MALFORMED_COMMAND");
    TEST_ASSERT_EQUAL(HttpError::None,client.sendAck(endpoint(),entry,true,true).error);
    TEST_ASSERT_NOT_NULL(strstr(http.body.c_str(),"\"status\":\"REJECTED\""));
    TEST_ASSERT_NOT_NULL(strstr(http.body.c_str(),"MALFORMED_COMMAND"));
}

void test_config_fetch_and_heartbeat_ack() {
    FakeHttp http;
    http.replies={{HttpError::AckUnverified,200,
                    "{\"device_id\":\"SD001\",\"armed\":true,\"buzzer_enabled\":true,"
                    "\"buzzer_duration\":30,\"notification_enabled\":true,\"config_version\":1}"},
                  {HttpError::AckUnverified,200,"{\"received_at\":\"2026-12-04T10:00:00Z\"}"},
                  {HttpError::Unauthorized,401,"{\"error\":\"token_expired\"}"}};
    RemoteControlClient client(http); char json[256]{};
    TEST_ASSERT_EQUAL(HttpError::AckUnverified,
                      client.fetchConfig(endpoint(),true,true,json,sizeof(json)).error);
    TEST_ASSERT_EQUAL_STRING("/api/devices/SD001/config",http.path.c_str());
    HeartbeatSnapshot snapshot{};
    strcpy(snapshot.device_id,"SD001"); strcpy(snapshot.boot_id,"B-0000000000000001");
    TEST_ASSERT_EQUAL(HttpError::None,
                      client.sendHeartbeat(endpoint(),snapshot,true,true).error);
    TEST_ASSERT_EQUAL(HttpError::Unauthorized,
                      client.fetchConfig(endpoint(),true,true,json,sizeof(json)).error);
}

void test_remote_config_base_path_and_traversal_guard() {
    FakeHttp http;
    http.replies={{HttpError::AckUnverified,200,"{\"device_id\":\"SD001\"}"}};
    RemoteControlClient client(http);
    CloudEndpoint ep=endpoint(); ep.base_path="/functions/v1/snapdoor-ingress";
    char json[256]{};
    TEST_ASSERT_EQUAL(HttpError::AckUnverified,
        client.fetchConfig(ep,true,true,json,sizeof(json)).error);
    TEST_ASSERT_EQUAL_STRING("/functions/v1/snapdoor-ingress/api/devices/SD001/config",
                             http.path.c_str());
    ep.base_path="/a/../b";
    TEST_ASSERT_EQUAL(0,client.fetchConfig(ep,true,true,json,sizeof(json)).status);
    TEST_ASSERT_EQUAL(1,http.index);
}

struct Epoch : IEpochStore {
    bool advance(uint64_t& epoch) override { epoch=1; return true; }
};
struct Queue : IEventQueue {
    PushResult push(const EventRecord&) override { return PushResult::Accepted; }
};
void test_remote_capture_is_separate_from_intrusion() {
    Epoch epoch; EventIdGenerator ids(epoch); Queue queue; EventManager events(ids,queue);
    TEST_ASSERT_TRUE(ids.begin("SD001"));
    events.begin(DoorState::Closed);
    EventRecord output{};
    ConfigSnapshot config{ArmMode::Disarmed,true,30,true,1};
    TEST_ASSERT_FALSE(events.prepareTestCapture(config,DoorState::Closed,1000,{},output));
    config.mode=ArmMode::Armed;
    TEST_ASSERT_TRUE(events.prepareTestCapture(config,DoorState::Closed,1000,{},output));
    TEST_ASSERT_EQUAL(EventType::TestCapture,output.type);
    TEST_ASSERT_TRUE(output.capture_requested);
    TEST_ASSERT_FALSE(output.notify_requested);
    TEST_ASSERT_FALSE(output.buzzer_requested);
    TEST_ASSERT_FALSE(output.time_valid);
}

int main(int,char**) {
    UNITY_BEGIN();
    RUN_TEST(test_command_schema_and_type_are_strict);
    RUN_TEST(test_fractional_utc_and_payload_boundaries);
    RUN_TEST(test_expiry_wrong_device_and_untrusted_clock);
    RUN_TEST(test_durable_marker_precedes_execution_and_duplicate);
    RUN_TEST(test_reboot_in_progress_never_reexecutes);
    RUN_TEST(test_ledger_failure_blocks_side_effect);
    RUN_TEST(test_full_ledger_blocks_new_id_without_eviction);
    RUN_TEST(test_finish_then_ack_persists_result);
    RUN_TEST(test_heartbeat_never_invents_hardware_health);
    RUN_TEST(test_ack_requires_matching_command_and_status);
    RUN_TEST(test_rejected_ack_carries_error_code);
    RUN_TEST(test_config_fetch_and_heartbeat_ack);
    RUN_TEST(test_remote_config_base_path_and_traversal_guard);
    RUN_TEST(test_remote_capture_is_separate_from_intrusion);
    RUN_TEST(test_deadline_rechecked_at_buzzer_and_capture_boundaries);
    RUN_TEST(test_deadline_rejects_untrusted_rollback_and_policy_without_side_effect);
    RUN_TEST(test_deadline_monotonic_rollover_and_identity);
    return UNITY_END();
}
