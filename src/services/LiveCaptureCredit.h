#pragma once
#include <atomic>
#include <stdint.h>

namespace snapdoor {

// One waiting frame request, never a queue of JPEGs or camera handles.
class LiveCaptureCredit {
public:
    bool request(uint32_t generation) {
        if (!generation) return false;
        uint32_t none = 0;
        return pending_.compare_exchange_strong(none, generation);
    }
    uint32_t take() { return pending_.exchange(0); }
    void cancel() { pending_.store(0); }
    uint32_t pending() const { return pending_.load(); }
private:
    std::atomic<uint32_t> pending_{0};
};

} // namespace snapdoor
