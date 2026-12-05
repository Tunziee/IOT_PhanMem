#pragma once
#include <stddef.h>
#include <stdint.h>
#include "NetworkPolicy.h"

namespace snapdoor {

enum class HttpMethod : uint8_t { Get, Post, Put };
enum class BodyType : uint8_t { None, Json, Jpeg };
enum class WireRead : uint8_t { Byte, Timeout, Closed };

// Production wire is TLS-only. Fakes may implement this in native tests.
class IHttpWire {
public:
    virtual ~IHttpWire() = default;
    virtual uint32_t nowMs() const = 0;
    virtual HttpError open(const char* host, const char* rootCa, uint32_t timeoutMs) = 0;
    virtual size_t write(const uint8_t* bytes, size_t length) = 0;
    virtual WireRead readByte(uint8_t& out, uint32_t timeoutMs) = 0;
    virtual void close() = 0;
};

struct HttpRequest {
    HttpMethod method = HttpMethod::Get;
    const char* host = nullptr; // host supplied by trusted endpoint configuration
    const char* path = nullptr;
    const char* root_ca = nullptr;
    const char* bearer_token = nullptr;
    BodyType body_type = BodyType::None;
    const uint8_t* body = nullptr;
    size_t body_length = 0;
    bool expect_json = true;
};

struct HttpResult {
    HttpError error = HttpError::InvalidResponse;
    int status = 0;
    size_t response_length = 0;
    uint32_t retry_after_sec = 0;
};

// Does not interpret event ACK; all 2xx return AckUnverified.
class IHttpTransport {
public:
    virtual ~IHttpTransport() = default;
    virtual HttpResult request(const HttpRequest& request, char* response,
                               size_t capacity, bool wifiConnected, bool timeValid) = 0;
};

class HttpsTransport : public IHttpTransport {
public:
    explicit HttpsTransport(IHttpWire& wire) : wire_(wire) {}
    HttpResult request(const HttpRequest& request, char* response, size_t capacity,
                       bool wifiConnected, bool timeValid) override;
private:
    uint32_t remaining(uint32_t startedMs) const;
    HttpError writeAll(const uint8_t* bytes, size_t length, uint32_t startedMs);
    HttpError readOne(uint8_t& byte, uint32_t startedMs);
    HttpError readLine(char* out, size_t capacity, uint32_t startedMs);
    IHttpWire& wire_;
};

} // namespace snapdoor
