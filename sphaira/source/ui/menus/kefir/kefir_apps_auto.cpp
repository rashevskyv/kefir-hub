#include "ui/menus/kefir/kefir_apps_auto.hpp"
#include "ui/menus/kefir/kefir_apps.hpp"
#include "ui/option_box.hpp"
#include "app.hpp"
#include "i18n.hpp"
#include "net.hpp"
#include "option.hpp"

#include <string>

namespace sphaira::ui::menu::kefir {
namespace {

auto ModeOption() -> option::OptionLong& {
    static option::OptionLong opt{App::INI_SECTION, "apps_update", 0};
    return opt;
}

constexpr size_t MAX_NAMES = 6;

} // namespace

auto AppsUpdateMode() -> long {
    const auto mode = ModeOption().Get();
    return mode < 0 || mode > 2 ? 0 : mode;
}

void SetAppsUpdateMode(long mode) {
    ModeOption().Set(mode < 0 || mode > 2 ? 0 : mode);
}

void CheckAppsInBackground() {
    static bool started = false;
    static AppsTab* tab = nullptr; // never freed: its requests may still answer at exit (ponytail: one hidden tab for the run)
    const auto mode = AppsUpdateMode();
    if (started || mode == 0 || !net::IsConnectedCached()) {
        return;
    }
    started = true;

    // starts asking its sources; translations are not installed in the background (translations::CheckInBackground tells)
    tab = new AppsTab(Vec4{0.f, 0.f, 1280.f, 720.f}, false);
    tab->OnChecked([mode]() {
        const auto rows = tab->UpdatableRows(true);
        if (rows.empty()) {
            return;
        }
        if (mode == 1) {
            tab->UpdateAll(true);
            return;
        }
        std::string message = "Updates are available:"_i18n;
        for (size_t i = 0; i < rows.size() && i < MAX_NAMES; i++) {
            message += "\n" + rows[i].name + "  " + rows[i].installed + " -> " + rows[i].latest;
        }
        if (rows.size() > MAX_NAMES) {
            message += "\n...";
        }
        App::Push<OptionBox>(message, "Later"_i18n, "Skip this update"_i18n, "Update"_i18n, 2, [rows](std::optional<s64> op) {
            if (!op) {
                return; // B: later
            }
            if (*op == 2) {
                tab->UpdateAll(true);
            } else if (*op == 1) {
                tab->SkipRows(rows);
            }
        });
    });
}

} // namespace sphaira::ui::menu::kefir
