#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"

#include "ui/menus/themezer.hpp"

#include "app.hpp"
#include "i18n.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/menus/settings/settings_translations.hpp"
#include "fs.hpp"
#include "defines.hpp"

#include <minIni.h>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui::menu::settings {
namespace {

auto MakeFavoriteThemeItem(ui::menu::themezer::PackListEntry entry) -> SettingsItem {
    return {
        entry.details.name,
        entry.details.description.empty() ? "Install favorite theme." : entry.details.description,
        [](){
            return std::string{};
        },
        [entry](){
            App::Push<OptionBox>(
                "Download theme?"_i18n,
                "Back"_i18n, "Download"_i18n, 1, [entry](auto op_index){
                    if (op_index && *op_index) {
                        App::Push<ProgressBox>(0, "Downloading "_i18n, entry.details.name, [entry](auto pbox) -> Result {
                            return ui::menu::themezer::InstallTheme(pbox, entry);
                        }, [entry](Result rc){
                            if (rc != Result_TransferCancelled) {
                                App::PushErrorBox(rc, "Failed to download theme"_i18n);
                            }

                            if (R_SUCCEEDED(rc)) {
                                App::Notify("Downloaded "_i18n + entry.details.name);
                            }
                        });
                    }
                }
            );
        },
        SettingsItemKind::Favorite,
        entry.id
    };
}

auto MakeThemePackageItem(std::string name, std::string description, std::string url) -> SettingsItem {
    return {
        name,
        description,
        [](){
            return std::string{};
        },
        [name, url](){
            App::Push<OptionBox>(
                "Download theme?"_i18n,
                "Back"_i18n, "Download"_i18n, 1, [name, url](auto op_index){
                    if (op_index && *op_index) {
                        App::Push<ProgressBox>(0, "Downloading "_i18n, name, [name, url](auto pbox) -> Result {
                            return ui::menu::themezer::InstallThemePackage(pbox, name, url);
                        }, [name](Result rc){
                            if (rc != Result_TransferCancelled) {
                                App::PushErrorBox(rc, "Failed to download theme"_i18n);
                            }

                            if (R_SUCCEEDED(rc)) {
                                App::Notify("Downloaded "_i18n + name);
                            }
                        });
                    }
                }
            );
        },
        SettingsItemKind::Download,
    };
}

// What Theme Patcher / NXThemes Installer writes: the layouts of the HOME menu, the user page and the player select.
// Only romfs/lyt: the same title folders also hold the system translations (romfs/message).
constexpr const char* THEME_DIRS[]{
    "/atmosphere/contents/0100000000001000/romfs/lyt",
    "/atmosphere/contents/0100000000001013/romfs/lyt",
    "/atmosphere/contents/0100000000001007/romfs/lyt",
};

void UninstallTheme() {
    fs::FsNativeSd sd;
    if (std::ranges::none_of(THEME_DIRS, [&sd](const char* dir) { return sd.DirExists(dir); })) {
        App::Notify("No theme is installed."_i18n);
        return;
    }
    App::Push<OptionBox>("Remove the installed theme?"_i18n, "Back"_i18n, "Uninstall"_i18n, 0, [](auto op_index){
        if (!op_index || !*op_index) {
            return;
        }
        fs::FsNativeSd sd;
        for (const auto* dir : THEME_DIRS) {
            if (sd.DirExists(dir)) {
                if (const auto rc = sd.DeleteDirectoryRecursively(dir); R_FAILED(rc)) {
                    App::PushErrorBox(rc, "Failed"_i18n);
                    return;
                }
            }
        }
        App::Push<OptionBox>("The theme is removed. Restart the console to apply it."_i18n, "Later"_i18n, "Restart"_i18n, 1, [](auto op_index){
            if (op_index && *op_index) {
                detail::RebootAfterSetting();
            }
        });
    });
}

auto BuildThemeItems() -> std::vector<SettingsItem> {
    std::vector<SettingsItem> items;

    items.emplace_back(SettingsItem{
        "Themezer",
        "Browse, download and install theme packs from themezer.net.",
        [](){
            return std::string{};
        },
        [](){
            App::Push<ui::menu::themezer::Menu>(MenuFlag_None);
        },
        SettingsItemKind::Folder,
    });

    items.emplace_back(SettingsItem{
        "Uninstall theme"_i18n,
        "Delete the installed theme without opening Theme Patcher."_i18n,
        [](){
            return std::string{};
        },
        UninstallTheme,
        SettingsItemKind::Normal,
    });

    items.emplace_back(MakeThemePackageItem(
        "Mario BG Dark",
        "Download and extract Mario BG Modern theme.",
        "https://github.com/rashevskyv/mario_bg_theme/releases/latest/download/Mario.BG.Modern.zip"
    ));

    items.emplace_back(MakeThemePackageItem(
        "Switch 2 Theme by alexwak",
        "Download and extract Switch 2 theme.",
        "https://github.com/alexwak/Switch-2-Switch-Theme/releases/latest/download/Switch-2-Switch-Banned.zip"
    ));

    for (const auto& entry : ui::menu::themezer::GetFavorites()) {
        items.emplace_back(MakeFavoriteThemeItem(entry));
    }

    return items;
}


} // namespace

ThemesMenu::ThemesMenu() : MenuBase{"Themes", MenuFlag_None} {
    m_items = BuildThemeItems();
    this->SetActions(
        std::make_pair(Button::A, Action{"Open"_i18n, [this](){
            OnSelect();
        }}),
        std::make_pair(Button::B, Action{"Back"_i18n, [this](){
            SetPop();
        }})
    );

    m_list = std::make_unique<List>(1, 7, Vec4{75.f, 132.f, 1145.f, 462.f}, Vec4{75.f, 132.f, 1130.f, 66.f});
    SetIndex(0);
}

ThemesMenu::~ThemesMenu() = default;

void ThemesMenu::OnFocusGained() {
    MenuBase::OnFocusGained();
    m_items = BuildThemeItems();
    SetIndex(m_index);
}

void ThemesMenu::Update(Controller* controller, TouchInfo* touch) {
    MenuBase::Update(controller, touch);
    m_list->OnUpdate(controller, touch, m_index, m_items.size(), [this](bool touch, auto i) {
        if (touch && m_index == i) {
            FireAction(Button::A);
        } else {
            App::PlaySoundEffect(SoundEffect_Focus);
            SetIndex(i);
        }
    }, this);
}

void ThemesMenu::Draw(NVGcontext* vg, Theme* theme) {
    MenuBase::Draw(vg, theme);
    m_list->Draw(vg, theme, m_items.size(), m_index, [this](auto* vg, auto* theme, Vec4 v, auto i) {
        DrawActionListItem(vg, theme, v, m_items[i], m_index == i);
    });
}

void ThemesMenu::SetIndex(s64 index) {
    if (m_items.empty()) {
        m_index = 0;
        RemoveAction(Button::L3);
        return;
    }
    m_index = std::clamp<s64>(index, 0, static_cast<s64>(m_items.size() - 1));
    if (!m_index) {
        m_list->SetYoff(0);
    }
    SetTitleSubHeading(m_items[m_index].description, true);
    SetSubHeading("");

    const auto& item = m_items[m_index];
    if (item.kind == SettingsItemKind::Favorite) {
        SetAction(Button::L3, Action{"Unstar"_i18n, [this, id = item.id](){
            ini_puts("themezer_favorites", id.c_str(), nullptr, App::CONFIG_PATH);
            ini_puts("themezer_favorites", (id + "_name").c_str(), nullptr, App::CONFIG_PATH);
            ini_puts("themezer_favorites", (id + "_creator").c_str(), nullptr, App::CONFIG_PATH);
            ini_puts("themezer_favorites", (id + "_themes").c_str(), nullptr, App::CONFIG_PATH);
            App::Notify("Removed from Favorites"_i18n);

            m_items = BuildThemeItems();
            SetIndex(m_index);
        }});
    } else {
        RemoveAction(Button::L3);
    }
}

void ThemesMenu::OnSelect() {
    if (!m_items.empty() && m_items[m_index].action) {
        m_items[m_index].action();
    }
}


} // namespace sphaira::ui::menu::settings
