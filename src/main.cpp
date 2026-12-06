// Prompt 04 control loop. Slow capture/storage stays in EventRuntime worker.
#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include "config.h"
#include "hardware/DoorSensor.h"
#include "hardware/Buzzer.h"
#include "services/AlarmPolicy.h"
#include "services/ConfigManager.h"
#include "services/NvsConfigStore.h"
#include "services/EventPipeline.h"
#include "services/EventRuntime.h"
#include "network/TimeService.h"
#include "network/NetworkRuntime.h"
#include "cloud/CloudEndpointPath.h"
#if __has_include("secrets.h")
#include "secrets.h"
#define SNAPDOOR_HAS_LOCAL_SECRETS 1
#else
#define SNAPDOOR_HAS_LOCAL_SECRETS 0
#endif
#ifdef SNAPDOOR_LIVE_TEST_PROFILE
#include "network/CameraStreamingService.h"
#include "network/LiveTestProvisioning.h"
#endif
#ifdef SNAPDOOR_HW_TEST_PROFILE
#include <WiFi.h>
#include <esp_system.h>
#include <esp_heap_caps.h>
#include "hardware/BuzzerTimer.h"
#endif

using namespace snapdoor;

static DoorSensor door;
static Buzzer buzzer;
static NvsConfigStore nvs;
static ConfigManager* configManager = nullptr;
static NvsEpochStore epochStore;
static EventIdGenerator eventIds(epochStore);
static EventRuntime eventRuntime;
static EventManager eventManager(eventIds, eventRuntime);
static TimeService timeService;
static NetworkRuntime networkRuntime(timeService, eventRuntime.storage());
#ifdef SNAPDOOR_LIVE_TEST_PROFILE
static CameraStreamingService* liveService = nullptr;
static void liveTestStartTask(void* arg) {
    auto* live = static_cast<CameraStreamingService*>(arg);
    while (!live->begin())
        vTaskDelay(pdMS_TO_TICKS(cfg::LIVE_TEST_START_RETRY_MS));
    Serial.println("LIVE_TEST_PROFILE listening=1");
    vTaskDelete(nullptr);
}
#endif

static ExecutionDecision checkRemote(const ControlRequest& request, bool policyAllowed) {
    const uint32_t currentMs = millis();
    const EventTime utc = timeService.eventTime(currentMs);
    return CommandManager::checkExecution(request.deadline, request.command_id,
        networkRuntime.commandDeviceId(), utc.valid ? utc.utc : nullptr,
        currentMs, policyAllowed);
}

#ifdef SNAPDOOR_HW_TEST_PROFILE
static BuzzerTimer diagnosticTimer;
static bool diagnosticTimerWasActive = false;

static void diagnosticStatus() {
    const uint32_t now = millis();
    const EventTime utc = timeService.eventTime(now);
    Serial.printf("DIAG_STATUS ms=%lu reset=%u gpio13=%u door=%u isr=%lu\n",
                  static_cast<unsigned long>(now), static_cast<unsigned>(esp_reset_reason()),
                  static_cast<unsigned>(digitalRead(cfg::DOOR_GPIO)),
                  static_cast<unsigned>(door.state()),
                  static_cast<unsigned long>(door.interruptCount()));
    Serial.printf("DIAG_MEMORY free_heap=%lu psram_found=%u psram_size=%lu free_psram=%lu capture_stack_hwm=%lu\n",
                  static_cast<unsigned long>(ESP.getFreeHeap()), psramFound() ? 1U : 0U,
                  static_cast<unsigned long>(ESP.getPsramSize()),
                  static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)),
                  static_cast<unsigned long>(eventRuntime.stackHighWater()));
    Serial.printf("DIAG_NETWORK wifi_status=%u ip=%s time_valid=%u utc=%s queue_hwm=%lu\n",
                  static_cast<unsigned>(WiFi.status()), WiFi.localIP().toString().c_str(),
                  utc.valid ? 1U : 0U, utc.valid ? utc.utc : "null",
                  static_cast<unsigned long>(eventRuntime.queueHighWater()));
    Serial.printf("DIAG_GATES buzzer_verified=%u door_verified=%u cloud_ready=%u\n",
                  cfg::BUZZER_LEVEL_VERIFIED ? 1U : 0U,
                  cfg::DOOR_LEVEL_VERIFIED ? 1U : 0U,
                  networkRuntime.ready() ? 1U : 0U);
}

static void diagnosticCommand(const char* command) {
    if (strcmp(command, "DIAG HELP") == 0) {
        Serial.println("DIAG_COMMANDS STATUS SD CAMERA CAM_SD BUZZER_TIMER BUZZER");
    } else if (strcmp(command, "DIAG STATUS") == 0) {
        diagnosticStatus();
    } else if (strcmp(command, "DIAG BUZZER_TIMER") == 0) {
        diagnosticTimerWasActive = diagnosticTimer.start(millis(), cfg::BUZZER_MIN_DURATION_SEC);
        Serial.printf("DIAG_BUZZER_TIMER started=%u gpio12_untouched=1\n",
                      diagnosticTimerWasActive ? 1U : 0U);
    } else if (strcmp(command, "DIAG BUZZER") == 0) {
        const ConfigSnapshot applied = configManager->snapshot();
        const bool allowed = buzzer.hardwareEnabled() &&
            applied.mode == ArmMode::Armed && applied.buzzer_enabled;
        const bool started = allowed && buzzer.start(millis(), cfg::BUZZER_MIN_DURATION_SEC);
        Serial.printf("DIAG_BUZZER allowed=%u started=%u\n", allowed ? 1U : 0U,
                      started ? 1U : 0U);
    } else {
        HardwareDiagnostic operation = HardwareDiagnostic::None;
        if (strcmp(command, "DIAG SD") == 0) operation = HardwareDiagnostic::SdReadWrite;
        else if (strcmp(command, "DIAG CAMERA") == 0) operation = HardwareDiagnostic::Camera;
        else if (strcmp(command, "DIAG CAM_SD") == 0) operation = HardwareDiagnostic::CameraToSd;
        if (operation == HardwareDiagnostic::None) Serial.println("DIAG_UNKNOWN_COMMAND");
        else Serial.printf("DIAG_QUEUED accepted=%u\n",
                           eventRuntime.requestDiagnostic(operation) ? 1U : 0U);
    }
}

// Bounded, explicit device diagnostic input. Never present in release builds.
static void readTestConfig() {
    static char line[ConfigManager::kMaxStoredBytes]{};
    static size_t length = 0;
    static bool overflow = false;
    for (unsigned i = 0; i < 16 && Serial.available(); ++i) {
        const char c = static_cast<char>(Serial.read());
        if (c == '\n') {
            if (!overflow && length) {
                line[length] = 0;
                if (strncmp(line, "DIAG ", 5) == 0) diagnosticCommand(line);
                else {
                    const ConfigApply result = configManager->applyJson(line);
                    if (result == ConfigApply::Applied) {
                        buzzer.applyConfig(configManager->snapshot());
                        eventRuntime.setCaptureAllowed(
                            configManager->snapshot().mode == ArmMode::Armed);
                    }
                    Serial.printf("CONFIG_APPLY_RESULT=%u\n", static_cast<unsigned>(result));
                }
            }
            length = 0;
            overflow = false;
        } else if (c != '\r') {
            if (length + 1 < sizeof(line)) line[length++] = c;
            else overflow = true;
        }
    }
}
#endif

void setup() {
    Serial.begin(cfg::SERIAL_BAUD_RATE);
    char deviceId[24];
    snprintf(deviceId, sizeof(deviceId), "SD-%012llX",
             static_cast<unsigned long long>(ESP.getEfuseMac()));
    const bool nvsReady = nvs.begin();
    static ConfigManager config(deviceId, nvs);
    configManager = &config;
    const ConfigLoad loaded = config.load();
    buzzer.begin();
    buzzer.applyConfig(config.snapshot());
    eventRuntime.setCaptureAllowed(config.snapshot().mode == ArmMode::Armed);
    door.begin(millis());
    eventManager.begin(door.state());
    const bool idsReady = eventIds.begin(configManager->deviceId());
    eventRuntime.bindHandoff(networkRuntime);
    eventRuntime.bindRemoteSink(networkRuntime);
    eventRuntime.bindTime(timeService);
#if SNAPDOOR_HAS_LOCAL_SECRETS && defined(SECRET_DEVICE_ID) && \
    defined(SECRET_DEVICE_TOKEN) && defined(SECRET_PRIMARY_BASE_URL) && \
    defined(SECRET_SECONDARY_BASE_URL) && defined(SECRET_PRIMARY_ROOT_CA) && \
    defined(SECRET_SECONDARY_ROOT_CA)
    // Provisioned identity must match ConfigManager/EventIdGenerator. The
    // caller owns static host/path buffers for the lifetime of NetworkRuntime.
    if (cfg::CLOUD_INTEGRATION_ENABLED &&
        strcmp(SECRET_DEVICE_ID, config.deviceId()) == 0) {
        static char firebaseHost[96]{}, firebasePath[96]{};
        static char supabaseHost[96]{}, supabasePath[96]{};
        const bool first = parseCloudHttpsBaseUrl(SECRET_PRIMARY_BASE_URL,
            firebaseHost, sizeof(firebaseHost), firebasePath, sizeof(firebasePath));
        const bool second = parseCloudHttpsBaseUrl(SECRET_SECONDARY_BASE_URL,
            supabaseHost, sizeof(supabaseHost), supabasePath, sizeof(supabasePath));
        if (first && second) {
            CloudEndpoint firebase{};
            firebase.host = firebaseHost;
            firebase.root_ca = SECRET_PRIMARY_ROOT_CA;
            firebase.device_token = SECRET_DEVICE_TOKEN;
            firebase.device_id = config.deviceId();
            firebase.base_path = firebasePath;
            CloudEndpoint supabase{};
            supabase.host = supabaseHost;
            supabase.root_ca = SECRET_SECONDARY_ROOT_CA;
            supabase.device_token = SECRET_DEVICE_TOKEN;
            supabase.device_id = config.deviceId();
            supabase.base_path = supabasePath;
            networkRuntime.configureCloud(firebase, supabase);
        }
    }
#endif
#ifdef SNAPDOOR_LIVE_TEST_PROFILE
    static CameraStreamingService live(eventRuntime, timeService,
                                       config.deviceId(), eventIds.bootId());
    liveService = &live;
    eventRuntime.bindLiveSink(live);
    live.poll(config.snapshot().mode == ArmMode::Armed);
#endif
    const bool workerReady = eventRuntime.begin();
    const bool networkReady = networkRuntime.begin();
#ifdef SNAPDOOR_LIVE_TEST_PROFILE
    bool liveProvisioned = false;
    if (idsReady && networkReady && snapdoor_live_test_provision) {
        LiveProvisioning input{};
        if (snapdoor_live_test_provision(config.deviceId(), eventIds.bootId(), &input))
            liveProvisioned = live.configure(input);
    }
    if (liveProvisioned) {
        const BaseType_t started = xTaskCreate(liveTestStartTask, "live-start",
            cfg::LIVE_TEST_START_TASK_STACK_BYTES, &live, 1, nullptr);
        if (started != pdPASS) Serial.println("LIVE_TEST_PROFILE start_task=0");
    }
    Serial.printf("LIVE_TEST_PROFILE transport_linked=1 provisioned=%u listening=0\n",
                  liveProvisioned ? 1U : 0U);
#endif
    Serial.printf("SnapDoor P02: config=%u, door=%s, buzzer_hw=%s\n",
                  static_cast<unsigned>(loaded),
                  door.state() == DoorState::Open ? "OPEN" : "CLOSED",
                  buzzer.hardwareEnabled() ? "ENABLED" : "LOCKED");
    if (!nvsReady) Serial.println("NVS unavailable: factory-safe config only");
    if (!idsReady) Serial.println("EVENT_ID_UNAVAILABLE: events rejected; local alarm remains active");
    if (!workerReady) Serial.println("EVENT_WORKER_UNAVAILABLE: events rejected; local alarm remains active");
    if (!networkReady) Serial.println("NETWORK_WORKER_UNAVAILABLE: local alarm remains active");
#ifdef SNAPDOOR_HW_TEST_PROFILE
    Serial.println("DIAG_PROFILE_READY: send DIAG HELP; camera and SD require explicit commands");
    diagnosticStatus();
#endif
}

void loop() {
    const uint32_t nowMs = millis();
#ifdef SNAPDOOR_LIVE_TEST_PROFILE
    static uint32_t lastLivePollMs = 0;
    if (liveService && uint32_t(nowMs - lastLivePollMs) >= cfg::NETWORK_TICK_MS) {
        lastLivePollMs = nowMs;
        liveService->poll(configManager->snapshot().mode == ArmMode::Armed);
    }
#endif
    buzzer.update(nowMs);
    const DoorTransition transition = door.poll(nowMs);
    if (transition != DoorTransition::None) {
        // The control loop alone owns config, sensor FSM and buzzer. Queue send
        // is zero-wait. No camera, SD, network or worker mutex in this path.
        const ConfigSnapshot snapshot = configManager->snapshot();
        const EventTime eventTime = timeService.eventTime(nowMs);
        const DispatchOutcome outcome = eventManager.transition(
            transition, snapshot, defaultPolicySettings(), nowMs, nowMs, eventTime);
        if (outcome.actions.start_buzzer) {
            buzzer.start(nowMs, outcome.actions.buzzer_duration_sec);
        }
        // Rejected events are counted, never overwritten or reported SYNCED.
    }
    ControlRequest remote{};
    if (networkRuntime.takeControlRequest(remote)) {
        ControlResult result{};
        strcpy(result.command_id, remote.command_id);
        const ConfigSnapshot currentConfig = configManager->snapshot();
        const bool policyAllowed = currentConfig.mode == ArmMode::Armed &&
            (remote.type != ControlRequestType::TestBuzzer || currentConfig.buzzer_enabled);
        const ExecutionDecision due = remote.type == ControlRequestType::ApplyConfig
            ? ExecutionDecision::Allowed : checkRemote(remote, policyAllowed);
        if (due != ExecutionDecision::Allowed) {
            result.type = ControlResultType::CommandFinished;
            result.outcome = CommandOutcome::Rejected;
            strcpy(result.error_code, CommandManager::executionError(due));
        } else if (remote.type == ControlRequestType::ApplyConfig) {
            result.type = ControlResultType::ConfigApplied;
            result.config_apply = configManager->applyJson(remote.config_json);
            if (result.config_apply == ConfigApply::Applied)
                buzzer.applyConfig(configManager->snapshot());
            if (result.config_apply == ConfigApply::Applied)
                eventRuntime.setCaptureAllowed(
                    configManager->snapshot().mode == ArmMode::Armed);
        } else if (remote.type == ControlRequestType::TestBuzzer) {
            result.type = ControlResultType::CommandFinished;
            const ConfigSnapshot applied = configManager->snapshot();
            ExecutionDecision atStart = ExecutionDecision::Allowed;
            if (applied.mode != ArmMode::Armed || !applied.buzzer_enabled) {
                result.outcome = CommandOutcome::Rejected;
                strcpy(result.error_code, "POLICY_BLOCKED");
            } else if (!buzzer.hardwareEnabled()) {
                result.outcome = CommandOutcome::Rejected;
                strcpy(result.error_code, "GPIO12_UNVERIFIED");
            } else if ((atStart = checkRemote(remote, true)) != ExecutionDecision::Allowed) {
                result.outcome = CommandOutcome::Rejected;
                strcpy(result.error_code, CommandManager::executionError(atStart));
            } else if (buzzer.start(millis(), cfg::BUZZER_MIN_DURATION_SEC)) {
                result.outcome = CommandOutcome::Executed;
            } else {
                result.outcome = CommandOutcome::Failed;
                strcpy(result.error_code, "BUZZER_FAILED");
            }
        } else {
            const ConfigSnapshot applied = configManager->snapshot();
            EventRecord testEvent{};
            ExecutionDecision atQueue = ExecutionDecision::Allowed;
            if (applied.mode != ArmMode::Armed) {
                result.type = ControlResultType::CommandFinished;
                result.outcome = CommandOutcome::Rejected;
                strcpy(result.error_code, "POLICY_BLOCKED");
            } else if (!eventManager.prepareTestCapture(
                           applied, door.state(), nowMs, timeService.eventTime(nowMs), testEvent)) {
                result.type = ControlResultType::CommandFinished;
                result.outcome = CommandOutcome::Failed;
                strcpy(result.error_code, "EVENT_ID_ERROR");
            } else if (!networkRuntime.readyFor(testEvent)) {
                result.type = ControlResultType::CommandFinished;
                result.outcome = CommandOutcome::Rejected;
                strcpy(result.error_code, "CLOUD_ID_MISMATCH");
            } else if ((atQueue = checkRemote(remote, true)) != ExecutionDecision::Allowed) {
                result.type = ControlResultType::CommandFinished;
                result.outcome = CommandOutcome::Rejected;
                strcpy(result.error_code, CommandManager::executionError(atQueue));
            } else if (!eventRuntime.requestRemoteCapture(testEvent, remote.command_id,
                                                         remote.deadline)) {
                result.type = ControlResultType::CommandFinished;
                result.outcome = CommandOutcome::Failed;
                strcpy(result.error_code, "CAPTURE_QUEUE_FULL");
            } else result.type = ControlResultType::CaptureQueued;
        }
        if (!networkRuntime.submitControlResult(result))
            Serial.println("CONTROL_RESULT_QUEUE_FULL");
    }
#ifdef SNAPDOOR_HW_TEST_PROFILE
    readTestConfig();
    if (diagnosticTimerWasActive) {
        diagnosticTimer.update(nowMs);
        if (!diagnosticTimer.active()) {
            diagnosticTimerWasActive = false;
            Serial.println("DIAG_BUZZER_TIMER expired=1 gpio12_untouched=1");
        }
    }
#endif
    static uint32_t lastSnapshotMs = 0;
    if (uint32_t(nowMs - lastSnapshotMs) >= cfg::NETWORK_TICK_MS) {
        lastSnapshotMs = nowMs;
        ControlSnapshot snapshot{};
        snapshot.applied = configManager->snapshot();
        snapshot.door = door.state();
        snprintf(snapshot.boot_id, sizeof(snapshot.boot_id), "%s", eventIds.bootId());
        snapshot.uptime_ms = nowMs;
        networkRuntime.publishControlSnapshot(snapshot);
    }
#ifdef SNAPDOOR_HW_TEST_PROFILE
    if (transition != DoorTransition::None)
        Serial.printf("DIAG_DOOR transition=%u ms=%lu gpio13=%u\n",
                      static_cast<unsigned>(transition), static_cast<unsigned long>(nowMs),
                      static_cast<unsigned>(digitalRead(cfg::DOOR_GPIO)));
    // Opt-in diagnostic firmware only; no upload or buzzer activation is implied.
    static uint32_t lastCount = 0;
    const uint32_t count = door.interruptCount();
    if (count != lastCount) {
        Serial.printf("SENSOR_ISR_COUNT=%lu\n", static_cast<unsigned long>(count));
        lastCount = count;
    }
#endif
    yield();
}
