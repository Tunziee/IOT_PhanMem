#include <stdint.h>
#include <cstring>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include "config.h"
#include "storage/PendingStore.h"
#include "services/RemoteControl.h"

using namespace snapdoor;

struct Fs : IStorageIo {
    std::map<std::string, std::vector<uint8_t>> files;
    int reads = 0;
    int failRead = -1;
    bool available() override { return true; }
    bool exists(const char* p) override { return files.count(p) != 0; }
    StorageIoResult writeNew(const char* p, const uint8_t* b, size_t n) override {
        if (exists(p)) return StorageIoResult::Failed;
        files[p] = std::vector<uint8_t>(b, b+n);
        return StorageIoResult::Ok;
    }
    bool renameNew(const char* a, const char* b) override {
        if (!exists(a) || exists(b)) return false;
        files[b] = files[a]; files.erase(a); return true;
    }
    bool read(const char* p, uint8_t* b, size_t cap, size_t& n) override {
        if (++reads == failRead || !exists(p) || files[p].size() > cap) return false;
        n = files[p].size(); std::memcpy(b, files[p].data(), n); return true;
    }
    bool jpegInfo(const char* p, size_t& n, uint8_t h[2], uint8_t t[2]) override {
        if (!exists(p) || files[p].size() < 4) return false;
        const auto& f = files[p]; n=f.size(); h[0]=f[0]; h[1]=f[1];
        t[0]=f[n-2]; t[1]=f[n-1]; return true;
    }
};

struct Ledger : ICommandLedger {
    std::map<std::string, CommandEntry> entries;
    LedgerRead find(const char* id, CommandEntry& e) override {
        auto it=entries.find(id);
        if (it==entries.end()) return LedgerRead::Missing;
        e=it->second; return LedgerRead::Found;
    }
    bool save(const CommandEntry& e) override { entries[e.command_id]=e; return true; }
    bool full() const override { return entries.size() >= 16; }
};

int failed=0;
void check(const char* name, bool pass) {
    std::cout << (pass ? "PASS " : "FAIL ") << name << '\n';
    if (!pass) ++failed;
}

int main() {
    const uint8_t jpg[] = {0xff,0xd8,1,2,0xff,0xd9};
    const char* meta="{\"event_id\":\"SD-1\",\"image_status\":\"OK\"}";
    {
        Fs fs; PendingStore s(fs);
        check("save pending",s.save("SD-1",meta,ImageStatus::Ok,jpg,sizeof jpg)==PendingResult::Ok);
        const auto payload=fs.files;
        fs.files["/pending/SD-1.ack"]={0x53,0x59};
        for(unsigned i=0;i<cfg::PENDING_ACK_QUARANTINE_SLOTS;++i)
            fs.files["/pending/SD-1.ack.bad"+std::to_string(i)]={uint8_t(i)};
        check("quarantine 16 full fails closed",s.acknowledge("SD-1",StorageProvider::Firebase)==PendingResult::NoSpace);
        check("corrupt ack remains untrusted",!s.acknowledged("SD-1"));
        check("JPEG JSON ready unchanged after exhaustion",
              fs.files["/pending/SD-1.jpg"]==payload.at("/pending/SD-1.jpg") &&
              fs.files["/pending/SD-1.json"]==payload.at("/pending/SD-1.json") &&
              fs.files["/pending/SD-1.ready"]==payload.at("/pending/SD-1.ready"));
    }
    {
        Fs fs; PendingStore s(fs);
        s.save("SD-1",meta,ImageStatus::Ok,jpg,sizeof jpg);
        const auto payload=fs.files;
        fs.failRead=fs.reads+4; // .ready, .json, temp ACK, final ACK
        check("post-rename readback reports failure",s.acknowledge("SD-1",StorageProvider::Firebase)==PendingResult::ReadFailed);
        fs.failRead=-1; PendingStore reboot(fs);
        check("post-rename marker valid after reboot",reboot.acknowledged("SD-1"));
        check("post-rename retry idempotent",reboot.acknowledge("SD-1",StorageProvider::Firebase)==PendingResult::Ok);
        check("post-rename provider conflict",reboot.acknowledge("SD-1",StorageProvider::Supabase)==PendingResult::Corrupt);
        check("post-rename payload unchanged",
              fs.files["/pending/SD-1.jpg"]==payload.at("/pending/SD-1.jpg") &&
              fs.files["/pending/SD-1.json"]==payload.at("/pending/SD-1.json") &&
              fs.files["/pending/SD-1.ready"]==payload.at("/pending/SD-1.ready"));
    }
    {
        Ledger ledger; CommandManager cm(ledger); RemoteCommand c{};
        const char* json="{\"command_id\":\"QC-1\",\"device_id\":\"SD-1\",\"type\":\"TEST_BUZZER\",\"issued_at\":\"2026-12-05T00:00:00Z\",\"expires_at\":\"2026-12-05T00:00:02Z\"}";
        check("parse command",CommandManager::parse(json,c));
        CommandEntry e{};
        check("accept before expiry",cm.accept(c,"SD-1","2026-12-05T00:00:00Z",e)==CommandDecision::Accepted);
        CommandDeadline d{};
        check("make deadline",CommandManager::makeDeadline(c,"2026-12-05T00:00:00Z",UINT32_MAX-500,d));
        check("before monotonic boundary",CommandManager::checkExecution(d,"QC-1","SD-1","2026-12-05T00:00:00Z",UINT32_MAX-500+d.valid_for_ms-1,true)==ExecutionDecision::Allowed);
        check("at monotonic boundary",CommandManager::checkExecution(d,"QC-1","SD-1","2026-12-05T00:00:00Z",UINT32_MAX-500+d.valid_for_ms,true)==ExecutionDecision::Expired);
        check("UTC exact deadline",CommandManager::checkExecution(d,"QC-1","SD-1","2026-12-05T00:00:02Z",UINT32_MAX-499,true)==ExecutionDecision::Expired);
        check("UTC rollback",CommandManager::checkExecution(d,"QC-1","SD-1","2026-12-04T23:59:59Z",UINT32_MAX-499,true)==ExecutionDecision::ClockInvalid);
        check("wrong device",CommandManager::checkExecution(d,"QC-1","OTHER","2026-12-05T00:00:00Z",UINT32_MAX-499,true)==ExecutionDecision::WrongDevice);
        check("policy blocked",CommandManager::checkExecution(d,"QC-1","SD-1","2026-12-05T00:00:00Z",UINT32_MAX-499,false)==ExecutionDecision::PolicyBlocked);
        check("duplicate not reaccepted",cm.accept(c,"SD-1","2026-12-05T00:00:00Z",e)==CommandDecision::Duplicate);
    }
    std::cout << "TOTAL " << (19-failed) << "/19\n";
    return failed ? 1 : 0;
}
