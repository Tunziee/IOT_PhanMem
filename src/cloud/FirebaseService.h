#pragma once
#include "CloudAdapter.h"

namespace snapdoor {

// Primary ingress facade. Firebase Storage/RTDB/FCM are backend responsibilities.
class FirebaseService : public ICloudService {
public:
    explicit FirebaseService(IHttpTransport& http)
        : adapter_(StorageProvider::Firebase, http) {}
    StorageProvider provider() const override { return StorageProvider::Firebase; }
    CloudResult send(const EventRecord& event, const CameraFrame* image,
                     const CloudEndpoint& endpoint, bool wifiConnected,
                     bool tlsTimeValid) override {
        return adapter_.send(event, image, endpoint, wifiConnected, tlsTimeValid);
    }
private:
    CloudAdapter adapter_;
};

} // namespace snapdoor
