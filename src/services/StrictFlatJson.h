#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace snapdoor {

// Reject ambiguous object keys before ArduinoJson folds duplicate names.
// Only flat scalar claim/control objects are allowed by the Live draft contract.
class StrictFlatJson {
    static void space(const char* text, size_t length, size_t& pos) {
        while (pos < length && (text[pos] == ' ' || text[pos] == '\t' ||
               text[pos] == '\r' || text[pos] == '\n')) ++pos;
    }
    static int hex(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    }
    static bool key(const char* text, size_t length, size_t& pos, char (&out)[32]) {
        if (pos == length || text[pos++] != '"') return false;
        size_t n = 0;
        while (pos < length) {
            unsigned char c = static_cast<unsigned char>(text[pos++]);
            if (c == '"') {
                if (!n) return false;
                out[n] = 0;
                return true;
            }
            if (c == '\\') {
                if (pos == length) return false;
                c = static_cast<unsigned char>(text[pos++]);
                if (c == 'u') {
                    if (length - pos < 4) return false;
                    unsigned code = 0;
                    for (unsigned i = 0; i < 4; ++i) {
                        const int digit = hex(text[pos++]);
                        if (digit < 0) return false;
                        code = (code << 4) | static_cast<unsigned>(digit);
                    }
                    if (code > 127) return false;
                    c = static_cast<unsigned char>(code);
                } else if (c != '"' && c != '\\' && c != '/') return false;
            }
            if (c < 0x20 || c > 0x7e || n + 1 >= sizeof(out)) return false;
            out[n++] = static_cast<char>(c);
        }
        return false;
    }
    static bool value(const char* text, size_t length, size_t& pos) {
        if (pos == length || text[pos] == '{' || text[pos] == '[') return false;
        if (text[pos] == '"') {
            ++pos;
            while (pos < length) {
                const char c = text[pos++];
                if (c == '"') return true;
                if (c == '\\') {
                    if (pos == length) return false;
                    ++pos;
                } else if (c == 0) return false;
            }
            return false;
        }
        const size_t start = pos;
        while (pos < length && text[pos] != ',' && text[pos] != '}') {
            if (text[pos] == 0 || text[pos] == '"' || text[pos] == '{' ||
                text[pos] == '[' || text[pos] == ']') return false;
            ++pos;
        }
        return pos != start;
    }
public:
    static bool exactly(const char* text, size_t length,
                        const char* const* names, size_t count) {
        if (!text || !names || !length || !count || count > 31 ||
            memchr(text, 0, length)) return false;
        size_t pos = 0;
        space(text, length, pos);
        if (pos == length || text[pos++] != '{') return false;
        uint32_t seen = 0;
        for (;;) {
            space(text, length, pos);
            char name[32]{};
            if (!key(text, length, pos, name)) return false;
            uint32_t bit = 0;
            for (size_t i = 0; i < count; ++i)
                if (strcmp(name, names[i]) == 0) { bit = uint32_t(1) << i; break; }
            if (!bit || (seen & bit)) return false;
            seen |= bit;
            space(text, length, pos);
            if (pos == length || text[pos++] != ':') return false;
            space(text, length, pos);
            if (!value(text, length, pos)) return false;
            space(text, length, pos);
            if (pos == length) return false;
            if (text[pos] == '}') {
                ++pos;
                space(text, length, pos);
                return pos == length && seen == ((uint32_t(1) << count) - 1);
            }
            if (text[pos++] != ',') return false;
        }
    }
};

} // namespace snapdoor
