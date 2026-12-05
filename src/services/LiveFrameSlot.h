#pragma once
#include <stddef.h>
#include <stdint.h>
#include "hardware/CameraFrame.h"

namespace snapdoor {

class ILiveBufferAllocator {
public:
    virtual ~ILiveBufferAllocator() = default;
    virtual uint8_t* allocate(size_t bytes) = 0;
    virtual void release(uint8_t* memory) = 0;
};

enum class LiveSlotResult : uint8_t {
    Ready, NotAllocated, Busy, InvalidJpeg, TooLarge, StaleGeneration
};

struct LiveFrameView {
    const uint8_t* data = nullptr;
    size_t size = 0;
    uint32_t generation = 0;
};

// Caller serializes access. A sender owns the view until release(); cancel/end
// never free a buffer being read. publish() always returns the camera framebuffer.
class LiveFrameSlot {
public:
    explicit LiveFrameSlot(ILiveBufferAllocator& allocator) : allocator_(allocator) {}
    ~LiveFrameSlot() { end(); }
    LiveFrameSlot(const LiveFrameSlot&) = delete;
    LiveFrameSlot& operator=(const LiveFrameSlot&) = delete;
    bool begin(size_t capacity);
    bool end();
    LiveSlotResult publish(CameraFrame& frame, uint32_t generation,
                           uint32_t currentGeneration);
    bool take(uint32_t currentGeneration, LiveFrameView& out);
    void release();
    void cancel(uint32_t generation);
    bool busy() const { return state_ != State::Empty; }
    size_t capacity() const { return capacity_; }
    uint32_t drops() const { return drops_; }
private:
    enum class State : uint8_t { Empty, Ready, Sending };
    ILiveBufferAllocator& allocator_;
    uint8_t* buffer_ = nullptr;
    size_t capacity_ = 0, length_ = 0;
    uint32_t generation_ = 0, drops_ = 0;
    State state_ = State::Empty;
    bool canceled_ = false;
};

} // namespace snapdoor
