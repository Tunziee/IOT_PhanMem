#include "LiveRequestCodec.h"
#include "StrictFlatJson.h"
#include "config.h"
#include <ArduinoJson.h>
#include <string.h>

namespace snapdoor {

bool LiveRequestCodec::startBody(const char* body, size_t length,
                                 char (&sessionId)[48], char (&profile)[16]) {
    sessionId[0] = profile[0] = 0;
    static const char* const fields[] = {"session_id", "profile"};
    if (!body || !length || length > cfg::LIVE_MAX_CONTROL_BODY_BYTES ||
        !StrictFlatJson::exactly(body, length, fields, 2)) return false;
    JsonDocument doc;
    if (deserializeJson(doc, body, length, DeserializationOption::NestingLimit(2)) ||
        !doc.is<JsonObjectConst>()) return false;
    JsonObjectConst obj = doc.as<JsonObjectConst>();
    if (!obj["session_id"].is<const char*>() || !obj["profile"].is<const char*>())
        return false;
    const char* id = obj["session_id"].as<const char*>();
    const char* mode = obj["profile"].as<const char*>();
    const size_t idLength = strnlen(id, sizeof(sessionId));
    const size_t modeLength = strnlen(mode, sizeof(profile));
    if (!idLength || idLength >= sizeof(sessionId) || !modeLength ||
        modeLength >= sizeof(profile)) return false;
    memcpy(sessionId, id, idLength + 1);
    memcpy(profile, mode, modeLength + 1);
    return true;
}

bool LiveRequestCodec::pathSession(const char* uri, bool stream,
                                   char (&sessionId)[48]) {
    sessionId[0] = 0;
    if (!uri || strchr(uri, '?') || strchr(uri, '#')) return false;
    static const char prefix[] = "/v1/live/sessions/";
    if (strncmp(uri, prefix, sizeof(prefix) - 1)) return false;
    const char* first = uri + sizeof(prefix) - 1;
    const char* end = stream ? strstr(first, "/mjpeg") : first + strlen(first);
    if (!end || (stream && strcmp(end, "/mjpeg"))) return false;
    const size_t n = static_cast<size_t>(end - first);
    if (!n || n >= sizeof(sessionId)) return false;
    for (size_t i = 0; i < n; ++i) {
        const char c = first[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == ':'))
            return false;
    }
    memcpy(sessionId, first, n);
    sessionId[n] = 0;
    return true;
}

bool LiveRequestCodec::bearer(char* header, size_t length, size_t capacity,
                              size_t& tokenLength) {
    tokenLength = 0;
    if (!header || length <= 7 || length >= capacity ||
        length > cfg::LIVE_MAX_CAPABILITY_BYTES + 7 ||
        strncmp(header, "Bearer ", 7) || strnlen(header, capacity) != length)
        return false;
    tokenLength = length - 7;
    memmove(header, header + 7, tokenLength + 1);
    return true;
}

} // namespace snapdoor
