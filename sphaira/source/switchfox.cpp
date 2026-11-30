#include "switchfox.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "nro.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
#include "ui/menus/settings/settings_translations.hpp"

namespace sphaira::switchfox {
namespace {

// Switch 2 takes its own build, under the name SwitchFox's own updater uses there (gx/launcher/update.h).
// SwitchFox does not publish it yet (2026-11-30): the download then fails and says so.
#ifdef __SWITCH2__
constexpr const char* NRO_PATH = "/switch/SwitchFox/SwitchFox2.nro";
constexpr const char* NRO_PART = "/switch/SwitchFox/SwitchFox2_new.nro";
constexpr const char* NRO_URL = "https://github.com/ipungsx/SwitchFox/releases/latest/download/SwitchFox2.nro";
#else
constexpr const char* NRO_PATH = "/switch/SwitchFox/SwitchFox.nro";
constexpr const char* NRO_PART = "/switch/SwitchFox/SwitchFox_new.nro";
constexpr const char* NRO_URL = "https://github.com/ipungsx/SwitchFox/releases/latest/download/SwitchFox.nro";
#endif

void Launch() {
    if (R_FAILED(nro_launch(NRO_PATH))) {
        App::Push<ui::OptionBox>("SwitchFox could not start."_i18n, "OK"_i18n);
    }
}

void DownloadAndLaunch() {
    if (fs::FsNativeSd().FileExists(NRO_PATH)) {
        Launch();
        return;
    }
    App::Push<ui::ProgressBox>(0, "SwitchFox"_i18n, "", [](auto pbox) -> Result {
        using namespace ui::menu::settings::detail;
        R_TRY(DownloadFile(pbox, "Downloading SwitchFox..."_i18n, NRO_URL, NRO_PART));
        return MovePath(NRO_PART, NRO_PATH);
    }, [](Result rc) {
        if (R_SUCCEEDED(rc)) {
            Launch();
        } else if (rc != Result_TransferCancelled) {
#ifdef __SWITCH2__
            App::PushErrorBox(rc, "SwitchFox download failed! It may have no Switch 2 build yet."_i18n);
#else
            App::PushErrorBox(rc, "SwitchFox download failed!"_i18n);
#endif
        }
    });
}

} // namespace

void Open() {
    // Firefox needs the full memory and a 39-bit address space: Applet Mode has neither
    if (App::IsApplet()) {
        App::ShowTitleModeHelp("SwitchFox"_i18n);
        return;
    }
    App::Push<ui::OptionBox>(
        "SwitchFox is experimental: it may be slow or not start at all. It takes the full memory of the console, "
        "so start Kefir Hub from a game (hold R while launching it). On its first start it downloads its own files (about 490 MB)."_i18n,
        "Back"_i18n, "Start"_i18n, 1, [](auto op) {
        if (op && *op == 1) {
            DownloadAndLaunch();
        }
    });
}

} // namespace sphaira::switchfox
