#pragma once

// OpenPak on the SD card: settings, state and the run of the steps from openpak_plan.hpp.
// Pure rules live in openpak_hosts.hpp / openpak_rules.hpp / openpak_plan.hpp (host tests); this part touches files,
// libnx (openpak_apply.cpp) and openpak.org (openpak_refresh.cpp). The Hub does what OpenPak Switch Patcher does,
// without its own Atmosphere package: docs/dev/OPENPAK.md.

#include "openpak_check.hpp"
#include "openpak_plan.hpp"
#include "openpak_rules.hpp"

#include <switch.h>

#include <string>
#include <vector>

namespace sphaira::openpak {

// Build switch (CMake option KEFIR_OPENPAK). false: no UI, no network, both settings read as off.
// Always off on Switch 2: the patches and the card layout are for Atmosphere on Switch 1.
#ifdef __SWITCH2__
inline constexpr bool kEnabled = false;
#else
inline constexpr bool kEnabled = KEFIR_OPENPAK;
#endif

// The download page and the account live here.
inline constexpr const char* kSignUpUrl = "https://openpak.org/register";

// Settings kept in the Hub config (section "openpak"). Both default off: OpenPak is used only after the user
// switches it on.
auto EmuEnabled() -> bool;
void SetEmuEnabled(bool enabled);
auto SysEnabled() -> bool;
void SetSysEnabled(bool enabled);

auto CurrentMode() -> Mode;
// A file or key changed since the console started: dns_mitm and exosphere read them only at boot.
auto RestartNeeded() -> bool;
// The firmware is not older than kMinFirmware, and this Hub carries an ssl patch for the build ID of the
// running ssl module (no list of newer firmwares to keep).
// True also when the ID cannot be read: then the games only fail to connect, Nintendo is never reached.
auto FirmwareOk() -> bool;
// Build ID of the running ssl module (40 hex digits), empty when it cannot be read.
auto SslBuildIdText() -> std::string;
// OpenPak is in use on this boot: switched on for the current mode and the firmware is patched.
auto Active() -> bool;

// This Kefir carries the OpenPak patches of Atmosphere (kMinKefir in openpak_certs.hpp).
auto KefirReady() -> bool;
// The system certificate store with the OpenPak CA and the firmware it was made for (outside romfs/, so not a mod
// file). Semi-stock moves exactly these two files: the folder also holds a file that ams_mitm keeps open.
inline constexpr const char* kCertStoreFile = "/atmosphere/contents/0100000000000800/romfs/ssl_TrustedCerts.bdf";
inline constexpr const char* kCertStampFile = "/atmosphere/contents/0100000000000800/kefir_openpak.txt";
auto CertStoreState() -> CertState;
// The OpenPak CA (DER) from the files of this Hub.
auto OpenPakCa() -> std::vector<u8>;
// Repairs the card, then checks the running system (openpak_check.cpp). Blocks for seconds: worker only.
auto RunCheck() -> CheckReport;

// Make the card match the settings (see MakePlan). `changed` is set when a file or key was really written:
// the console must restart for dns_mitm and exosphere to read it. Cheap when nothing differs; no network.
auto Reconcile(bool& changed) -> Result;

// What openpak.org asks to redirect, filtered by the signed ceiling, as saved on the card.
struct Network {
    Rules rules;        // empty: never fetched, or the saved files do not check out
    std::string server; // the OpenPak server address
};
auto LoadNetwork() -> Network;
// Asks openpak.org now and saves what checks out (blocks for a few seconds). False: nothing usable is saved.
// `online`: openpak.org answered this time.
auto FetchNetwork(bool* online = nullptr) -> bool;
// The same in the background, at most once a day and only while OpenPak is active; applies a change.
void RefreshNetworkAsync();

// Badge of an installed game from the OpenPak title list ("OpenPak Live"), nullptr when OpenPak is off or does not
// serve the game. Main thread only.
auto TitleBadge(u64 app_id) -> const char*;
// Downloads the title list, at most once a day and only while OpenPak is active. At Hub start the network is
// often not up yet, so the games list asks again.
void RefreshTitlesAsync();

// The release this Hub carries, and the newest OpenPak Switch Patcher release (empty: not read).
struct Versions {
    std::string hub;
    std::string latest;
};
auto CurrentVersions() -> Versions;
auto UpdateAvailable(const Versions& v) -> bool;
// Cheap to call on every page open (at most one request an hour).
void RefreshVersionsAsync();

} // namespace sphaira::openpak
