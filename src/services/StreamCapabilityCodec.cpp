#include "StreamCapabilityCodec.h"
#include "config.h"
#include "StrictFlatJson.h"
#include <ArduinoJson.h>
#include <string.h>

namespace snapdoor {

StreamCapability DecodedStreamCapability::claims() const {
    return {issuer, audience, device_id, boot_id, scope, session_id, jti,
            nbf, exp, camera_view, signature, sizeof(signature)};
}

static int b64digit(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '-') return 62;
    if (c == '_') return 63;
    return -1;
}

bool StreamCapabilityCodec::base64url(const char* in, size_t length, uint8_t* out,
                                      size_t capacity, size_t& written) {
    written = 0;
    if (!in || !out || !length || length % 4 == 1) return false;
    uint32_t bits = 0;
    unsigned count = 0;
    for (size_t i = 0; i < length; ++i) {
        const int digit = b64digit(in[i]);
        if (digit < 0) return false; // no padding, whitespace or alternate alphabet
        bits = (bits << 6) | static_cast<uint32_t>(digit);
        count += 6;
        if (count >= 8) {
            count -= 8;
            if (written == capacity) return false;
            out[written++] = static_cast<uint8_t>(bits >> count);
            bits &= (1U << count) - 1U;
        }
    }
    return bits == 0; // reject noncanonical trailing bits
}

template <size_t N>
static bool copyClaim(char (&target)[N], JsonVariantConst value) {
    if (!value.is<const char*>()) return false;
    const char* text = value.as<const char*>();
    if (!text) return false;
    const size_t length = strnlen(text, N);
    if (!length || length >= N) return false;
    memcpy(target, text, length + 1);
    return true;
}

bool StreamCapabilityCodec::decode(const char* token, size_t length,
                                   DecodedStreamCapability& out) {
    out = {};
    if (!token || !length || length > cfg::LIVE_MAX_CAPABILITY_BYTES) return false;
    const char* dot = static_cast<const char*>(memchr(token, '.', length));
    if (!dot || dot == token || dot == token + length - 1 ||
        memchr(dot + 1, '.', static_cast<size_t>(token + length - dot - 1))) return false;
    const size_t claimLength = static_cast<size_t>(dot - token);
    char json[cfg::LIVE_MAX_CAPABILITY_BYTES + 1]{};
    size_t decodedLength = 0, signatureLength = 0;
    if (!base64url(token, claimLength, reinterpret_cast<uint8_t*>(json),
                   sizeof(json) - 1, decodedLength) || !decodedLength ||
        memchr(json, '\0', decodedLength) ||
        !base64url(dot + 1, static_cast<size_t>(token + length - dot - 1),
                   out.signature, sizeof(out.signature), signatureLength) ||
        signatureLength != sizeof(out.signature)) return false;
    static const char* const fields[] = {"iss", "aud", "device_id", "boot_id", "scope",
                                         "session_id", "jti", "nbf", "exp", "camera_view"};
    if (!StrictFlatJson::exactly(json, decodedLength, fields, 10)) return false;
    JsonDocument doc;
    if (deserializeJson(doc, json, decodedLength, DeserializationOption::NestingLimit(2)) ||
        !doc.is<JsonObjectConst>()) return false;
    JsonObjectConst obj = doc.as<JsonObjectConst>();
    if (obj.size() != 10 ||
        !copyClaim(out.issuer, obj["iss"]) ||
        !copyClaim(out.audience, obj["aud"]) ||
        !copyClaim(out.device_id, obj["device_id"]) ||
        !copyClaim(out.boot_id, obj["boot_id"]) ||
        !copyClaim(out.scope, obj["scope"]) ||
        !copyClaim(out.session_id, obj["session_id"]) ||
        !copyClaim(out.jti, obj["jti"]) ||
        !obj["nbf"].is<uint64_t>() || !obj["exp"].is<uint64_t>() ||
        !obj["camera_view"].is<bool>()) return false;
    out.nbf = obj["nbf"].as<uint64_t>();
    out.exp = obj["exp"].as<uint64_t>();
    out.camera_view = obj["camera_view"].as<bool>();
    return out.exp > out.nbf;
}

} // namespace snapdoor
