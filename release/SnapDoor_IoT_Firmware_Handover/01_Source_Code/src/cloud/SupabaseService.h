#pragma once
#include "CloudAdapter.h"

namespace snapdoor {

// Secondary ingress facade; no Firebase dependency or shared provider state.
class SupabaseService : public ICloudService {
public:
    explicit SupabaseService(IHttpTransport& http)
        : adapter_(StorageProvider::Supabase, http) {}
    StorageProvider provider() const override { return StorageProvider::Supabase; }
    CloudResult send(const EventRecord& event, const CameraFrame* image,
                     const CloudEndpoint& endpoint, bool wifiConnected,
                     bool tlsTimeValid) override {
        return adapter_.send(event, image, endpoint, wifiConnected, tlsTimeValid);
    }
private:
    CloudAdapter adapter_;
};

} // namespace snapdoor
