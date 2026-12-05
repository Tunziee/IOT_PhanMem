#pragma once

#include "EventPipeline.h"
#include "hardware/CameraFrame.h"

namespace snapdoor {

class ICaptureSource {
public:
    virtual ~ICaptureSource() = default;
    virtual bool capture(CameraFrame& frame) = 0;
    virtual bool aborted() const { return false; }
};

// submit() is synchronous and must not retain the frame reference after return.
// Accepted means ownership of the EVENT was accepted, never a Cloud ACK.
enum class HandoffResult : uint8_t { Accepted, Unavailable, StorageError, Failed };
class IEventHandoff {
public:
    virtual ~IEventHandoff() = default;
    virtual bool ready() const = 0;
    virtual bool readyFor(const EventRecord&) const { return ready(); }
    virtual const char* commandDeviceId() const { return nullptr; }
    // reserve() runs before capture; release() runs after frame destruction.
    // A real bridge uses this to exclude simultaneous replay JPEG allocation.
    virtual bool reserve() { return true; }
    virtual void release() {}
    virtual HandoffResult submit(EventRecord& event, const CameraFrame* frame) = 0;
};

enum class CaptureProcessResult : uint8_t {
    Accepted, NoConsumer, CaptureError, HandoffError, StorageError, Aborted
};

// Single worker owns the frame from capture until synchronous handoff returns.
class CaptureWorker {
public:
    CaptureWorker(ICaptureSource& camera, IEventHandoff* handoff)
        : camera_(camera), handoff_(handoff) {}
    CaptureProcessResult process(EventRecord& event, uint32_t imageReadyMs);
private:
    ICaptureSource& camera_;
    IEventHandoff* handoff_;
};

} // namespace snapdoor
