#pragma once
#include <stddef.h>
#include <stdint.h>
#include <type_traits>
#include "models.h"
#include "cloud/CloudAdapter.h"
#include "services/CaptureWorker.h"
#include "services/ConfigManager.h"

namespace snapdoor {

enum class CommandType : uint8_t { TestBuzzer, TestCapture };
enum class CommandStage : uint8_t { InProgress, Finished, Acked, Unverified };
enum class CommandOutcome : uint8_t { Executed, Failed, Rejected };
enum class CommandDecision : uint8_t {
    Accepted, Duplicate, Expired, WrongDevice, Invalid, ClockInvalid,
    Conflict, LedgerError, LedgerFull
};
enum class ExecutionDecision : uint8_t {
    Allowed, Invalid, WrongDevice, ClockInvalid, Expired, PolicyBlocked
};

// A bounded monotonic lifetime prevents UTC rollback from extending a command.
// Copyable by FreeRTOS queues; no pointers or dynamic ownership.
struct CommandDeadline {
    char command_id[48]{};
    char device_id[32]{};
    uint32_t fingerprint = 0;
    uint32_t accepted_ms = 0;
    uint32_t valid_for_ms = 0;
    int64_t accepted_utc_us = 0;
    int64_t expires_utc_us = 0;
};
static_assert(std::is_trivially_copyable<CommandDeadline>::value, "Queue deadline must be trivially copyable");

struct RemoteCommand {
    char command_id[48]{};
    char device_id[32]{};
    char issued_at[32]{};
    char expires_at[32]{};
    CommandType type = CommandType::TestBuzzer;
    uint32_t fingerprint = 0;
};

struct CommandEntry {
    char command_id[48]{};
    uint32_t fingerprint = 0;
    CommandStage stage = CommandStage::InProgress;
    CommandOutcome outcome = CommandOutcome::Failed;
    char error_code[24]{};
};

enum class LedgerRead : uint8_t { Missing, Found, Error };
class ICommandLedger {
public:
    virtual ~ICommandLedger() = default;
    virtual LedgerRead find(const char* id, CommandEntry& out) = 0;
    virtual bool save(const CommandEntry& entry) = 0;
    virtual bool full() const = 0;
};

class CommandManager {
public:
    explicit CommandManager(ICommandLedger& ledger) : ledger_(ledger) {}
    static bool parse(const char* json, RemoteCommand& out);
    CommandDecision accept(const RemoteCommand& command, const char* expectedDevice,
                           const char* trustedUtc, CommandEntry& entry);
    static bool makeDeadline(const RemoteCommand& command, const char* trustedUtc,
                             uint32_t acceptedMs, CommandDeadline& out);
    static ExecutionDecision checkExecution(const CommandDeadline& deadline,
                                            const char* commandId, const char* expectedDevice,
                                            const char* trustedUtc, uint32_t nowMs,
                                            bool policyAllowed);
    static const char* executionError(ExecutionDecision decision);
    bool finish(CommandEntry& entry, CommandOutcome outcome, const char* errorCode);
    bool markAcked(CommandEntry& entry);
    // Reboot recovery never re-executes an IN_PROGRESS side effect.
    bool recover(CommandEntry& entry);
private:
    ICommandLedger& ledger_;
};

struct HeartbeatSnapshot {
    char device_id[32]{};
    char boot_id[20]{};
    uint32_t uptime_ms = 0;
    DoorState door = DoorState::Unknown;
    ConfigSnapshot applied{};
    bool config_stale = true;
    bool time_valid = false;
    char timestamp_utc[21]{};
    bool wifi_connected = false;
    bool sd_verified = false;
    uint32_t pending_count = 0;
};

enum class ControlRequestType : uint8_t { ApplyConfig, TestBuzzer, TestCapture };
struct ControlRequest {
    ControlRequestType type = ControlRequestType::ApplyConfig;
    char config_json[256]{};
    char command_id[48]{};
    CommandDeadline deadline{};
};
static_assert(std::is_trivially_copyable<ControlRequest>::value, "Control queue copies bytes");
enum class ControlResultType : uint8_t { ConfigApplied, CommandFinished, CaptureQueued };
struct ControlResult {
    ControlResultType type = ControlResultType::ConfigApplied;
    char command_id[48]{};
    ConfigApply config_apply = ConfigApply::Invalid;
    CommandOutcome outcome = CommandOutcome::Failed;
    char error_code[24]{};
};
struct ControlSnapshot {
    ConfigSnapshot applied{};
    DoorState door = DoorState::Unknown;
    char boot_id[20]{};
    uint32_t uptime_ms = 0;
};
struct RemoteCaptureCompletion {
    char command_id[48]{};
    CaptureProcessResult process = CaptureProcessResult::HandoffError;
    ImageStatus image = ImageStatus::None;
    SyncStatus sync = SyncStatus::Failed;
    char error_code[24]{};
};
class IRemoteCaptureSink {
public:
    virtual ~IRemoteCaptureSink() = default;
    virtual bool completeRemoteCapture(const RemoteCaptureCompletion& result) = 0;
};

class RemoteControlClient {
public:
    explicit RemoteControlClient(IHttpTransport& http) : http_(http) {}
    HttpResult fetchConfig(const CloudEndpoint& endpoint, bool wifi, bool timeValid,
                           char* json, size_t capacity);
    HttpResult fetchCommands(const CloudEndpoint& endpoint, bool wifi, bool timeValid,
                             char* json, size_t capacity);
    HttpResult sendAck(const CloudEndpoint& endpoint, const CommandEntry& entry,
                       bool wifi, bool timeValid);
    HttpResult sendHeartbeat(const CloudEndpoint& endpoint, const HeartbeatSnapshot& snapshot,
                             bool wifi, bool timeValid);
    static bool encodeHeartbeat(const HeartbeatSnapshot& snapshot, char* out, size_t capacity);
private:
    HttpResult get(const CloudEndpoint& endpoint, const char* suffix,
                   bool wifi, bool timeValid, char* json, size_t capacity);
    IHttpTransport& http_;
};

} // namespace snapdoor
