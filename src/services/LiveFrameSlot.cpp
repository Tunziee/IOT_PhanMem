#include "LiveFrameSlot.h"
#include "config.h"
#include <string.h>

namespace snapdoor {

bool LiveFrameSlot::begin(size_t capacity) {
    if (buffer_ || !capacity || capacity > cfg::LIVE_MAX_JPEG_BYTES) return false;
    buffer_ = allocator_.allocate(capacity);
    if (!buffer_) return false;
    capacity_ = capacity;
    state_ = State::Empty;
    return true;
}

bool LiveFrameSlot::end() {
    if (state_ == State::Sending) { canceled_ = true; return false; }
    if (buffer_) allocator_.release(buffer_);
    buffer_ = nullptr; capacity_ = length_ = 0;
    state_ = State::Empty;
    return true;
}

LiveSlotResult LiveFrameSlot::publish(CameraFrame& frame, uint32_t generation,
                                      uint32_t currentGeneration) {
    struct ReturnFrame { CameraFrame& frame; ~ReturnFrame() { frame.reset(); } } guard{frame};
    if (!buffer_) { ++drops_; return LiveSlotResult::NotAllocated; }
    if (generation != currentGeneration) { ++drops_; return LiveSlotResult::StaleGeneration; }
    if (state_ != State::Empty) { ++drops_; return LiveSlotResult::Busy; }
    if (frame.size() > capacity_) { ++drops_; return LiveSlotResult::TooLarge; }
    if (!frame.valid() || !isValidJpeg(frame.data(), frame.size(), capacity_)) {
        ++drops_; return LiveSlotResult::InvalidJpeg;
    }
    memcpy(buffer_, frame.data(), frame.size());
    length_ = frame.size(); generation_ = generation;
    canceled_ = false; state_ = State::Ready;
    return LiveSlotResult::Ready;
}

bool LiveFrameSlot::take(uint32_t currentGeneration, LiveFrameView& out) {
    out = {};
    if (state_ != State::Ready) return false;
    if (generation_ != currentGeneration || canceled_) {
        state_ = State::Empty; length_ = 0; ++drops_; return false;
    }
    state_ = State::Sending;
    out.data = buffer_;
    out.size = length_;
    out.generation = generation_;
    return true;
}

void LiveFrameSlot::release() {
    if (state_ != State::Sending) return;
    state_ = State::Empty; length_ = 0;
    if (canceled_) end();
}

void LiveFrameSlot::cancel(uint32_t generation) {
    if (state_ == State::Empty || generation_ != generation) return;
    if (state_ == State::Sending) { canceled_ = true; return; }
    state_ = State::Empty; length_ = 0;
}

} // namespace snapdoor
