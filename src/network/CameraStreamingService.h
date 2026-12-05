#pragma once
#include <Arduino.h>
#include <esp_https_server.h>
#include <atomic>
#include "services/EventRuntime.h"
#include "services/LiveTransportCore.h"
#include "services/LiveSendPolicy.h"
#include "hardware/PsramLiveBufferAllocator.h"
#include "network/TimeService.h"

namespace snapdoor {

// Implementations must return cached, authenticated Backend proof without any
// network I/O or unbounded wait. No production implementation exists yet.
class ILiveRevocationCache {
public:
    virtual ~ILiveRevocationCache() = default;
    virtual bool readCached(const char* jti, uint64_t nowUtc,
                            bool& fresh, bool& revoked) = 0;
};

struct LiveProvisioning {
    const uint8_t* certificate_pem = nullptr;
    size_t certificate_size = 0; // excluding optional NUL
    const uint8_t* private_key_pem = nullptr;
    size_t private_key_size = 0;
    const uint8_t* issuer_public_key = nullptr; // uncompressed P-256, 65 bytes
    const char* issuer = nullptr;
    const char* device_id = nullptr;
    const char* boot_id = nullptr;
    ILiveRevocationCache* revocation = nullptr;
    uint16_t control_https_port = 0;
    uint16_t stream_https_port = 0;
    uint16_t control_httpd_port = 0;
    uint16_t stream_httpd_port = 0;
};

// Inbound HTTPS only. Never calls WiFi.begin, NTP, Cloud, SD or camera driver.
// It is not wired into production while LIVE_CAMERA_ENABLED=false.
class CameraStreamingService final : public ILiveFrameSink {
public:
    CameraStreamingService(EventRuntime& events, TimeService& clock,
                           const char* trustedDeviceId, const char* trustedBootId);
    ~CameraStreamingService();
    CameraStreamingService(const CameraStreamingService&) = delete;
    CameraStreamingService& operator=(const CameraStreamingService&) = delete;
    bool configure(const LiveProvisioning& input); // trusted provisioning only, before begin()
    bool begin();
    // May return false while a sender owns the slot; caller retries after it exits.
    bool stopServer();
    void poll(bool armed); // called by control loop, zero-wait state update
    bool listening() const { return control_ != nullptr && stream_ != nullptr; }
    bool allowed(uint32_t generation) const override;
    void accept(CameraFrame& frame, uint32_t generation) override;
    void captureFailed(uint32_t generation) override;
private:
    static esp_err_t capabilitiesHandler(httpd_req_t* req);
    static esp_err_t startHandler(httpd_req_t* req);
    static esp_err_t statusHandler(httpd_req_t* req);
    static esp_err_t stopHandler(httpd_req_t* req);
    static esp_err_t streamHandler(httpd_req_t* req);
    static esp_err_t dispatch(httpd_req_t* req,
                              esp_err_t (CameraStreamingService::*handler)(httpd_req_t*));
    esp_err_t capabilities(httpd_req_t* req);
    esp_err_t start(httpd_req_t* req);
    esp_err_t status(httpd_req_t* req);
    esp_err_t stop(httpd_req_t* req);
    esp_err_t stream(httpd_req_t* req);
    LiveSendResult sendBounded(httpd_req_t* req, const char* data, size_t size,
                               uint32_t frameStartMs, uint32_t generation);
    LiveRuntimeFacts factsLocked(const char* token = nullptr, size_t tokenLength = 0) const;
    bool lock(TickType_t wait) const;
    void unlock() const { xSemaphoreGive(mutex_); }
    bool authorizedHeader(httpd_req_t* req, char* out, size_t capacity, size_t& length) const;
    static bool pathSession(const char* uri, bool stream, char (&sessionId)[48]);
    static esp_err_t json(httpd_req_t* req, const char* status, const char* body);
    static esp_err_t response(httpd_req_t* req, LiveResult result);
    static const char* stateName(StreamState state);
    static const char* reasonName(StreamReason reason);
    void releaseCredentials();
    EventRuntime& events_;
    TimeService& clock_;
    char trusted_device_id_[64]{}, trusted_boot_id_[64]{};
    PsramLiveBufferAllocator allocator_;
    LiveTransportCore core_{allocator_};
    mutable SemaphoreHandle_t mutex_ = nullptr;
    httpd_handle_t control_ = nullptr, stream_ = nullptr;
    uint8_t* certificate_ = nullptr;
    uint8_t* private_key_ = nullptr;
    size_t certificate_size_ = 0, private_key_size_ = 0;
    uint16_t control_port_ = 0, stream_port_ = 0;
    uint16_t control_httpd_port_ = 0, stream_httpd_port_ = 0;
    ILiveRevocationCache* revocation_ = nullptr;
    std::atomic<bool> armed_{false};
    std::atomic<bool> sender_exited_{false};
    std::atomic<uint32_t> active_requests_{0};
    std::atomic<bool> stop_requested_{false};
    bool provisioned_ = false;
};

} // namespace snapdoor
