#pragma once
#include <Preferences.h>
#include "RemoteControl.h"
#include "config.h"

namespace snapdoor {

// Fixed ledger: never evicts an ID automatically. Full ledger blocks new
// remote side effects until an approved retention policy exists.
class NvsCommandLedger : public ICommandLedger {
public:
    static constexpr unsigned kCapacity = cfg::COMMAND_LEDGER_CAPACITY;
    bool begin();
    LedgerRead find(const char* id, CommandEntry& out) override;
    bool save(const CommandEntry& entry) override;
    bool full() const override { return !ready_ || count_ == kCapacity; }
    unsigned count() const { return count_; }
private:
    static uint32_t checksum(const CommandEntry& entry);
    static void key(unsigned slot, char out[4]);
    Preferences prefs_;
    CommandEntry entries_[kCapacity]{};
    unsigned count_ = 0;
    bool ready_ = false;
};

} // namespace snapdoor
