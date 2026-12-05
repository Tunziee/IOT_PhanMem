#pragma once

#include <Preferences.h>
#include "ConfigManager.h"

namespace snapdoor {

class NvsConfigStore : public IConfigStore {
public:
    bool begin();
    StoreRead read(char* out, size_t capacity) override;
    bool write(const char* data) override;

private:
    Preferences prefs_;
    bool ready_ = false;
};

}  // namespace snapdoor
