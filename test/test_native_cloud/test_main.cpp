#include <unity.h>
#include <ArduinoJson.h>
#include <string>
#include <vector>
#include <string.h>
#include "config.h"
#include "cloud/FirebaseService.h"
#include "cloud/SupabaseService.h"
#include "cloud/CloudEndpointPath.h"

using namespace snapdoor;

static const char* eid = "SD001-00000000-0000-4000-8000-000000000001";
static const char* pem = "-----BEGIN CERTIFICATE-----\nFAKE\n-----END CERTIFICATE-----";
static CloudEndpoint endpoint() { return {"primary.example.org", pem, "device-token", "SD001"}; }
static EventRecord event(ImageStatus status=ImageStatus::Ok) {
    EventRecord e;
    strcpy(e.event_id,eid); strcpy(e.boot_id,"B-0000000000000001");
    e.type=EventType::DoorOpen; e.door=DoorState::Open;
    e.config={ArmMode::Armed,true,30,true,7};
    e.image_status=status; e.capture_requested=status==ImageStatus::Ok;
    e.buzzer_requested=true; e.confirmed_ms=1234; e.observed_ms=1200;
    return e;
}
static const uint8_t jpeg[]={0xFF,0xD8,0x22,0xFF,0xD9};
static int releases=0;
static void release(void*,void*) { ++releases; }
static CameraFrame frame() { return CameraFrame::adopt(jpeg,sizeof(jpeg),(void*)jpeg,nullptr,release); }

struct Reply { HttpError error; int status; std::string json; uint32_t retry=0; };
struct FakeHttp : IHttpTransport {
    std::vector<Reply> replies;
    size_t step=0;
    std::vector<std::string> paths, payloads;
    std::vector<BodyType> types;
    HttpResult request(const HttpRequest& req,char* response,size_t capacity,bool wifi,bool time) override {
        TEST_ASSERT_TRUE(wifi); TEST_ASSERT_TRUE(time);
        TEST_ASSERT_TRUE(step<replies.size());
        paths.emplace_back(req.path); types.push_back(req.body_type);
        payloads.emplace_back(req.body ? reinterpret_cast<const char*>(req.body) : "",req.body_length);
        const Reply& r=replies[step++];
        TEST_ASSERT_TRUE(r.json.size()<capacity);
        memcpy(response,r.json.c_str(),r.json.size()+1);
        HttpResult out; out.error=r.error; out.status=r.status;
        out.response_length=r.json.size(); out.retry_after_sec=r.retry;
        return out;
    }
};
static Reply imageAck(const char* provider="firebase",const char* id=eid,bool committed=true,bool duplicate=false) {
    std::string s="{\"event_id\":\""+std::string(id)+"\",\"object_path\":\"events/"+std::string(id)+".jpg\",\"provider\":\""+provider+"\",\"committed\":"+(committed?"true":"false")+",\"duplicate\":"+(duplicate?"true":"false")+"}";
    return {HttpError::AckUnverified,200,s};
}
static Reply metaAck(const char* provider="firebase",const char* id=eid,bool committed=true,bool imageCommitted=true,bool created=true) {
    std::string s="{\"event_id\":\""+std::string(id)+"\",\"provider\":\""+provider+"\",\"committed\":"+(committed?"true":"false")+",\"image_committed\":"+(imageCommitted?"true":"false")+",\"created\":"+(created?"true":"false")+"}";
    return {HttpError::AckUnverified,200,s};
}

static void test_firebase_full_ack_and_serialization() {
    FakeHttp http; http.replies={imageAck(),metaAck()};
    FirebaseService svc(http); auto e=event(); CameraFrame f=frame();
    CloudResult r=svc.send(e,&f,endpoint(),true,true);
    TEST_ASSERT_EQUAL(CloudOutcome::Committed,r.outcome);
    TEST_ASSERT_EQUAL(StorageProvider::Firebase,r.provider);
    TEST_ASSERT_TRUE(r.image_committed && r.metadata_committed);
    TEST_ASSERT_EQUAL(2,http.step);
    TEST_ASSERT_EQUAL(BodyType::Jpeg,http.types[0]);
    TEST_ASSERT_EQUAL(BodyType::Json,http.types[1]);
    TEST_ASSERT_EQUAL(sizeof(jpeg),http.payloads[0].size());
    TEST_ASSERT_EQUAL_MEMORY(jpeg,http.payloads[0].data(),sizeof(jpeg));
    JsonDocument doc; TEST_ASSERT_FALSE(deserializeJson(doc,http.payloads[1]));
    TEST_ASSERT_EQUAL_STRING(eid,doc["event_id"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("SD001",doc["device_id"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("firebase",doc["storage_provider"].as<const char*>());
    TEST_ASSERT_TRUE(doc["timestamp"].isNull());
    TEST_ASSERT_FALSE(doc["time_valid"].as<bool>());
    TEST_ASSERT_EQUAL_STRING("NEW",doc["sync_status"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("events/SD001-00000000-0000-4000-8000-000000000001.jpg",doc["image_path"].as<const char*>());
    TEST_ASSERT_TRUE(f.valid()); f.reset(); TEST_ASSERT_EQUAL(1,releases);
}

static void test_supabase_independent_ack() {
    FakeHttp http; http.replies={imageAck("supabase"),metaAck("supabase")};
    SupabaseService svc(http); CloudEndpoint ep=endpoint(); ep.host="secondary.example.org";
    auto e=event(); CameraFrame f=frame();
    CloudResult r=svc.send(e,&f,ep,true,true);
    TEST_ASSERT_EQUAL(CloudOutcome::Committed,r.outcome);
    TEST_ASSERT_EQUAL(StorageProvider::Supabase,r.provider);
    TEST_ASSERT_EQUAL(2,http.step);
}

static void test_partial_image_metadata_failure_and_retry_id() {
    FakeHttp http; http.replies={imageAck(),{HttpError::ServerError,503,"{}"},imageAck("firebase",eid,true,true),metaAck("firebase",eid,true,true,false)};
    FirebaseService svc(http); auto e=event(); CameraFrame f=frame();
    CloudResult first=svc.send(e,&f,endpoint(),true,true);
    TEST_ASSERT_EQUAL(CloudOutcome::PartialImage,first.outcome);
    TEST_ASSERT_TRUE(first.image_committed); TEST_ASSERT_FALSE(first.metadata_committed);
    CloudResult second=svc.send(e,&f,endpoint(),true,true);
    TEST_ASSERT_EQUAL(CloudOutcome::Committed,second.outcome);
    TEST_ASSERT_TRUE(second.duplicate);
    TEST_ASSERT_EQUAL_STRING(http.paths[0].c_str(),http.paths[2].c_str());
    TEST_ASSERT_EQUAL_STRING(http.paths[1].c_str(),http.paths[3].c_str());
}

static void test_missing_wrong_ack_and_2xx_not_success() {
    FakeHttp http; http.replies={{HttpError::AckUnverified,200,"{}"},imageAck("firebase","OTHER-1"),imageAck("supabase"),imageAck("firebase",eid,false)};
    FirebaseService svc(http); auto e=event(); CameraFrame f=frame();
    for(int i=0;i<4;++i) {
        CloudResult r=svc.send(e,&f,endpoint(),true,true);
        TEST_ASSERT_EQUAL(CloudOutcome::Unverified,r.outcome);
        TEST_ASSERT_EQUAL(CloudError::ImageAck,r.error);
    }
    TEST_ASSERT_EQUAL(4,http.step);
}

static void test_metadata_ack_missing_or_image_not_committed() {
    FakeHttp http; http.replies={imageAck(),{HttpError::AckUnverified,200,"{}"},imageAck(),metaAck("firebase",eid,true,false)};
    FirebaseService svc(http); auto e=event(); CameraFrame f=frame();
    for(int i=0;i<2;++i) {
        CloudResult r=svc.send(e,&f,endpoint(),true,true);
        TEST_ASSERT_EQUAL(CloudOutcome::PartialImage,r.outcome);
        TEST_ASSERT_EQUAL(CloudError::MetadataAck,r.error);
    }
}

static void test_metadata_only_camera_error() {
    FakeHttp http; http.replies={metaAck("firebase",eid,true,false)};
    FirebaseService svc(http); auto e=event(ImageStatus::Error);
    CloudResult r=svc.send(e,nullptr,endpoint(),true,true);
    TEST_ASSERT_EQUAL(CloudOutcome::Committed,r.outcome);
    TEST_ASSERT_EQUAL(1,http.step);
    JsonDocument doc; TEST_ASSERT_FALSE(deserializeJson(doc,http.payloads[0]));
    TEST_ASSERT_EQUAL_STRING("ERROR",doc["image_status"].as<const char*>());
    TEST_ASSERT_TRUE(doc["image_path"].isNull());
}

static void test_auth_409_413_429_5xx_and_lost_ack() {
    const HttpError errors[]={HttpError::Unauthorized,HttpError::Forbidden,HttpError::Conflict,HttpError::PayloadTooLarge,HttpError::RateLimited,HttpError::ServerError,HttpError::ReadTimeout};
    const int status[]={401,403,409,413,429,503,0};
    FakeHttp http; for(int i=0;i<7;++i) http.replies.push_back({errors[i],status[i],"{}",i==4?12U:0U});
    FirebaseService svc(http); auto e=event(); CameraFrame f=frame();
    for(int i=0;i<7;++i) {
        CloudResult r=svc.send(e,&f,endpoint(),true,true);
        TEST_ASSERT_EQUAL(CloudOutcome::Unverified,r.outcome);
        TEST_ASSERT_EQUAL(errors[i],r.image_http.error);
        TEST_ASSERT_EQUAL(i==4?12U:0U,r.image_http.retry_after_sec);
    }
    TEST_ASSERT_EQUAL(7,http.step);
}

static void test_unconfigured_identity_time_and_image_rejected() {
    FakeHttp http; FirebaseService svc(http); auto e=event(); CameraFrame f=frame();
    CloudEndpoint ep=endpoint(); ep.root_ca=nullptr;
    TEST_ASSERT_EQUAL(CloudOutcome::NotConfigured,svc.send(e,&f,ep,true,true).outcome);
    ep=endpoint(); ep.device_id="OTHER";
    TEST_ASSERT_EQUAL(CloudOutcome::NotConfigured,svc.send(e,&f,ep,true,true).outcome);
    ep=endpoint(); ep.device_token=nullptr;
    TEST_ASSERT_EQUAL(CloudOutcome::NotConfigured,svc.send(e,&f,ep,true,true).outcome);
    ep=endpoint(); ep.host=nullptr;
    TEST_ASSERT_EQUAL(CloudOutcome::NotConfigured,svc.send(e,&f,ep,true,true).outcome);
    ep=endpoint();
    TEST_ASSERT_EQUAL(HttpError::TimeInvalid,svc.send(e,&f,ep,true,false).metadata_http.error);
    TEST_ASSERT_EQUAL(HttpError::WifiUnavailable,svc.send(e,&f,ep,false,true).metadata_http.error);
    TEST_ASSERT_EQUAL(CloudOutcome::InvalidEvent,svc.send(e,nullptr,ep,true,true).outcome);
    TEST_ASSERT_EQUAL(0,http.step);
}

static void test_bad_jpeg_and_event_timestamp_validation() {
    FakeHttp http; FirebaseService svc(http); auto e=event();
    static const uint8_t bad[]={1,2,3,4};
    CameraFrame f=CameraFrame::adopt(bad,sizeof(bad),(void*)bad,nullptr,release);
    TEST_ASSERT_EQUAL(CloudError::InvalidImage,svc.send(e,&f,endpoint(),true,true).error);
    std::vector<uint8_t> oversized(cfg::CAMERA_MAX_JPEG_BYTES+1,0);
    oversized.front()=0xff; oversized[1]=0xd8;
    oversized[oversized.size()-2]=0xff; oversized.back()=0xd9;
    CameraFrame large=CameraFrame::adopt(oversized.data(),oversized.size(),oversized.data(),nullptr,release);
    TEST_ASSERT_EQUAL(CloudError::InvalidImage,svc.send(e,&large,endpoint(),true,true).error);
    char out[2049]{}; size_t len=0;
    e.image_status=ImageStatus::Error; e.time_valid=false;
    strcpy(e.timestamp_utc,"2026-12-03T12:00:00Z");
    TEST_ASSERT_FALSE(CloudAdapter::serializeMetadata(e,"SD001",StorageProvider::Firebase,nullptr,out,sizeof(out),len));
    e.time_valid=true;
    TEST_ASSERT_TRUE(CloudAdapter::serializeMetadata(e,"SD001",StorageProvider::Firebase,nullptr,out,sizeof(out),len));
    JsonDocument doc; TEST_ASSERT_FALSE(deserializeJson(doc,out));
    TEST_ASSERT_EQUAL_STRING("2026-12-03T12:00:00Z",doc["timestamp"].as<const char*>());
}

static void test_https_base_url_parser_rejects_unsafe_authority_and_path() {
    char host[96]{}, path[96]{};
    TEST_ASSERT_TRUE(parseCloudHttpsBaseUrl(
        "https://ingress.example.org/functions/v1/snapdoor-ingress",
        host, sizeof(host), path, sizeof(path)));
    TEST_ASSERT_EQUAL_STRING("ingress.example.org", host);
    TEST_ASSERT_EQUAL_STRING("/functions/v1/snapdoor-ingress", path);
    TEST_ASSERT_FALSE(parseCloudHttpsBaseUrl("http://ingress.example.org",host,sizeof(host),path,sizeof(path)));
    TEST_ASSERT_FALSE(parseCloudHttpsBaseUrl("https://user@ingress.example.org",host,sizeof(host),path,sizeof(path)));
    TEST_ASSERT_FALSE(parseCloudHttpsBaseUrl("https://ingress.example.org:443/api",host,sizeof(host),path,sizeof(path)));
    TEST_ASSERT_FALSE(parseCloudHttpsBaseUrl("https://ingress.example.org/a/../b",host,sizeof(host),path,sizeof(path)));
    TEST_ASSERT_FALSE(parseCloudHttpsBaseUrl("https://ingress.example.org/a%2fb",host,sizeof(host),path,sizeof(path)));
    TEST_ASSERT_FALSE(parseCloudHttpsBaseUrl("https://ingress.example.org/a?token=x",host,sizeof(host),path,sizeof(path)));
    TEST_ASSERT_EQUAL_STRING("",host);
    TEST_ASSERT_EQUAL_STRING("",path);
}

static void test_cloud_prefix_preserves_ack_and_rejects_traversal() {
    FakeHttp http; http.replies={imageAck(),metaAck()};
    FirebaseService svc(http); auto e=event(); CameraFrame f=frame();
    CloudEndpoint ep=endpoint(); ep.base_path="/functions/v1/snapdoor-ingress";
    TEST_ASSERT_EQUAL(CloudOutcome::Committed,svc.send(e,&f,ep,true,true).outcome);
    TEST_ASSERT_EQUAL_STRING("/functions/v1/snapdoor-ingress/api/events/SD001-00000000-0000-4000-8000-000000000001/image",http.paths[0].c_str());
    TEST_ASSERT_EQUAL_STRING("/functions/v1/snapdoor-ingress/api/events/SD001-00000000-0000-4000-8000-000000000001",http.paths[1].c_str());
    ep.base_path="/a/../b";
    TEST_ASSERT_EQUAL(CloudOutcome::NotConfigured,svc.send(e,&f,ep,true,true).outcome);
    TEST_ASSERT_EQUAL(2,http.step);
}

int main(int,char**) {
    UNITY_BEGIN();
    RUN_TEST(test_firebase_full_ack_and_serialization);
    RUN_TEST(test_supabase_independent_ack);
    RUN_TEST(test_partial_image_metadata_failure_and_retry_id);
    RUN_TEST(test_missing_wrong_ack_and_2xx_not_success);
    RUN_TEST(test_metadata_ack_missing_or_image_not_committed);
    RUN_TEST(test_metadata_only_camera_error);
    RUN_TEST(test_auth_409_413_429_5xx_and_lost_ack);
    RUN_TEST(test_unconfigured_identity_time_and_image_rejected);
    RUN_TEST(test_bad_jpeg_and_event_timestamp_validation);
    RUN_TEST(test_https_base_url_parser_rejects_unsafe_authority_and_path);
    RUN_TEST(test_cloud_prefix_preserves_ack_and_rejects_traversal);
    return UNITY_END();
}
