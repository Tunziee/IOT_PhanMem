#include "NvsCommandLedger.h"
#include <stdio.h>
#include <string.h>
#include "storage/PendingStore.h"

namespace snapdoor {
namespace {
constexpr uint32_t kMagic = 0x53444331UL;
struct Slot { uint32_t magic; CommandEntry entry; uint32_t check; };
}

uint32_t NvsCommandLedger::checksum(const CommandEntry& entry) {
    uint32_t hash = 2166136261UL;
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&entry);
    for (size_t i = 0; i < sizeof(entry); ++i) hash = (hash ^ bytes[i]) * 16777619UL;
    return hash;
}

void NvsCommandLedger::key(unsigned slot, char out[4]) {
    snprintf(out, 4, "c%02u", slot);
}

bool NvsCommandLedger::begin() {
    if (ready_) return true;
    if (!prefs_.begin("cmdledger", false)) return false;
    count_ = 0;
    for (unsigned i = 0; i < kCapacity; ++i) {
        char name[4]; key(i, name);
        if (!prefs_.isKey(name)) {
            // A gap followed by another slot is corruption; fail closed.
            for (unsigned j = i + 1; j < kCapacity; ++j) {
                char later[4]; key(j, later);
                if (prefs_.isKey(later)) return false;
            }
            break;
        }
        Slot slot{};
        if (prefs_.getBytesLength(name) != sizeof(slot) ||
            prefs_.getBytes(name, &slot, sizeof(slot)) != sizeof(slot) ||
            slot.magic != kMagic || slot.check != checksum(slot.entry) ||
            !slot.entry.command_id[0] ||
            !memchr(slot.entry.command_id, 0, sizeof(slot.entry.command_id)) ||
            !PendingStore::validId(slot.entry.command_id) ||
            !memchr(slot.entry.error_code, 0, sizeof(slot.entry.error_code)) ||
            static_cast<unsigned>(slot.entry.stage) > static_cast<unsigned>(CommandStage::Unverified) ||
            static_cast<unsigned>(slot.entry.outcome) > static_cast<unsigned>(CommandOutcome::Rejected))
            return false;
        entries_[i] = slot.entry;
        ++count_;
    }
    ready_ = true;
    return true;
}

LedgerRead NvsCommandLedger::find(const char* id, CommandEntry& out) {
    if (!ready_ || !id) return LedgerRead::Error;
    for (unsigned i = 0; i < count_; ++i) {
        if (strcmp(entries_[i].command_id, id) == 0) {
            out = entries_[i];
            return LedgerRead::Found;
        }
    }
    return LedgerRead::Missing;
}

bool NvsCommandLedger::save(const CommandEntry& entry) {
    if (!ready_ || !entry.command_id[0] ||
        !memchr(entry.command_id, 0, sizeof(entry.command_id)) ||
        !PendingStore::validId(entry.command_id) ||
        !memchr(entry.error_code, 0, sizeof(entry.error_code))) return false;
    unsigned slot = 0;
    while (slot < count_ && strcmp(entries_[slot].command_id, entry.command_id) != 0) ++slot;
    if (slot == kCapacity) return false;
    Slot data{kMagic, entry, checksum(entry)};
    char name[4]; key(slot, name);
    if (prefs_.putBytes(name, &data, sizeof(data)) != sizeof(data)) return false;
    Slot verify{};
    if (prefs_.getBytes(name, &verify, sizeof(verify)) != sizeof(verify) ||
        verify.magic != data.magic || verify.check != data.check ||
        memcmp(&verify.entry, &data.entry, sizeof(entry)) != 0) return false;
    entries_[slot] = entry;
    if (slot == count_) ++count_;
    return true;
}

} // namespace snapdoor
