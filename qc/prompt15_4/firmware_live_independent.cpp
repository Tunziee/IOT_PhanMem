#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include "cloud/CloudEndpointPath.h"
#include "services/LiveCaptureCredit.h"
#include "services/LiveFrameSlot.h"
#include "services/LiveSendPolicy.h"

using namespace snapdoor;

static int failed = 0;
static int total = 0;
static void check(const char* name, bool ok) {
    ++total;
    if (!ok) ++failed;
    std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
}

struct Allocator final : ILiveBufferAllocator {
    int allocations = 0;
    int releases = 0;
    uint8_t* allocate(size_t bytes) override { ++allocations; return new uint8_t[bytes]; }
    void release(uint8_t* memory) override { ++releases; delete[] memory; }
};

static void releaseCamera(void* context, void*) {
    ++*static_cast<int*>(context);
}

int main() {
    char host[128]{}, prefix[128]{};
    check("Cloud HTTPS base URL splits host and prefix",
          parseCloudHttpsBaseUrl("https://api.example.com/ingress/v1", host, sizeof(host),
                                 prefix, sizeof(prefix)) &&
          std::strcmp(host, "api.example.com") == 0 &&
          std::strcmp(prefix, "/ingress/v1") == 0);
    check("Cloud URL rejects plaintext", !parseCloudHttpsBaseUrl(
          "http://api.example.com/ingress", host, sizeof(host), prefix, sizeof(prefix)));
    check("Cloud URL rejects embedded credentials", !parseCloudHttpsBaseUrl(
          "https://user@api.example.com/ingress", host, sizeof(host), prefix, sizeof(prefix)));
    check("Cloud URL rejects explicit port", !parseCloudHttpsBaseUrl(
          "https://api.example.com:8443/ingress", host, sizeof(host), prefix, sizeof(prefix)));
    check("Cloud URL rejects traversal and encoded separator",
          !validCloudBasePath("/ingress/../events") &&
          !validCloudBasePath("/ingress%2fevents") && !validCloudBasePath("/ingress?x=1"));

    LiveCaptureCredit credit;
    check("Live capture credit rejects generation zero", !credit.request(0));
    check("Live capture credit holds one request", credit.request(17) &&
          !credit.request(18) && credit.take() == 17 && credit.pending() == 0);
    check("Live capture credit cancel clears pending", credit.request(19) &&
          (credit.cancel(), credit.pending() == 0));

    int writes = 0;
    uint32_t now = 100;
    const auto cancelResult = LiveSendPolicy::send("abcd", 4, now, [&]{return now;},
        []{return false;}, [&](const char*, size_t){++writes; return true;});
    check("Live send canceled before socket write",
          cancelResult == LiveSendResult::Canceled && writes == 0);
    const auto deadlineResult = LiveSendPolicy::send("abcd", 4, now, [&]{return now;},
        []{return true;}, [&](const char*, size_t){++writes; now += cfg::LIVE_FRAME_SEND_DEADLINE_MS; return true;});
    check("Live send notices deadline after socket write",
          deadlineResult == LiveSendResult::Deadline && writes == 1);
    now = 0xFFFFFFF0U;
    const uint32_t started = now;
    const auto rolloverResult = LiveSendPolicy::send("abcd", 4, started, [&]{return now;},
        []{return true;}, [&](const char*, size_t){now += cfg::LIVE_FRAME_SEND_DEADLINE_MS; return true;});
    check("Live send deadline survives millis rollover",
          rolloverResult == LiveSendResult::Deadline);

    Allocator allocator;
    LiveFrameSlot slot(allocator);
    check("Live slot allocates one bounded buffer", slot.begin(32) &&
          !slot.begin(32) && allocator.allocations == 1);
    uint8_t jpeg[] = {0xff, 0xd8, 1, 2, 0xff, 0xd9};
    int cameraReturns = 0;
    CameraFrame frame = CameraFrame::adopt(jpeg, sizeof(jpeg), jpeg,
                                            &cameraReturns, releaseCamera);
    check("Live slot copies JPEG and returns driver frame once",
          slot.publish(frame, 7, 7) == LiveSlotResult::Ready &&
          !frame.valid() && cameraReturns == 1);
    LiveFrameView view;
    check("Live sender receives copied JPEG", slot.take(7, view) &&
          view.size == sizeof(jpeg) && std::memcmp(view.data, jpeg, sizeof(jpeg)) == 0);
    slot.cancel(7);
    check("Cancel during send retains buffer until sender release",
          !slot.end() && allocator.releases == 0);
    slot.release();
    check("Sender release frees canceled buffer once",
          allocator.releases == 1 && slot.capacity() == 0 && slot.end() &&
          allocator.releases == 1);

    std::cout << "TOTAL " << (total - failed) << '/' << total << '\n';
    return failed ? 1 : 0;
}
