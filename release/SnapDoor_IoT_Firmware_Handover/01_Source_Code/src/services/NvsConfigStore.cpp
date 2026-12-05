#include "NvsConfigStore.h"
#include <string.h>

namespace snapdoor {

bool NvsConfigStore::begin() {
    ready_ = prefs_.begin("snapdoor", false);
    return ready_;
}

StoreRead NvsConfigStore::read(char* out, size_t capacity) {
    if (!ready_ || !out || capacity == 0) return StoreRead::Error;
    if (!prefs_.isKey("cfg")) return StoreRead::Missing;
    const size_t length = prefs_.getString("cfg", out, capacity);
    if (!length || length >= capacity) return StoreRead::Error;
    return StoreRead::Found;
}

bool NvsConfigStore::write(const char* data) {
    if (!ready_ || !data) return false;
    const size_t length = strlen(data);
    return length > 0 && prefs_.putString("cfg", data) == length;
}

}  // namespace snapdoor
