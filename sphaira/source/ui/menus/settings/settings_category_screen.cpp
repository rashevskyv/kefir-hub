#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"
#include "ui/popup_list.hpp"
#include "ui/screensaver.hpp"
#include "app.hpp"
#include "i18n.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace sphaira::ui::menu::settings {

auto BuildScreenOffItems() -> std::vector<SettingsItem> {
    static constexpr const char* MODE_LABELS[] = {
        "Lower brightness",
        "Turn off backlight",
        "Screensaver",
    };
    static constexpr long BRIGHTNESS_STEPS[] = { 1, 5, 10, 20, 30, 50 };
    static constexpr const char* TIMEOUT_LABELS[] = {
        "Off",
        "30 s",
        "1 min",
        "2 min",
        "3 min",
        "5 min",
        "10 min",
    };
    static constexpr long TIMEOUT_STEPS[] = { 0, 30, 60, 120, 180, 300, 600 };

    std::vector<SettingsItem> items;

    items.emplace_back(SettingsItem{
        "Minus button"_i18n,
        "What pressing Minus does while the install queue is running."_i18n,
        [](){ return i18n::get(MODE_LABELS[App::GetBlankMode()]); },
        [](){
            PopupList::Items list;
            for (const auto& label : MODE_LABELS) {
                list.push_back(i18n::get(label));
            }
            App::Push<PopupList>("Minus button"_i18n, std::move(list), [](std::optional<s64> op_index){
                if (op_index) {
                    App::SetBlankMode(*op_index);
                }
            }, App::GetBlankMode());
        }
    });

    items.emplace_back(SettingsItem{
        "Inactivity timeout"_i18n,
        "Automatically start the screen off mode after a period of inactivity during installation."_i18n,
        [](){
            const long timeout = App::GetBlankTimeout();
            for (size_t i = 0; i < std::size(TIMEOUT_STEPS); i++) {
                if (TIMEOUT_STEPS[i] == timeout) {
                    return i18n::get(TIMEOUT_LABELS[i]);
                }
            }
            return i18n::get("Off");
        },
        [](){
            PopupList::Items list;
            s64 index = 0;
            const long timeout = App::GetBlankTimeout();
            for (size_t i = 0; i < std::size(TIMEOUT_STEPS); i++) {
                list.push_back(i18n::get(TIMEOUT_LABELS[i]));
                if (TIMEOUT_STEPS[i] == timeout) {
                    index = i;
                }
            }
            App::Push<PopupList>("Inactivity timeout"_i18n, std::move(list), [](std::optional<s64> op_index){
                if (op_index) {
                    App::SetBlankTimeout(TIMEOUT_STEPS[*op_index]);
                }
            }, index);
        }
    });

    items.emplace_back(SettingsItem{
        "Idle screensaver"_i18n,
        "Start the screensaver (a drifting clock) by itself when the Hub is idle: nothing running and no button pressed for this long. The console still goes to sleep by its own timer."_i18n,
        [](){
            const long timeout = App::GetIdleSaverTimeout();
            for (size_t i = 0; i < std::size(TIMEOUT_STEPS); i++) {
                if (TIMEOUT_STEPS[i] == timeout) {
                    return i18n::get(TIMEOUT_LABELS[i]);
                }
            }
            return i18n::get("Off");
        },
        [](){
            PopupList::Items list;
            s64 index = 0;
            const long timeout = App::GetIdleSaverTimeout();
            for (size_t i = 0; i < std::size(TIMEOUT_STEPS); i++) {
                list.push_back(i18n::get(TIMEOUT_LABELS[i]));
                if (TIMEOUT_STEPS[i] == timeout) {
                    index = i;
                }
            }
            App::Push<PopupList>("Idle screensaver"_i18n, std::move(list), [](std::optional<s64> op_index){
                if (op_index) {
                    App::SetIdleSaverTimeout(TIMEOUT_STEPS[*op_index]);
                }
            }, index);
        }
    });

    items.emplace_back(SettingsItem{
        "Brightness"_i18n,
        "Panel brightness while the screen is lowered. Ignored when the backlight is turned off."_i18n,
        [](){ return std::to_string(App::GetBlankBrightness()) + "%"; },
        [](){
            PopupList::Items list;
            s64 index = 0;
            for (size_t i = 0; i < std::size(BRIGHTNESS_STEPS); i++) {
                list.push_back(std::to_string(BRIGHTNESS_STEPS[i]) + "%");
                if (BRIGHTNESS_STEPS[i] == App::GetBlankBrightness()) {
                    index = i;
                }
            }
            App::Push<PopupList>("Brightness"_i18n, std::move(list), [](std::optional<s64> op_index){
                if (op_index) {
                    App::SetBlankBrightness(BRIGHTNESS_STEPS[*op_index]);
                }
            }, index);
        }
    });

    items.emplace_back(SettingsItem{
        "Screen type"_i18n,
        "Auto knows only the Switch OLED model. Choose OLED for an aftermarket OLED panel: the battery drain then lights the whole screen."_i18n,
        [](){
            const long type = App::GetScreenType();
            return type == 1 ? std::string{"OLED"} : type == 2 ? std::string{"LCD"}
                : "Auto"_i18n + (App::IsOledModel() ? " (OLED)" : " (LCD)");
        },
        [](){
            App::Push<PopupList>("Screen type"_i18n, PopupList::Items{"Auto"_i18n, "OLED", "LCD"}, [](std::optional<s64> op_index){
                if (op_index) {
                    App::SetScreenType(*op_index);
                }
            }, App::GetScreenType());
        }
    });

    items.emplace_back(MakeBoolItem("OLED mode"_i18n,
        "Light only the pixels that carry information: the empty part of the progress bar is left black."_i18n,
        App::GetSaverOled, App::SetSaverOled));

    items.emplace_back(SettingsItem{
        "Preview"_i18n,
        "Show the screensaver at the brightness it will actually run at. Any button exits."_i18n,
        [](){ return std::string{}; },
        [](){ App::Push<SaverPreview>(); }
    });

    items.emplace_back(MakeHeader("Show on screensaver"_i18n));

    const auto field = [&items](SaverField bit, std::string label, std::string description) {
        items.emplace_back(MakeBoolItem(std::move(label), std::move(description),
            [bit](){ return (App::GetSaverFields() & bit) != 0; },
            [bit](bool enable){ App::SetSaverField(bit, enable); }));
    };

    field(SaverField_Clock, "Clock"_i18n, "Show the current time."_i18n);
    field(SaverField_Status, "Status"_i18n, "Show what the queue is doing."_i18n);
    field(SaverField_Counter, "Package counter"_i18n, "Show which package of how many is being installed."_i18n);
    field(SaverField_File, "Current file"_i18n, "Show the package and file being written."_i18n);
    field(SaverField_Bar, "Progress bar"_i18n, "Show the whole-queue progress bar and percentage."_i18n);
    field(SaverField_Speed, "Average speed"_i18n, "Show the average write speed."_i18n);
    field(SaverField_Eta, "Time remaining"_i18n, "Show the estimated time left for the whole queue."_i18n);
    field(SaverField_Elapsed, "Elapsed time"_i18n, "Show how long the queue has been running."_i18n);
    field(SaverField_Battery, "Battery"_i18n, "Show the battery level and whether it is charging."_i18n);
    field(SaverField_Errors, "Errors"_i18n, "Show the failure count, once anything has failed."_i18n);
    field(SaverField_Graph, "Speed graph"_i18n, "Show the live installation read/write speed graph."_i18n);

    return items;
}

auto BuildThemeOptionItems() -> std::vector<SettingsItem> {
    std::vector<SettingsItem> items;

    items.emplace_back(SettingsItem{
        "Select Theme"_i18n,
        "Customise the look of Kefir Hub by changing the theme"_i18n,
        ThemeValue,
        [](){
            const auto themes = App::GetThemeMetaList();
            if (themes.empty()) {
                return;
            }

            PopupList::Items list;
            for (const auto& theme : themes) {
                list.push_back(theme.name);
            }
            App::Push<PopupList>("Select Theme"_i18n, std::move(list), [](std::optional<s64> op_index){
                if (op_index) {
                    App::SetTheme(*op_index);
                }
            }, App::GetThemeIndex());
        }
    });

    items.emplace_back(MakeBoolItem("12 Hour Time"_i18n, "Changes the clock to 12 hour"_i18n, App::Get12HourTimeEnable, App::Set12HourTimeEnable));

    return items;
}

} // namespace sphaira::ui::menu::settings
