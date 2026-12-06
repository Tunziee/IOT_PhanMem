#pragma once
#include <stddef.h>
#include <string.h>
#include "network/NetworkPolicy.h"

namespace snapdoor {

// Empty means the original /api route. A prefix is one or more safe URL path
// segments; query, fragment, traversal, encoded separators and port are denied.
inline bool validCloudBasePath(const char* path) {
    if (!path || !path[0]) return true;
    const size_t n = strlen(path);
    if (n < 2 || n > 95 || path[0] != '/' || path[n - 1] == '/' ||
        strstr(path, "//") || strstr(path, "..")) return false;
    for (size_t i = 1; i < n; ++i) {
        const char c = path[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '_' ||
              c == '.' || c == '~' || c == '/')) return false;
    }
    return true;
}

inline bool parseCloudHttpsBaseUrl(const char* url, char* host, size_t hostCap,
                                   char* path, size_t pathCap) {
    if (host && hostCap) host[0] = 0;
    if (path && pathCap) path[0] = 0;
    if (!url || !host || !path || hostCap < 2 || pathCap < 2 ||
        strncmp(url, "https://", 8)) return false;
    const char* start = url + 8;
    const char* slash = strchr(start, '/');
    const size_t hostLen = slash ? static_cast<size_t>(slash - start) : strlen(start);
    if (!hostLen || hostLen >= hostCap) return false;
    char candidateHost[256]{};
    if (hostLen >= sizeof(candidateHost)) return false;
    memcpy(candidateHost, start, hostLen);
    if (!validHost(candidateHost)) return false;
    const char* prefix = slash ? slash : "";
    if (strlen(prefix) >= pathCap || !validCloudBasePath(prefix)) return false;
    memcpy(host, candidateHost, hostLen + 1);
    strcpy(path, prefix);
    return true;
}

} // namespace snapdoor
