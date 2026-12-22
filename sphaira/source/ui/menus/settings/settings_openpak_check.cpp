// Kefir Settings > OpenPak > Check OpenPak: the result page and the known error codes. Checks: openpak_check.cpp.

#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"

#include "app.hpp"
#include "hats_version.hpp"
#include "i18n.hpp"
#include "openpak_account.hpp"
#include "openpak_apply.hpp"
#include "openpak_certs.hpp"
#include "ui/openpak_link_box.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "utils/utils.hpp"

#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui::menu::settings {

namespace {

using namespace detail;
namespace op = ::sphaira::openpak;

// lamp: 1 good, 0 bad (only then the hint says what to do), -1 not known
void Row(std::vector<SettingsItem>& items, std::string label, int lamp, std::string value, std::string hint,
         std::function<void()> action = {}) {
    SettingsItem item;
    item.label = std::move(label);
    item.description = lamp ? "" : std::move(hint);
    item.value = [value = std::move(value)](){ return value; };
    item.action = std::move(action);
    item.lamp = [lamp](){ return lamp; };
    items.emplace_back(std::move(item));
}

auto Lamp(op::Check c) -> int {
    return c == op::Check::Ok ? 1 : c == op::Check::Bad ? 0 : -1;
}

auto Word(int lamp) -> std::string {
    return lamp == 1 ? "OK"_i18n : lamp == 0 ? "Problem"_i18n : "Not checked"_i18n;
}

// Codes from docs.openpak.org/players/troubleshooting, with what is left to do after the Hub did its part.
auto BuildCodes() -> std::vector<SettingsItem> {
    const auto kefir = openpak_link::Fill("Update Kefir to %s or newer, open Kefir Hub and restart the console."_i18n, {std::to_string(op::kMinKefir)});
    const auto again = "Run Check OpenPak and restart the console."_i18n;
    const auto server = "The problem is on the OpenPak server. Try again later."_i18n;
    const std::pair<const char*, std::string> codes[] = {
        {"2321-4992", kefir},
        {"2618-0006, 2618-0201", kefir},
        {"2123-0011", again},
        {"2801-9996", again},
        {"2124-3001", "Update the game."_i18n},
        {"2219-1028", "In the network settings of the console, set MTU to 1400. If that does not help, try 1360, then 1300."_i18n},
        {"2321-4224, 2122-2404", server},
        {"2124-0041, 2124-5110", server},
    };
    std::vector<SettingsItem> items;
    for (const auto& [code, text] : codes) {
        items.emplace_back(SettingsItem{code, text, {}, {}});
    }
    return items;
}

auto BuildReport(const op::CheckReport& r) -> std::vector<SettingsItem> {
    std::vector<SettingsItem> items;
    const auto wait = "Restart the console, then run the check again."_i18n;

    if (r.restart) {
        Row(items, "Restart needed"_i18n, 0, r.repaired ? "Repaired"_i18n : "", wait, [](){ utils::requestForcedReboot(); });
    }
    if (r.patcher_left) {
        Row(items, "OpenPak Switch Patcher", 0, Word(0),
            "It still replaces the Atmosphere of Kefir. Open it, switch it off and restart the console."_i18n);
    }
    Row(items, "openpak.org", r.online, Word(r.online), "Connect to the internet and try again."_i18n);
    Row(items, "Files on the microSD card"_i18n, r.files_ok, Word(r.files_ok), "The files could not be written. Check the free space on the card."_i18n);
    const auto kefir = hats::getKefirVersion();
    Row(items, "Kefir", r.kefir_ready, kefir.empty() ? "-" : kefir,
        openpak_link::Fill("Splatoon 3, other new games and matches between players need Kefir %s or newer."_i18n, {std::to_string(op::kMinKefir)}));

    // an old Kefir cannot have it: the row above already says what to do
    const int cert = r.restart || (!r.kefir_ready && r.cert != op::Check::Ok) ? -1 : Lamp(r.cert);
    Row(items, "OpenPak certificate"_i18n, cert, Word(cert),
        r.cert_file == op::CertState::Foreign ? openpak_link::Fill("Another mod uses the file %s. Delete it and run the check again."_i18n, {op::kCertStoreFile}) : wait);
    Row(items, "Server addresses"_i18n, Lamp(r.names), Word(Lamp(r.names)), wait);

    int count = 0;
    for (auto bits = r.nat.replies; bits; bits >>= 1) {
        count += bits & 1;
    }
    Row(items, "UDP connection"_i18n, r.probed ? count == 4 : -1, r.probed ? std::to_string(count) + "/4" : Word(-1),
        "The router or the provider blocks UDP ports 10025 and 10125. Try another network."_i18n);
    const int nat = count < 2 ? -1 : !r.nat.changed;
    Row(items, "NAT", nat, Word(nat), "The router changes the port for each server, so some matches fail. Turn on UPnP in the router or try another network."_i18n);

    const auto accounts = op::Accounts().size();
    Row(items, "Accounts"_i18n, accounts > 0, accounts ? std::to_string(accounts) : "None"_i18n,
        "OpenPak is on. To play online, add an OpenPak account."_i18n, [](){ openpak_link::PushAccounts(); });

    items.emplace_back(SettingsItem{
        "Error codes"_i18n,
        "What to do when a game shows an error code."_i18n,
        {},
        [](){ App::Push<OpenPakMenu>("Error codes"_i18n, BuildCodes); },
    });
    return items;
}

} // namespace

void RunOpenPakCheck() {
    if (!op::Active()) {
        App::Push<OptionBox>("Switch on OpenPak first."_i18n, "OK"_i18n);
        return;
    }
    const auto report = std::make_shared<op::CheckReport>();
    App::Push<ProgressBox>(0, "Check OpenPak"_i18n, "OpenPak",
        [report](auto pbox) -> Result {
            pbox->NewTransfer("Checking files, certificate and connection"_i18n);
            *report = op::RunCheck();
            R_SUCCEED();
        },
        [report](Result rc) {
            if (R_SUCCEEDED(rc)) {
                App::Push<OpenPakMenu>("Check OpenPak"_i18n, [report](){ return BuildReport(*report); });
            }
        });
}

} // namespace sphaira::ui::menu::settings
