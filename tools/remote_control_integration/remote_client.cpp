// Host-only control-plane integration over the existing loopback HTTP wire.
#define SNAPDOOR_ADAPTER_WIRE_ONLY
#include "../cloud_adapter_integration/adapter_client.cpp"
#include <ArduinoJson.h>
#include <string>
#include "services/RemoteControl.h"
#include "services/ConfigManager.h"

struct MemoryStore : IConfigStore {
    std::string value;
    unsigned writes = 0;
    StoreRead read(char* out,size_t capacity) override {
        if(value.empty()) return StoreRead::Missing;
        if(value.size()>=capacity) return StoreRead::Error;
        strcpy(out,value.c_str()); return StoreRead::Found;
    }
    bool write(const char* text) override { value=text; ++writes; return true; }
};
struct MemoryLedger : ICommandLedger {
    CommandEntry entry{};
    bool has = false;
    unsigned writes = 0;
    LedgerRead find(const char* id,CommandEntry& out) override {
        if(has && !strcmp(id,entry.command_id)) { out=entry; return LedgerRead::Found; }
        return LedgerRead::Missing;
    }
    bool save(const CommandEntry& next) override {
        if(has && strcmp(next.command_id,entry.command_id)) return false;
        entry=next; has=true; ++writes; return true;
    }
    bool full() const override { return has; }
};

int main(int argc,char** argv) {
    if(argc!=4) return 2;
    const int port=std::atoi(argv[1]);
    const std::string mode=argv[2];
    const char* trustedUtc=argv[3];
    if(port<1) return 2;
    LoopbackWire wire(port);
    HttpsTransport http(wire);
    RemoteControlClient client(http);
    CloudEndpoint endpoint{"127.0.0.1","-----BEGIN CERTIFICATE-----\nTEST\n-----END CERTIFICATE-----",
                           "MOCK-ONLY-sd001-not-a-real-token","SD001"};
    if(mode=="config" || mode=="offline") {
        char response[256]{};
        const HttpResult result=client.fetchConfig(endpoint,mode!="offline",true,response,sizeof(response));
        MemoryStore store; ConfigManager config("SD001",store); config.load();
        const ConfigApply applied=result.error==HttpError::AckUnverified
            ? config.applyJson(response) : ConfigApply::Invalid;
        std::printf("%u,%u,%u,%u\n",unsigned(result.error),unsigned(applied),
                    config.snapshot().config_version,store.writes);
        return 0;
    }
    if(mode=="heartbeat") {
        HeartbeatSnapshot snapshot{};
        strcpy(snapshot.device_id,"SD001");
        strcpy(snapshot.boot_id,"B-0000000000000001");
        strcpy(snapshot.timestamp_utc,trustedUtc);
        snapshot.time_valid=true; snapshot.wifi_connected=true;
        snapshot.sd_verified=true; snapshot.pending_count=2;
        snapshot.door=DoorState::Open;
        snapshot.applied={ArmMode::Armed,true,30,true,7};
        const HttpResult result=client.sendHeartbeat(endpoint,snapshot,true,true);
        std::printf("%u,%d\n",unsigned(result.error),result.status);
        return 0;
    }
    if(mode=="command" || mode=="ack_retry") {
        char response[4097]{};
        const HttpResult fetch=client.fetchCommands(endpoint,true,true,response,sizeof(response));
        if(fetch.error!=HttpError::AckUnverified) {
            std::printf("%u,0,0,0\n",unsigned(fetch.error)); return 0;
        }
        JsonDocument doc; if(deserializeJson(doc,response)) return 3;
        MemoryLedger ledger; CommandManager manager(ledger);
        unsigned executed=0, duplicate=0, acked=0;
        for(JsonVariantConst item:doc["commands"].as<JsonArrayConst>()) {
            char encoded[513]{};
            if(!serializeJson(item,encoded,sizeof(encoded))) continue;
            RemoteCommand command{};
            if(!CommandManager::parse(encoded,command)) {
                JsonObjectConst invalid=item.as<JsonObjectConst>();
                const char* id=invalid["command_id"].as<const char*>();
                const char* device=invalid["device_id"].as<const char*>();
                if(id && device && !strcmp(device,"SD001") && strlen(id)<48) {
                    CommandEntry rejected{};
                    strcpy(rejected.command_id,id);
                    rejected.stage=CommandStage::Finished;
                    rejected.outcome=CommandOutcome::Rejected;
                    strcpy(rejected.error_code,"MALFORMED_COMMAND");
                    if(client.sendAck(endpoint,rejected,true,true).error==HttpError::None) ++acked;
                }
                continue;
            }
            CommandEntry entry{};
            const CommandDecision decision=manager.accept(command,"SD001",trustedUtc,entry);
            if(decision==CommandDecision::Duplicate) { ++duplicate; continue; }
            if(decision!=CommandDecision::Accepted) continue;
            ++executed; // host test double for control-loop result; no GPIO/camera.
            if(!manager.finish(entry,CommandOutcome::Executed,nullptr)) return 4;
            HttpResult ack=client.sendAck(endpoint,entry,true,true);
            if(mode=="ack_retry" && ack.error!=HttpError::None)
                ack=client.sendAck(endpoint,entry,true,true);
            if(ack.error==HttpError::None && manager.markAcked(entry)) ++acked;
        }
        std::printf("%u,%u,%u,%u\n",unsigned(fetch.error),executed,duplicate,acked);
        return 0;
    }
    return 2;
}
