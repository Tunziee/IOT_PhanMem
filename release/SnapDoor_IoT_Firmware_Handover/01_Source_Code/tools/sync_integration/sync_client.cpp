// Test-only SyncManager -> real adapters -> MockCloud loopback wire.
#define SNAPDOOR_ADAPTER_WIRE_ONLY
#include "../cloud_adapter_integration/adapter_client.cpp"
#include <map>
#include <vector>
#include "config.h"
#include "services/SyncManager.h"
#include "storage/PendingCodec.h"

struct MemoryIo : IStorageIo {
    std::map<std::string,std::vector<uint8_t>> files;
    bool available() override { return true; }
    bool exists(const char* p) override { return files.count(p)!=0; }
    StorageIoResult writeNew(const char* p,const uint8_t* b,size_t n) override {
        if(exists(p)) return StorageIoResult::Failed;
        files[p]=std::vector<uint8_t>(b,b+n); return StorageIoResult::Ok;
    }
    bool renameNew(const char* a,const char* b) override {
        if(!exists(a)||exists(b)) return false;
        files[b]=std::move(files[a]); files.erase(a); return true;
    }
    bool read(const char* p,uint8_t* b,size_t cap,size_t& n) override {
        auto it=files.find(p); if(it==files.end()||it->second.size()>cap) return false;
        n=it->second.size(); memcpy(b,it->second.data(),n); return true;
    }
    bool jpegInfo(const char* p,size_t& n,uint8_t h[2],uint8_t t[2]) override {
        auto it=files.find(p); if(it==files.end()||it->second.size()<4) return false;
        n=it->second.size(); h[0]=it->second[0]; h[1]=it->second[1];
        t[0]=it->second[n-2]; t[1]=it->second[n-1]; return true;
    }
};
struct MemoryRepo : IPendingRepository {
    MemoryIo io;
    PendingStore store{io};
    PendingResult save(const EventRecord& e,const CameraFrame* f,const char* device) override {
        char json[cfg::PENDING_MAX_METADATA_BYTES+1]{}; size_t n=0;
        if(!PendingCodec::encode(e,device,json,sizeof(json),n)) return PendingResult::InvalidMetadata;
        return store.save(e.event_id,json,e.image_status,f?f->data():nullptr,f?f->size():0);
    }
    PendingResult next(const char* after,char* out,size_t cap) override {
        out[0]=0;
        for(const auto& item:io.files) {
            const std::string& p=item.first;
            if(p.size()<15 || p.substr(p.size()-6)!=".ready") continue;
            const std::string id=p.substr(9,p.size()-15);
            if((!after||id>after)&&!store.acknowledged(id.c_str())&&
               !store.blocked(id.c_str())&&
               (!out[0]||id<out)) {
                if(id.size()>=cap) return PendingResult::InvalidId;
                strcpy(out,id.c_str());
            }
        }
        return out[0]?store.inspect(out):PendingResult::Missing;
    }
    PendingResult load(const char* id,EventRecord& e,CameraFrame& f) override {
        char json[cfg::PENDING_MAX_METADATA_BYTES+1]{}; size_t n=0;
        PendingResult r=store.readMetadata(id,json,sizeof(json),n);
        if(r!=PendingResult::Ok) return r;
        if(!PendingCodec::decode(json,id,e)) return PendingResult::Corrupt;
        if(e.image_status==ImageStatus::Error) return PendingResult::Ok;
        auto it=io.files.find(std::string("/pending/")+id+".jpg");
        if(it==io.files.end()) return PendingResult::Missing;
        f=CameraFrame::adopt(it->second.data(),it->second.size(),this,nullptr,release);
        return PendingResult::Ok;
    }
    PendingResult acknowledge(const char* id,StorageProvider p) override {
        return store.acknowledge(id,p);
    }
    PendingResult block(const char* id) override { return store.block(id); }
};

static void printResult(const SyncResult& r,const EventRecord& e,MemoryRepo& repo) {
    std::printf("%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
        unsigned(r.disposition),unsigned(e.sync_status),
        unsigned(r.committed_provider),r.firebase_attempted?1U:0U,
        r.supabase_attempted?1U:0U,unsigned(r.pending),
        repo.io.exists((std::string("/pending/")+e.event_id+".ready").c_str())?1U:0U,
        repo.store.acknowledged(e.event_id)?1U:0U,
        r.partial_cloud_commit?1U:0U);
}

int main(int argc,char** argv) {
    if(argc!=4) return 2;
    const int firebasePort=std::atoi(argv[1]), supabasePort=std::atoi(argv[2]);
    const std::string mode=argv[3];
    if(firebasePort<1||supabasePort<1) return 2;
    LoopbackWire fwire(firebasePort),swire(supabasePort);
    HttpsTransport fhttp(fwire),shttp(swire);
    FirebaseService firebase(fhttp); SupabaseService supabase(shttp);
    MemoryRepo repo; SyncManager manager(firebase,supabase,repo);
    CloudEndpoint f{"127.0.0.1","-----BEGIN CERTIFICATE-----\nTEST\n-----END CERTIFICATE-----",
                    "MOCK-ONLY-sd001-not-a-real-token","SD001"};
    CloudEndpoint s=f;
    SyncSettings settings{f,s,mode!="offline",true};
    EventRecord e{};
    strcpy(e.event_id,"SD001-00000000-0000-4000-8000-000000000001");
    strcpy(e.boot_id,"B-0000000000000001");
    e.type=EventType::DoorOpen; e.door=DoorState::Open;
    e.config={ArmMode::Armed,true,30,true,1};
    e.confirmed_ms=1234; e.observed_ms=1200;
    e.image_status=mode=="error"?ImageStatus::Error:ImageStatus::Ok;
    e.capture_requested=e.image_status==ImageStatus::Ok;
    static const uint8_t jpeg[]={0xff,0xd8,0x22,0xff,0xd9};
    CameraFrame frame=CameraFrame::adopt(jpeg,sizeof(jpeg),(void*)jpeg,nullptr,release);
    const CameraFrame* image=e.image_status==ImageStatus::Ok?&frame:nullptr;
    auto first=manager.deliver(e,image,settings);
    printResult(first,e,repo);
    if(mode=="replay") {
        auto second=manager.replayOne(1000,0,settings);
        printResult(second,e,repo);
    }
    return 0;
}
