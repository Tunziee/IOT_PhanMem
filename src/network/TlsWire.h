#pragma once
#include <Arduino.h>
#include <WiFiClientSecure.h>
#include "HttpsTransport.h"

namespace snapdoor {

class TlsWire : public IHttpWire {
public:
    uint32_t nowMs() const override { return millis(); }
    HttpError open(const char* host, const char* rootCa, uint32_t timeoutMs) override;
    size_t write(const uint8_t* bytes, size_t length) override;
    WireRead readByte(uint8_t& out, uint32_t timeoutMs) override;
    void close() override { client_.stop(); }
private:
    WiFiClientSecure client_;
};

} // namespace snapdoor
