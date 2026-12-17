#pragma once

#include "fs.hpp"
#include "ui/types.hpp"
#include "utils/tegra_explorer_meta.hpp"

namespace sphaira::utils {

struct HashStr {
    char str[0x21];
};

HashStr hexIdToStr(FsRightsId id);
HashStr hexIdToStr(NcmRightsId id);
HashStr hexIdToStr(NcmContentId id);

template<typename T>
constexpr inline T AlignUp(T value, T align) {
    return (value + (align - 1)) &~ (align - 1);
}

template<typename T>
constexpr inline T AlignDown(T value, T align) {
    return value &~ (align - 1);
}

// formats size to 1.23 MB in 1024 base.
// only uses 32 bytes so its SSO optimised, not need to cache.
std::string formatSizeStorage(u64 size);


// Set hekate_ipl.ini to auto-boot a payload through hekate.
// Backs up original ini and writes a temporary autoboot entry for payload_path.
// Returns true on success, false on failure
bool setHekateAutobootPayload(const char* payload_path);

// Find Lockpick_RCM payload under hekate payload directories.
// Prefers lockpick_rcm_pro.bin, then any lockpick_rcm*.bin match.
bool findLockpickPayload(fs::FsPath& out);

// Ensure TegraExplorer payload exists on SD and is at least as new as the RomFS version.
// If missing on SD, copies from RomFS. If SD version < RomFS version, upgrades in-place.
// If SD version >= RomFS version, leaves SD version untouched.
// When target_path is specified, checks and updates that explicit path instead of auto-discovering.
bool ensureTegraExplorerPayload(fs::FsPath& out, const char* target_path = nullptr);

// Find TegraExplorer.bin under /bootloader/payloads (any casing), ensuring RomFS version check.
bool findTegraExplorerPayload(fs::FsPath& out);

// Put Kefir's Lockpick_RCM.bin (from RomFS) into /bootloader/payloads, replacing a different file there.
bool ensureLockpickPayload(fs::FsPath& out);

// TegraExplorer + Lockpick into /bootloader/payloads: the first step of a Kefir update, so the payloads the
// update and the key dump need are on the card before anything else changes. False if either failed.
bool stageKefirPayloads();

// Restore hekate_ipl.ini from backup
// Returns true if restored, false if no backup existed
bool restoreHekateIni();


// Swap payload.bin with the given payload (no reboot)
// Returns true on success, false on failure
bool swapPayload(const char* path);

// Revert payload swap (restore hekate from backup)
// Returns true if reverted, false if no backup existed
bool revertPayloadSwap();


// Force reboot with service fallbacks.
Result requestForcedReboot();

// Reboot to a payload file via Hekate one-shot payload API.
// Returns true on success, false on failure
bool rebootToPayload(const char* path);

// true when this hekate takes a one-shot payload request (the marker Kefir writes), so a payload can run for one boot only
bool hekatePayloadApi();

// Trims leading/trailing whitespace and removes surrounding quotes if present
std::string Trim(std::string str);

// Trims leading/trailing whitespace characters (space, tab, CR, LF)
std::string TrimAsciiWhitespace(std::string str);

} // namespace sphaira::utils
