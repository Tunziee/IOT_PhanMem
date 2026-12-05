#include "CaptureWorker.h"
#include "config.h"

namespace snapdoor {

CaptureProcessResult CaptureWorker::process(EventRecord& event, uint32_t imageReadyMs) {
    if (!handoff_ || !handoff_->readyFor(event)) return CaptureProcessResult::NoConsumer;
    if (!handoff_->reserve()) return CaptureProcessResult::HandoffError;
    struct Reservation { IEventHandoff* handoff; ~Reservation() { handoff->release(); } } reservation{handoff_};
    CameraFrame frame;
    if (event.capture_requested) {
        if (!camera_.capture(frame) || !frame.valid() ||
            !isValidJpeg(frame.data(), frame.size(), cfg::CAMERA_MAX_JPEG_BYTES)) {
            if (camera_.aborted()) return CaptureProcessResult::Aborted;
            event.image_status = ImageStatus::Error;
            const HandoffResult r = handoff_->submit(event, nullptr);
            if (r == HandoffResult::StorageError) return CaptureProcessResult::StorageError;
            return r == HandoffResult::Accepted ? CaptureProcessResult::CaptureError
                                                : CaptureProcessResult::HandoffError;
        }
        event.image_status = ImageStatus::Ok;
        event.image_ready_ms = imageReadyMs;
    }
    const HandoffResult r = handoff_->submit(event, frame.valid() ? &frame : nullptr);
    // Frame destructor returns the framebuffer exactly once on every path.
    if (r == HandoffResult::StorageError) return CaptureProcessResult::StorageError;
    return r == HandoffResult::Accepted ? CaptureProcessResult::Accepted
                                        : CaptureProcessResult::HandoffError;
}

} // namespace snapdoor
