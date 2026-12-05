#include "CameraFrame.h"

namespace snapdoor {

bool isValidJpeg(const uint8_t* data, size_t length, size_t maxBytes) {
    return data && length >= 4 && length <= maxBytes &&
           data[0] == 0xFF && data[1] == 0xD8 &&
           data[length - 2] == 0xFF && data[length - 1] == 0xD9;
}

CameraFrame CameraFrame::adopt(const uint8_t* data, size_t size, void* handle,
                               void* context, Releaser release) {
    CameraFrame frame;
    if (handle && release) {
        frame.data_ = data;
        frame.size_ = size;
        frame.handle_ = handle;
        frame.context_ = context;
        frame.release_ = release;
    }
    return frame;
}

void CameraFrame::reset() {
    if (handle_) {
        void* handle = handle_;
        void* context = context_;
        Releaser release = release_;
        data_ = nullptr;
        size_ = 0;
        handle_ = nullptr;
        context_ = nullptr;
        release_ = nullptr;
        release(context, handle);
    }
}

void CameraFrame::moveFrom(CameraFrame& other) noexcept {
    data_ = other.data_;
    size_ = other.size_;
    handle_ = other.handle_;
    context_ = other.context_;
    release_ = other.release_;
    other.data_ = nullptr;
    other.size_ = 0;
    other.handle_ = nullptr;
    other.context_ = nullptr;
    other.release_ = nullptr;
}

}  // namespace snapdoor
