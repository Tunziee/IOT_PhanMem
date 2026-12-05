#pragma once
#include "services/SyncManager.h"
#include "storage/SDStorage.h"

namespace snapdoor {

class SDPendingRepository : public IPendingRepository {
public:
    explicit SDPendingRepository(SDStorage& sd) : sd_(sd) {}
    PendingResult save(const EventRecord& event, const CameraFrame* image,
                       const char* deviceId) override;
    PendingResult next(const char* afterId, char* id, size_t capacity) override;
    PendingResult load(const char* id, EventRecord& event, CameraFrame& image) override;
    PendingResult acknowledge(const char* id, StorageProvider provider) override;
    PendingResult block(const char* id) override;
private:
    SDStorage& sd_;
};

} // namespace snapdoor
