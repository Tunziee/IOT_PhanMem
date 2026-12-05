#include "SDPendingRepository.h"
#include <memory>
#include <new>
#include <esp_heap_caps.h>
#include "config.h"
#include "storage/PendingCodec.h"

namespace snapdoor {

static void freeReplayFrame(void*, void* handle) { heap_caps_free(handle); }

PendingResult SDPendingRepository::save(const EventRecord& event, const CameraFrame* image,
                                        const char* deviceId) {
    if (sd_.begin() != SdInitResult::Ok) return PendingResult::Unavailable;
    auto metadata = std::unique_ptr<char[]>(new (std::nothrow) char[cfg::PENDING_MAX_METADATA_BYTES + 1]);
    if (!metadata) return PendingResult::Unavailable;
    size_t length = 0;
    if (!PendingCodec::encode(event, deviceId, metadata.get(),
                              cfg::PENDING_MAX_METADATA_BYTES + 1, length))
        return PendingResult::InvalidMetadata;
    return sd_.savePending(event.event_id, metadata.get(), event.image_status,
                           image ? image->data() : nullptr, image ? image->size() : 0);
}

PendingResult SDPendingRepository::next(const char* afterId, char* id, size_t capacity) {
    if (sd_.begin() != SdInitResult::Ok) return PendingResult::Unavailable;
    return sd_.nextReady(afterId, id, capacity);
}

PendingResult SDPendingRepository::load(const char* id, EventRecord& event, CameraFrame& image) {
    if (sd_.begin() != SdInitResult::Ok) return PendingResult::Unavailable;
    auto metadata = std::unique_ptr<char[]>(new (std::nothrow) char[cfg::PENDING_MAX_METADATA_BYTES + 1]);
    if (!metadata) return PendingResult::Unavailable;
    size_t length = 0;
    const PendingResult read = sd_.readMetadata(id, metadata.get(),
                                                cfg::PENDING_MAX_METADATA_BYTES + 1, length);
    if (read != PendingResult::Ok) return read;
    if (!PendingCodec::decode(metadata.get(), id, event)) return PendingResult::Corrupt;
    if (event.image_status == ImageStatus::Error) return PendingResult::Ok;
    size_t size = 0;
    const PendingResult info = sd_.imageSize(id, size);
    if (info != PendingResult::Ok) return info;
    // Replay buffer is exact-size and PSRAM-only. A missing/insufficient PSRAM
    // leaves Pending intact instead of allocating a second large DRAM JPEG.
    uint8_t* bytes = static_cast<uint8_t*>(heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!bytes) return PendingResult::Unavailable;
    image = CameraFrame::adopt(bytes, size, bytes, nullptr, freeReplayFrame);
    size_t actual = 0;
    const PendingResult data = sd_.readImage(id, bytes, size, actual);
    if (data != PendingResult::Ok || actual != size) {
        image.reset();
        return data == PendingResult::Ok ? PendingResult::ReadFailed : data;
    }
    return PendingResult::Ok;
}

PendingResult SDPendingRepository::acknowledge(const char* id, StorageProvider provider) {
    return sd_.acknowledge(id, provider);
}

PendingResult SDPendingRepository::block(const char* id) {
    return sd_.block(id);
}

} // namespace snapdoor
