#pragma once

#include <stddef.h>
#include <stdint.h>

namespace snapdoor {

bool isValidJpeg(const uint8_t* bytes, size_t length, size_t maxBytes);

// Move-only lease. The release callback receives the original driver handle.
// The Camera instance must outlive every frame it issues.
class CameraFrame {
public:
    using Releaser = void (*)(void* context, void* handle);
    CameraFrame() = default;
    ~CameraFrame() { reset(); }
    CameraFrame(const CameraFrame&) = delete;
    CameraFrame& operator=(const CameraFrame&) = delete;
    CameraFrame(CameraFrame&& other) noexcept { moveFrom(other); }
    CameraFrame& operator=(CameraFrame&& other) noexcept {
        if (this != &other) { reset(); moveFrom(other); }
        return *this;
    }

    static CameraFrame adopt(const uint8_t* data, size_t size, void* handle,
                             void* context, Releaser release);
    void reset();
    bool valid() const { return handle_ != nullptr; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }

private:
    void moveFrom(CameraFrame& other) noexcept;
    const uint8_t* data_ = nullptr;
    size_t size_ = 0;
    void* handle_ = nullptr;
    void* context_ = nullptr;
    Releaser release_ = nullptr;
};

}  // namespace snapdoor
