#include <unity.h>
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include <cstring>
#include "config.h"
#include "services/SyncManager.h"
#include "storage/PendingCodec.h"

using namespace snapdoor;

static const uint8_t jpeg[] = {0xff,0xd8,0x12,0x34,0xff,0xd9};
static const char* pem = "-----BEGIN CERTIFICATE-----\nTEST\n-----END CERTIFICATE-----";
static const char* id = "SD001-00000000-0000-4000-8000-000000000001";
static int frame_releases = 0;
static void release(void*, void*) { ++frame_releases; }
static CameraFrame frame() { return CameraFrame::adopt(jpeg,sizeof(jpeg),(void*)jpeg,nullptr,release); }
static EventRecord event(ImageStatus image=ImageStatus::Ok) {
    EventRecord e{};
    strcpy(e.event_id,id); strcpy(e.boot_id,"B-0000000000000001");
    e.type=EventType::DoorOpen; e.door=DoorState::Open; e.image_status=image;
    e.config={ArmMode::Armed,true,30,true,7};
    e.confirmed_ms=1234; e.observed_ms=1200;
    e.capture_requested=image==ImageStatus::Ok;
    e.buzzer_requested=true; e.notify_requested=true;
    return e;
}
static SyncSettings settings(bool wifi=true) {
    SyncSettings s;
    s.firebase={"firebase.example.org",pem,"token-f","SD001"};
    s.supabase={"supabase.example.org",pem,"token-s","SD001"};
    s.wifi_connected=wifi; s.tls_time_valid=true;
    return s;
}
static CloudResult committed(StorageProvider p) {
    CloudResult r; r.provider=p; r.outcome=CloudOutcome::Committed;
    r.error=CloudError::None; r.image_committed=true; r.metadata_committed=true;
    return r;
}
static CloudResult error(StorageProvider p, HttpError e=HttpError::ServerError, int status=503) {
    CloudResult r; r.provider=p; r.outcome=CloudOutcome::Unverified;
    r.error=CloudError::ImageTransport; r.image_http.error=e; r.image_http.status=status;
    return r;
}
struct FakeCloud : ICloudService {
    StorageProvider name;
    std::vector<CloudResult> replies;
    std::vector<std::string> ids;
    int calls=0;
    bool sawImage=false;
    explicit FakeCloud(StorageProvider p) : name(p) {}
    StorageProvider provider() const override { return name; }
    CloudResult send(const EventRecord& e,const CameraFrame* f,const CloudEndpoint&,
                     bool wifi,bool time) override {
        TEST_ASSERT_TRUE(wifi && time);
        ids.emplace_back(e.event_id); sawImage=f && f->valid();
        const int index=calls++;
        return index < static_cast<int>(replies.size()) ? replies[index] : error(name);
    }
};
struct Fs : IStorageIo {
    std::map<std::string,std::vector<uint8_t>> files;
    size_t capacity=1000000;
    int failWrite=0, writes=0;
    bool online=true;
    bool available() override { return online; }
    bool exists(const char* p) override { return files.count(p)!=0; }
    StorageIoResult writeNew(const char* p,const uint8_t* b,size_t n) override {
        ++writes;
        if (exists(p)) return StorageIoResult::Failed;
        if (failWrite==writes) { files[p]=std::vector<uint8_t>(b,b+n/2); return StorageIoResult::Failed; }
        size_t used=0; for(const auto& f:files) used+=f.second.size();
        if (used+n>capacity) return StorageIoResult::NoSpace;
        files[p]=std::vector<uint8_t>(b,b+n); return StorageIoResult::Ok;
    }
    bool renameNew(const char* a,const char* b) override {
        if (!exists(a) || exists(b)) return false;
        files[b]=std::move(files[a]); files.erase(a); return true;
    }
    bool read(const char* p,uint8_t* b,size_t cap,size_t& n) override {
        auto it=files.find(p);
        if (it==files.end() || it->second.size()>cap) return false;
        n=it->second.size(); memcpy(b,it->second.data(),n); return true;
    }
    bool jpegInfo(const char* p,size_t& n,uint8_t h[2],uint8_t t[2]) override {
        auto it=files.find(p); if(it==files.end() || it->second.size()<4) return false;
        n=it->second.size(); h[0]=it->second[0]; h[1]=it->second[1];
        t[0]=it->second[n-2]; t[1]=it->second[n-1]; return true;
    }
};
struct Repo : IPendingRepository {
    Fs fs;
    PendingStore pending{fs};
    int saves=0, loads=0, acks=0;
    bool ackFailure=false;
    PendingResult save(const EventRecord& e,const CameraFrame* f,const char* device) override {
        ++saves;
        char json[cfg::PENDING_MAX_METADATA_BYTES+1]{}; size_t n=0;
        if(!PendingCodec::encode(e,device,json,sizeof(json),n)) return PendingResult::InvalidMetadata;
        return pending.save(e.event_id,json,e.image_status,f?f->data():nullptr,f?f->size():0);
    }
    PendingResult next(const char* after,char* out,size_t cap) override {
        out[0]=0;
        for(const auto& f:fs.files) {
            const std::string& p=f.first;
            if(p.size()<7 || p.substr(p.size()-6)!=".ready") continue;
            const std::string name=p.substr(9,p.size()-15);
            if((!after || name>after) && !pending.acknowledged(name.c_str()) &&
               !pending.blocked(name.c_str()) &&
               (out[0]==0 || name<out)) {
                if(name.size()>=cap) return PendingResult::InvalidId;
                strcpy(out,name.c_str());
            }
        }
        return out[0] ? pending.inspect(out) : PendingResult::Missing;
    }
    PendingResult load(const char* key,EventRecord& e,CameraFrame& image) override {
        ++loads; char json[cfg::PENDING_MAX_METADATA_BYTES+1]{}; size_t n=0;
        auto r=pending.readMetadata(key,json,sizeof(json),n);
        if(r!=PendingResult::Ok) return r;
        if(!PendingCodec::decode(json,key,e)) return PendingResult::Corrupt;
        if(e.image_status==ImageStatus::Error) return PendingResult::Ok;
        auto it=fs.files.find(std::string("/pending/")+key+".jpg");
        if(it==fs.files.end()) return PendingResult::Missing;
        image=CameraFrame::adopt(it->second.data(),it->second.size(),this,nullptr,release);
        return PendingResult::Ok;
    }
    PendingResult acknowledge(const char* key,StorageProvider p) override {
        ++acks; return ackFailure ? PendingResult::WriteFailed : pending.acknowledge(key,p);
    }
    PendingResult block(const char* key) override { return pending.block(key); }
};
void setUp() { frame_releases=0; }
void tearDown() {}

void test_firebase_success_stops_chain() {
    FakeCloud f(StorageProvider::Firebase),s(StorageProvider::Supabase); Repo repo;
    f.replies={committed(StorageProvider::Firebase)};
    SyncManager mgr(f,s,repo); auto e=event(); auto image=frame();
    auto r=mgr.deliver(e,&image,settings());
    TEST_ASSERT_EQUAL(SyncDisposition::Synced,r.disposition);
    TEST_ASSERT_EQUAL(SyncStatus::Synced,e.sync_status);
    TEST_ASSERT_EQUAL(StorageProvider::Firebase,e.storage_provider);
    TEST_ASSERT_EQUAL(1,f.calls); TEST_ASSERT_EQUAL(0,s.calls); TEST_ASSERT_EQUAL(0,repo.saves);
}
void test_fallback_supabase_same_id() {
    FakeCloud f(StorageProvider::Firebase),s(StorageProvider::Supabase); Repo repo;
    f.replies={error(StorageProvider::Firebase)}; s.replies={committed(StorageProvider::Supabase)};
    SyncManager mgr(f,s,repo); auto e=event(); auto image=frame();
    auto r=mgr.deliver(e,&image,settings());
    TEST_ASSERT_EQUAL(SyncDisposition::Synced,r.disposition);
    TEST_ASSERT_EQUAL(StorageProvider::Supabase,r.committed_provider);
    TEST_ASSERT_EQUAL_STRING(f.ids[0].c_str(),s.ids[0].c_str());
    TEST_ASSERT_EQUAL(0,repo.saves);
}
void test_cloud_errors_save_ready_and_replay_ack() {
    FakeCloud f(StorageProvider::Firebase),s(StorageProvider::Supabase); Repo repo;
    f.replies={error(StorageProvider::Firebase),committed(StorageProvider::Firebase)};
    s.replies={error(StorageProvider::Supabase)};
    SyncManager mgr(f,s,repo); auto e=event(); auto image=frame();
    auto first=mgr.deliver(e,&image,settings());
    TEST_ASSERT_EQUAL(SyncDisposition::Pending,first.disposition);
    TEST_ASSERT_EQUAL(SyncStatus::Pending,e.sync_status);
    TEST_ASSERT_TRUE(e.prior_cloud_unverified);
    TEST_ASSERT_TRUE(repo.fs.exists((std::string("/pending/")+id+".ready").c_str()));
    TEST_ASSERT_EQUAL(PendingResult::Ok,repo.pending.inspect(id));
    auto replay=mgr.replayOne(1000,0,settings());
    TEST_ASSERT_EQUAL(SyncDisposition::Synced,replay.disposition);
    TEST_ASSERT_EQUAL(PendingResult::Ok,replay.pending);
    TEST_ASSERT_TRUE(repo.pending.acknowledged(id));
    TEST_ASSERT_TRUE(repo.fs.exists((std::string("/pending/")+id+".ready").c_str()));
    TEST_ASSERT_EQUAL_STRING(f.ids[0].c_str(),f.ids[1].c_str());
}
void test_offline_pending_and_unprovisioned_degraded() {
    FakeCloud f(StorageProvider::Firebase),s(StorageProvider::Supabase); Repo repo;
    SyncManager mgr(f,s,repo); auto e=event(ImageStatus::Error);
    auto r=mgr.deliver(e,nullptr,settings(false));
    TEST_ASSERT_EQUAL(SyncDisposition::Pending,r.disposition);
    TEST_ASSERT_FALSE(repo.fs.exists((std::string("/pending/")+id+".jpg").c_str()));
    TEST_ASSERT_EQUAL(0,f.calls); TEST_ASSERT_EQUAL(0,s.calls);
    auto other=event(); SyncSettings empty{};
    auto no=mgr.deliver(other,nullptr,empty);
    TEST_ASSERT_EQUAL(SyncDisposition::Unprovisioned,no.disposition);
    TEST_ASSERT_EQUAL(1,repo.saves);
}
void test_terminal_400_stops_failover() {
    FakeCloud f(StorageProvider::Firebase),s(StorageProvider::Supabase); Repo repo;
    f.replies={error(StorageProvider::Firebase,HttpError::BadRequest,400)};
    SyncManager mgr(f,s,repo); auto e=event(); auto image=frame();
    auto r=mgr.deliver(e,&image,settings());
    TEST_ASSERT_EQUAL(SyncDisposition::Failed,r.disposition);
    TEST_ASSERT_EQUAL(0,s.calls); TEST_ASSERT_EQUAL(0,repo.saves);
}
void test_auth_failure_fails_over_without_hot_retry() {
    FakeCloud f(StorageProvider::Firebase),s(StorageProvider::Supabase); Repo repo;
    f.replies={error(StorageProvider::Firebase,HttpError::Unauthorized,401)};
    s.replies={committed(StorageProvider::Supabase)};
    SyncManager mgr(f,s,repo); auto e=event(); auto image=frame();
    auto r=mgr.deliver(e,&image,settings());
    TEST_ASSERT_EQUAL(SyncDisposition::Synced,r.disposition);
    TEST_ASSERT_EQUAL(1,f.calls); TEST_ASSERT_EQUAL(1,s.calls);
}
void test_partial_image_and_sd_failure_not_safe() {
    FakeCloud f(StorageProvider::Firebase),s(StorageProvider::Supabase); Repo repo;
    CloudResult partial=error(StorageProvider::Firebase);
    partial.outcome=CloudOutcome::PartialImage; partial.image_committed=true;
    f.replies={partial}; s.replies={error(StorageProvider::Supabase)};
    repo.fs.capacity=4;
    SyncManager mgr(f,s,repo); auto e=event(); auto image=frame();
    auto r=mgr.deliver(e,&image,settings());
    TEST_ASSERT_EQUAL(SyncDisposition::Failed,r.disposition);
    TEST_ASSERT_TRUE(r.partial_cloud_commit);
    TEST_ASSERT_TRUE(e.prior_cloud_partial);
    TEST_ASSERT_EQUAL(PendingResult::NoSpace,r.pending);
    TEST_ASSERT_FALSE(repo.fs.exists((std::string("/pending/")+id+".ready").c_str()));
}
void test_lost_ack_then_retry_same_id() {
    FakeCloud f(StorageProvider::Firebase),s(StorageProvider::Supabase); Repo repo;
    f.replies={error(StorageProvider::Firebase,HttpError::ReadTimeout,0),
               committed(StorageProvider::Firebase)};
    s.replies={error(StorageProvider::Supabase),error(StorageProvider::Supabase)};
    SyncManager mgr(f,s,repo); auto e=event(); auto image=frame();
    TEST_ASSERT_EQUAL(SyncDisposition::Pending,mgr.deliver(e,&image,settings()).disposition);
    auto r=mgr.replayOne(2000,0,settings());
    TEST_ASSERT_EQUAL(SyncDisposition::Synced,r.disposition);
    TEST_ASSERT_EQUAL_STRING(f.ids[0].c_str(),f.ids[1].c_str());
    TEST_ASSERT_TRUE(repo.pending.acknowledged(id));
}
void test_local_ack_failure_keeps_pending() {
    FakeCloud f(StorageProvider::Firebase),s(StorageProvider::Supabase); Repo repo;
    f.replies={committed(StorageProvider::Firebase)};
    repo.ackFailure=true;
    SyncManager mgr(f,s,repo); auto e=event(); auto image=frame();
    TEST_ASSERT_EQUAL(PendingResult::Ok,repo.save(e,&image,"SD001"));
    auto r=mgr.replayOne(3000,0,settings());
    TEST_ASSERT_EQUAL(SyncDisposition::LocalAckFailed,r.disposition);
    TEST_ASSERT_FALSE(repo.pending.acknowledged(id));
    TEST_ASSERT_EQUAL(PendingResult::Ok,repo.pending.inspect(id));
}
void test_corrupt_pending_does_not_call_cloud() {
    FakeCloud f(StorageProvider::Firebase),s(StorageProvider::Supabase); Repo repo;
    SyncManager mgr(f,s,repo); auto e=event(); auto image=frame();
    TEST_ASSERT_EQUAL(PendingResult::Ok,repo.save(e,&image,"SD001"));
    repo.fs.files.erase(std::string("/pending/")+id+".jpg");
    auto r=mgr.replayOne(4000,0,settings());
    TEST_ASSERT_EQUAL(SyncDisposition::ReplayInvalid,r.disposition);
    TEST_ASSERT_EQUAL(0,f.calls); TEST_ASSERT_EQUAL(0,s.calls);
}
void test_retry_after_rollover_and_one_per_cycle() {
    FakeCloud f(StorageProvider::Firebase),s(StorageProvider::Supabase); Repo repo;
    CloudResult rate=error(StorageProvider::Firebase,HttpError::RateLimited,429);
    rate.image_http.retry_after_sec=12;
    f.replies={rate}; s.replies={error(StorageProvider::Supabase)};
    SyncManager mgr(f,s,repo); auto e=event(); auto image=frame();
    TEST_ASSERT_EQUAL(PendingResult::Ok,repo.save(e,&image,"SD001"));
    auto first=mgr.replayOne(0xfffffff0U,0,settings());
    TEST_ASSERT_EQUAL(SyncDisposition::Unverified,first.disposition);
    TEST_ASSERT_EQUAL_UINT32(12000,mgr.replayDelayMs());
    TEST_ASSERT_EQUAL(SyncDisposition::ReplayNotDue,
        mgr.replayOne(0xfffffff0U+11999U,0,settings()).disposition);
    TEST_ASSERT_EQUAL(SyncDisposition::ReplayEmpty,
        mgr.replayOne(0xfffffff0U+12000U,0,settings()).disposition);
    TEST_ASSERT_EQUAL(1,f.calls);
}
void test_pending_codec_rejects_oversize_and_bad_timestamp() {
    auto e=event(ImageStatus::Error); char out[cfg::PENDING_MAX_METADATA_BYTES+1]{}; size_t n=0;
    TEST_ASSERT_TRUE(PendingCodec::encode(e,"SD001",out,sizeof(out),n));
    EventRecord decoded;
    TEST_ASSERT_TRUE(PendingCodec::decode(out,id,decoded));
    TEST_ASSERT_FALSE(decoded.time_valid); TEST_ASSERT_EQUAL_STRING(id,decoded.event_id);
    TEST_ASSERT_FALSE(decoded.prior_cloud_partial);
    TEST_ASSERT_FALSE(PendingCodec::encode(e,"SD001",out,20,n));
    e.time_valid=false; strcpy(e.timestamp_utc,"2026-12-03T00:00:00Z");
    TEST_ASSERT_FALSE(PendingCodec::encode(e,"SD001",out,sizeof(out),n));
}

void test_terminal_replay_is_blocked_without_deleting_ready() {
    FakeCloud f(StorageProvider::Firebase),s(StorageProvider::Supabase); Repo repo;
    f.replies={error(StorageProvider::Firebase,HttpError::BadRequest,400)};
    SyncManager mgr(f,s,repo); auto e=event(); auto image=frame();
    TEST_ASSERT_EQUAL(PendingResult::Ok,repo.save(e,&image,"SD001"));
    auto r=mgr.replayOne(5000,0,settings());
    TEST_ASSERT_EQUAL(SyncDisposition::Failed,r.disposition);
    TEST_ASSERT_EQUAL(PendingResult::Ok,r.pending);
    TEST_ASSERT_TRUE(repo.pending.blocked(id));
    TEST_ASSERT_TRUE(repo.fs.exists((std::string("/pending/")+id+".ready").c_str()));
    TEST_ASSERT_EQUAL(0,s.calls);
    TEST_ASSERT_EQUAL(SyncDisposition::ReplayEmpty,mgr.replayOne(10000,0,settings()).disposition);
    TEST_ASSERT_EQUAL(1,f.calls);
}

void test_metadata_400_after_image_does_not_fail_over() {
    FakeCloud f(StorageProvider::Firebase),s(StorageProvider::Supabase); Repo repo;
    CloudResult bad=error(StorageProvider::Firebase,HttpError::AckUnverified,200);
    bad.outcome=CloudOutcome::PartialImage; bad.image_committed=true;
    bad.metadata_http.error=HttpError::BadRequest; bad.metadata_http.status=400;
    f.replies={bad};
    SyncManager mgr(f,s,repo); auto e=event(); auto image=frame();
    auto r=mgr.deliver(e,&image,settings());
    TEST_ASSERT_EQUAL(SyncDisposition::Failed,r.disposition);
    TEST_ASSERT_TRUE(r.partial_cloud_commit);
    TEST_ASSERT_EQUAL(0,s.calls); TEST_ASSERT_EQUAL(0,repo.saves);
}

void test_invalid_cloud_configuration_is_degraded_not_fake_failure() {
    FakeCloud f(StorageProvider::Firebase),s(StorageProvider::Supabase); Repo repo;
    SyncManager mgr(f,s,repo); auto e=event(); auto image=frame();
    SyncSettings cfg=settings();
    cfg.firebase.host="bad host"; cfg.supabase.root_ca=nullptr;
    auto r=mgr.deliver(e,&image,cfg);
    TEST_ASSERT_EQUAL(SyncDisposition::Unprovisioned,r.disposition);
    TEST_ASSERT_EQUAL(0,f.calls); TEST_ASSERT_EQUAL(0,s.calls);
    TEST_ASSERT_EQUAL(0,repo.saves);
}

void test_corrupt_pending_before_valid_record_does_not_starve_replay() {
    FakeCloud f(StorageProvider::Firebase), s(StorageProvider::Supabase); Repo repo;
    SyncManager mgr(f, s, repo);
    auto first = event();
    auto second = event();
    strcpy(first.event_id, "SD001-00000000-0000-4000-8000-000000000001");
    strcpy(second.event_id, "SD001-00000000-0000-4000-8000-000000000002");
    auto firstImage = frame(); auto secondImage = frame();
    TEST_ASSERT_EQUAL(PendingResult::Ok, repo.save(first, &firstImage, "SD001"));
    TEST_ASSERT_EQUAL(PendingResult::Ok, repo.save(second, &secondImage, "SD001"));
    repo.fs.files[std::string("/pending/") + first.event_id + ".jpg"].back() = 0;
    f.replies = {committed(StorageProvider::Firebase)};
    TEST_ASSERT_EQUAL(SyncDisposition::ReplayInvalid, mgr.replayOne(1000, 0, settings()).disposition);
    TEST_ASSERT_EQUAL(0, f.calls);
    const uint32_t due = 1000 + cfg::PENDING_SCAN_INTERVAL_MS;
    TEST_ASSERT_EQUAL(SyncDisposition::Synced, mgr.replayOne(due, 0, settings()).disposition);
    TEST_ASSERT_EQUAL(1, f.calls);
    TEST_ASSERT_EQUAL_STRING(second.event_id, f.ids[0].c_str());
    TEST_ASSERT_TRUE(repo.pending.acknowledged(second.event_id));
    TEST_ASSERT_FALSE(repo.pending.acknowledged(first.event_id));
}

void test_90_alternating_cloud_outcomes_keep_failover_order() {
    FakeCloud f(StorageProvider::Firebase), s(StorageProvider::Supabase); Repo repo;
    SyncManager mgr(f, s, repo);
    for (unsigned i = 0; i < 90; ++i) {
        auto current = event();
        snprintf(current.event_id, sizeof(current.event_id), "SD001-STRESS-%03u", i);
        auto image = frame();
        const int fBefore = f.calls, sBefore = s.calls, saveBefore = repo.saves;
        f.replies.push_back(i % 3 == 0 ? committed(StorageProvider::Firebase)
                                      : error(StorageProvider::Firebase));
        if (i % 3 != 0)
            s.replies.push_back(i % 3 == 1 ? committed(StorageProvider::Supabase)
                                          : error(StorageProvider::Supabase));
        const SyncResult result = mgr.deliver(current, &image, settings());
        TEST_ASSERT_EQUAL(fBefore + 1, f.calls);
        TEST_ASSERT_EQUAL(sBefore + (i % 3 != 0), s.calls);
        TEST_ASSERT_EQUAL(saveBefore + (i % 3 == 2), repo.saves);
        TEST_ASSERT_EQUAL(i % 3 == 2 ? SyncDisposition::Pending : SyncDisposition::Synced,
                          result.disposition);
        if (i % 3 == 2) TEST_ASSERT_EQUAL(PendingResult::Ok, repo.pending.inspect(current.event_id));
    }
    TEST_ASSERT_EQUAL(30, mgr.counters().new_pending);
    TEST_ASSERT_EQUAL(60, mgr.counters().new_synced);
}

void test_partial_local_ack_marker_recovers_after_valid_cloud_retry() {
    FakeCloud f(StorageProvider::Firebase), s(StorageProvider::Supabase); Repo repo;
    SyncManager mgr(f, s, repo);
    auto current = event(); auto image = frame();
    TEST_ASSERT_EQUAL(PendingResult::Ok, repo.save(current, &image, "SD001"));
    f.replies = {committed(StorageProvider::Firebase), committed(StorageProvider::Firebase)};
    repo.fs.failWrite = repo.fs.writes + 1; // Inject interrupted .ack.tmp write.
    const SyncResult first = mgr.replayOne(1000, 0, settings());
    TEST_ASSERT_EQUAL(SyncDisposition::LocalAckFailed, first.disposition);
    TEST_ASSERT_EQUAL(PendingResult::WriteFailed, first.pending);
    TEST_ASSERT_FALSE(repo.pending.acknowledged(id));
    TEST_ASSERT_EQUAL(PendingResult::Ok, repo.pending.inspect(id));
    TEST_ASSERT_EQUAL(SyncDisposition::ReplayEmpty,
                      mgr.replayOne(1000 + mgr.replayDelayMs(), 0, settings()).disposition);
    const SyncResult retry = mgr.replayOne(1000 + mgr.replayDelayMs() +
                                           cfg::PENDING_SCAN_INTERVAL_MS, 0, settings());
    TEST_ASSERT_EQUAL(SyncDisposition::Synced, retry.disposition);
    TEST_ASSERT_EQUAL(PendingResult::Ok, retry.pending);
    TEST_ASSERT_EQUAL(2, f.calls); // Cloud commit retried with the same event ID.
    TEST_ASSERT_EQUAL_STRING(f.ids[0].c_str(), f.ids[1].c_str());
    TEST_ASSERT_TRUE(repo.pending.acknowledged(id));
    TEST_ASSERT_EQUAL(PendingResult::Ok, repo.pending.inspect(id));
    TEST_ASSERT_TRUE(repo.fs.exists((std::string("/pending/") + id + ".ack.tmp.bad0").c_str()));
}

int main(int,char**) {
    UNITY_BEGIN();
    RUN_TEST(test_firebase_success_stops_chain);
    RUN_TEST(test_fallback_supabase_same_id);
    RUN_TEST(test_cloud_errors_save_ready_and_replay_ack);
    RUN_TEST(test_offline_pending_and_unprovisioned_degraded);
    RUN_TEST(test_terminal_400_stops_failover);
    RUN_TEST(test_auth_failure_fails_over_without_hot_retry);
    RUN_TEST(test_partial_image_and_sd_failure_not_safe);
    RUN_TEST(test_lost_ack_then_retry_same_id);
    RUN_TEST(test_local_ack_failure_keeps_pending);
    RUN_TEST(test_corrupt_pending_does_not_call_cloud);
    RUN_TEST(test_retry_after_rollover_and_one_per_cycle);
    RUN_TEST(test_pending_codec_rejects_oversize_and_bad_timestamp);
    RUN_TEST(test_terminal_replay_is_blocked_without_deleting_ready);
    RUN_TEST(test_metadata_400_after_image_does_not_fail_over);
    RUN_TEST(test_invalid_cloud_configuration_is_degraded_not_fake_failure);
    RUN_TEST(test_corrupt_pending_before_valid_record_does_not_starve_replay);
    RUN_TEST(test_90_alternating_cloud_outcomes_keep_failover_order);
    RUN_TEST(test_partial_local_ack_marker_recovers_after_valid_cloud_retry);
    return UNITY_END();
}
