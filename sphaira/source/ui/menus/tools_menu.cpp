#include "ui/menus/tools_menu.hpp"
#include "ui/first_run_hint.hpp"
#include "bios_download.hpp"

#include "ui/menus/appstore.hpp"
#include "ui/menus/cheats_menu.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/menus/game_menu.hpp"
#include "ui/menus/kefir_menu.hpp"
#include "ui/menus/ownfoil.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/menus/save/save_hub_menu.hpp"
#include "ui/menus/settings_menu.hpp"
#include "ui/menus/dbi_menu.hpp"
#include "ui/menus/install_share.hpp"
#include "ui/menus/uninstaller_menu.hpp"
#include "ui/menus/users_menu.hpp"
#include "ui/menus/wifi_menu.hpp"
#include "ui/menus/settings/settings_fancurve.hpp"
#include "ui/menus/settings/settings_internal.hpp"
#include "ui/sidebar.hpp"
#include "ui/option_box.hpp"
#include "haze_helper.hpp"
#include "hats_version.hpp"
#include "zero_fill.hpp"
#include "system_cleanup.hpp"
#include "switchfox.hpp"
#include "ui/menus/nup_games.hpp"
#include "ui/menus/system_info_menu.hpp"
#include "ui/menus/grid_menu_base.hpp"

#include "ui/nvg_util.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "nro.hpp"
#include "nacp_util.hpp"
#include "stb_image.h"

#include "web.hpp"
#include "ui/progress_box.hpp"
#include "ui/popup_list.hpp"

#include <algorithm>
#include <cstddef>

namespace sphaira::ui::menu::tools {
namespace {

constexpr const u8 ICON_UPDATER[]{
    #embed <icons/updater.png>
};

constexpr const u8 ICON_KEFIR_SETTINGS[]{
    #embed <icons/kefir-settings.png>
};

constexpr const u8 ICON_CHEATS[]{
    #embed <icons/cheats.png>
};

constexpr const u8 ICON_EMULATORS[]{
    #embed <icons/emulators.png>
};

constexpr const u8 ICON_SHOPS[]{
    #embed <icons/shops.png>
};

constexpr const u8 ICON_FILE_BROWSER[]{
    #embed <icons/file-browser.png>
};

constexpr const u8 ICON_SAVES[]{
    #embed <icons/saves.png>
};

constexpr const u8 ICON_GAMES[]{
    #embed <icons/game-hub.png>
};

constexpr const u8 ICON_SOFTWARE[]{
    #embed <icons/software.png>
};

constexpr const u8 ICON_THEMES[]{
    #embed <icons/themes.png>
};

constexpr const u8 ICON_SETTINGS[]{
    #embed <icons/settings.png>
};

constexpr const u8 ICON_ADVANCED_OPTIONS[]{
    #embed <icons/advanced-options.png>
};

constexpr const u8 ICON_NETWORK[]{
    #embed <icons/network.png>
};

#ifdef __SWITCH2__
constexpr const u8 ICON_BROWSER[]{
    #embed <icons/browser.png>
};
#endif

auto LoadIcon(NVGcontext* vg, const u8* data, std::size_t size) -> int {
    int width{};
    int height{};
    int channels{};
    auto* decoded = stbi_load_from_memory(data, size, &width, &height, &channels, 4);
    if (!decoded) {
        log_write("failed to decode tools icon\n");
        return 0;
    }

    const auto texture = nvgCreateImageRGBA(vg, width, height, 0, decoded);
    stbi_image_free(decoded);

    if (!texture) {
        log_write("failed to create tools icon texture\n");
    }

    return texture;
}

void DrawToolsGrid(NVGcontext* vg, Theme* theme, List& list, s64 selected, const std::vector<ToolItem>& items) {
    list.Draw(vg, theme, items.size(), selected, [vg, theme, selected, &items](auto*, auto*, Vec4 v, auto i) {
        const auto& item = items[i];
        const auto is_selected = selected == static_cast<s64>(i);

        DrawElement(v, ThemeEntryID_GRID);
        if (is_selected) {
            gfx::drawRectOutline(vg, theme, 4.f, v);
        }

        const Vec4 icon_box{v.x + 20.f, v.y + 20.f, 115.f, 115.f};
        gfx::drawRect(vg, icon_box, nvgRGBA(52, 52, 52, 255), 5.f);
        if (item.icon_texture) {
            gfx::drawImage(vg, icon_box, item.icon_texture, 5.f);
        } else {
            gfx::drawImage(vg, icon_box, App::GetDefaultImage(), 5.f);
        }

        const auto title_colour = is_selected ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT;
        const float text_x = v.x + 148.f;
        const float text_w = v.w - 178.f;
        const float icon_top = icon_box.y;
        const float icon_h = icon_box.h;

        nvgFontSize(vg, 20.f);
        nvgTextLineHeight(vg, 1.0f);
        float title_bounds[4];
        nvgTextBoxBounds(vg, text_x, 0, text_w, item.label.c_str(), nullptr, title_bounds);
        const float title_h = title_bounds[3] - title_bounds[1];

        nvgFontSize(vg, 13.f);
        nvgTextLineHeight(vg, 1.0f);
        float desc_bounds[4];
        nvgTextBoxBounds(vg, text_x, 0, text_w, item.description.c_str(), nullptr, desc_bounds);
        const float desc_h = desc_bounds[3] - desc_bounds[1];

        const float gap = (icon_h - title_h - desc_h) / 3.f;
        const float title_y = icon_top + gap;
        const float desc_y = title_y + title_h + gap;

        gfx::drawTextBox(
            vg, text_x, title_y, 20.f, text_w,
            theme->GetColour(title_colour), item.label.c_str()
        );
        gfx::drawTextBox(
            vg, text_x, desc_y, 13.f, text_w,
            theme->GetColour(ThemeEntryID_TEXT_INFO), item.description.c_str()
        );
    });
}

} // namespace

auto TileItems() -> std::vector<ToolItem> {
    return {
        { "File Browser"_i18n, "Browse and manage SD card files."_i18n, 0, [](){
            App::Push<ui::menu::filebrowser::Menu>(MenuFlag_None);
        }},
#ifdef __SWITCH2__
        // Switch 2: Game Tools would hold only these two, so they are tiles of their own.
        { "Games"_i18n, "View, launch and manage installed games."_i18n, 0, [](){
            // two tabs: installed games and NUP games. R (or a tap) opens the NUP tab on top of this one;
            // it replaces the list's R page jump here.
            auto games = std::make_unique<ui::menu::game::Menu>(MenuFlag_TabBar);
            auto* tab = games.get();
            games->SetTabBar({"Installed Games"_i18n, "NUP games"_i18n}, 0, [tab](s64 i) {
                if (i == 1) {
                    ui::menu::nup_games::Open(tab);
                }
            });
            App::Push(std::move(games));
        }},
        { "Saves"_i18n, "Backup and restore save data."_i18n, 0, [](){
            ui::menu::save::OpenWhenAutoBackupEnds([](){ App::Push<ui::menu::save::Menu>(MenuFlag_None, 0ULL, ui::menu::save::Category::Installed); });
        }},
#else
        { "Game Tools"_i18n, "Games, saves and cheats."_i18n, 0, [](){
            App::Push<GameToolsMenu>();
        }},
#endif
        { "Themes"_i18n, "Download and install theme packs."_i18n, 0, [](){
            App::Push<ui::menu::settings::ThemesMenu>();
        }},
        { "Updater"_i18n, "Update Kefir and firmware packages."_i18n, 0, [](){
            App::Push<ui::menu::kefir::Menu>();
        }},
#ifdef __SWITCH2__
        // Switch 2: DBI and the mod tools do not run, so the tile opens the App Store (Switch 2 catalogs) itself.
        { "App Store"_i18n, "Homebrew for Switch 2 from brewstore and IZ2S Cheese."_i18n, 0, [](){
            App::Push<ui::menu::appstore::Menu>(MenuFlag_None);
        }},
        // Switch 2 has no Tools tile, so the browser is a tile of its own (on Switch 1 it is a Tools row).
        { "Firefox"_i18n, "The Firefox browser as a homebrew (SwitchFox). Needs the full memory."_i18n, 0, switchfox::Open },
#else
        { "Software"_i18n, "App Store, DBI and mod utilities."_i18n, 0, [](){
            App::Push<ui::menu::settings::SoftwareMenu>();
        }},
#endif
        { "Tools"_i18n, "System tools and sysmodule manager."_i18n, 0, [](){
            App::Push<SystemToolsMenu>();
        }},
        { "Kefir Settings"_i18n, "Console-specific Kefir switches."_i18n, 0, [](){
            App::Push<ui::menu::settings::KefirSettingsMenu>();
        }},
        { "Settings"_i18n, "Open Kefir Hub application settings."_i18n, 0, [](){
            App::Push<ui::menu::settings::Menu>();
        }},
        { "Console Transfer"_i18n, "Share files, backups and installed content with another device."_i18n, 0, [](){
            App::Push<ConsoleTransferMenu>();
        }},
    };
}

Menu::Menu() : MenuBase{"Tools"_i18n, MenuFlag_Tab} {
    m_items = TileItems();

    this->SetActions(
        std::make_pair(Button::A, Action{"Open"_i18n, [this](){
            OnSelect();
        }}),
        std::make_pair(Button::START, Action{"Install & Share"_i18n, [this](){
            DisplayConnectionOptions();
        }})
    );

    const Vec2 pad{10.f, 10.f};
    const Vec4 v{75.f, 110.f, 370.f, 155.f};
    m_list = std::make_unique<List>(3, 9, m_pos, v, pad);
    m_list->SetLayout(List::Layout::GRID);

    LoadIcons();

    // Kefir Settings only work on Kefir; icons are already attached to the items.
    if (sphaira::hats::getKefirVersion().empty()) {
        std::erase_if(m_items, [](const auto& item) {
            return item.label == "Kefir Settings"_i18n;
        });
    }
#ifdef __SWITCH2__
    // Switch 2 (kaiHEN): no Kefir/Atmosphère, no HOS themes, Switch 1 homebrew and sysmodules do not run.
    std::erase_if(m_items, [](const auto& item) {
        return item.label == "Themes"_i18n || item.label == "Updater"_i18n ||
               item.label == "Tools"_i18n || item.label == "Kefir Settings"_i18n;
    });
#endif
    SetIndex(0);
}

Menu::~Menu() {
    if (auto* vg = App::GetVg()) {
        for (auto& item : m_items) {
            if (item.icon_texture) {
                nvgDeleteImage(vg, item.icon_texture);
                item.icon_texture = 0;
            }
        }
    }
}

void Menu::Update(Controller* controller, TouchInfo* touch) {
    MenuBase::Update(controller, touch);

    // a tour over the tiles: the names are on screen, so each stop frames one tile and says what is inside it.
#ifndef __SWITCH2__ // the tour names tiles that Switch 2 does not have
    if (hint::TakeFirst(FirstRunHint::Tools)) {
        const auto tile = [this](const std::string& label) { return TileFrame(label); };
        App::Push<HintBox>(std::vector<HintStep>{
            {"Games, saves, emulators, cheats and outside shops such as Tinfoil."_i18n, tile("Game Tools"_i18n)},
            {"Updates of Kefir, the firmware and Kefir Hub itself."_i18n, tile("Updater"_i18n)},
            {"Homebrew App Store, DBI and other apps."_i18n, tile("Software"_i18n)},
            {"Many system tools: sysmodules, clean-up, console info and more."_i18n, tile("Tools"_i18n)},
        });
    }
#endif

    m_list->OnUpdate(controller, touch, m_index, m_items.size(), [this](bool touch, auto i) {
        if (touch && m_index == i) {
            FireAction(Button::A);
        } else {
            App::PlaySoundEffect(SoundEffect_Focus);
            SetIndex(i);
        }
    }, this);
}

void Menu::Draw(NVGcontext* vg, Theme* theme) {
    MenuBase::Draw(vg, theme);

    DrawToolsGrid(vg, theme, *m_list, m_index, m_items);
}

auto Menu::TileFrame(const std::string& label) const -> Vec4 {
    for (size_t i = 0; i < m_items.size(); i++) {
        if (m_items[i].label == label) {
            // the grid of the constructor: tiles 370x155 from (75, 110), 10 px apart, 3 in a row
            const float x = 75.f + (i % 3) * 380.f;
            const float y = 110.f + (i / 3) * 165.f - m_list->GetYoff();
            return Vec4{x - 6.f, y - 6.f, 382.f, 167.f};
        }
    }
    return {};
}

auto Menu::FocusUpdater() -> Vec4 {
    for (size_t i = 0; i < m_items.size(); i++) {
        if (m_items[i].label == "Updater"_i18n) {
            SetIndex(i);
            m_list->EnsureVisible(i, m_items.size());
            break;
        }
    }
    return TileFrame("Updater"_i18n);
}

void Menu::OnFocusGained() {
    MenuBase::OnFocusGained();
    SetIndex(m_index);
}

void Menu::LoadIcons() {
    auto* vg = App::GetVg();
    if (!vg) {
        return;
    }

    struct IconData {
        const u8* data;
        std::size_t size;
    };

    constexpr IconData icons[] = {
        { ICON_FILE_BROWSER, sizeof(ICON_FILE_BROWSER) },
        { ICON_GAMES, sizeof(ICON_GAMES) },
#ifdef __SWITCH2__
        { ICON_SAVES, sizeof(ICON_SAVES) }, // the Saves tile follows Games (TileItems)
#endif
        { ICON_THEMES, sizeof(ICON_THEMES) },
        { ICON_UPDATER, sizeof(ICON_UPDATER) },
        { ICON_SOFTWARE, sizeof(ICON_SOFTWARE) },
#ifdef __SWITCH2__
        { ICON_BROWSER, sizeof(ICON_BROWSER) }, // the Firefox tile follows App Store (TileItems)
#endif
        { ICON_ADVANCED_OPTIONS, sizeof(ICON_ADVANCED_OPTIONS) },
        { ICON_KEFIR_SETTINGS, sizeof(ICON_KEFIR_SETTINGS) },
        { ICON_SETTINGS, sizeof(ICON_SETTINGS) },
        { ICON_NETWORK, sizeof(ICON_NETWORK) },
    };

    const auto count = std::min(m_items.size(), std::size(icons));
    for (std::size_t i = 0; i < count; ++i) {
        m_items[i].icon_texture = LoadIcon(vg, icons[i].data, icons[i].size);
    }
}

void Menu::SetIndex(s64 index) {
    m_index = index;
    if (!m_index) {
        m_list->SetYoff(0);
    }

    if (!m_items.empty()) {
        const auto& item = m_items[m_index];
        SetTitleSubHeading(item.label + " - " + item.description, true);
        SetSubHeading("");
    }
    m_scroll_name.Reset();
}

void Menu::OnSelect() {
    if (m_items.empty()) {
        return;
    }

    m_items[m_index].action();
}

void Menu::DisplayConnectionOptions() {
    auto options = std::make_unique<Sidebar>("Install & Share"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    AddInstallShareOptions(options.get());
    AddSettingsOption(options.get());
}

auto GameToolItems() -> std::vector<ToolItem> {
    std::vector<ToolItem> items{
        { "Games"_i18n, "View, launch and manage installed games."_i18n, 0, [](){
            App::Push<ui::menu::game::Menu>(MenuFlag_None);
        }},
        { "Saves"_i18n, "Backup and restore save data."_i18n, 0, [](){
            ui::menu::save::OpenWhenAutoBackupEnds([](){ App::Push<ui::menu::save::Menu>(MenuFlag_None, 0ULL, ui::menu::save::Category::Installed); });
        }},
        { "Cheats"_i18n, "Download and manage cheat databases."_i18n, 0, [](){
            App::Push<ui::menu::hats::CheatsMenu>();
        }},
        { "Emulators"_i18n, "BIOS and ROM files for the installed emulators."_i18n, 0, [](){
            bios::OpenEmulatorsPage();
        }},
        { "Shops"_i18n, "Browse and install titles from Ownfoil-compatible shop servers."_i18n, 0, [](){
            App::Push<ui::menu::ownfoil::Menu>(MenuFlag_None);
        }},
    };
#ifdef __SWITCH2__
    // Switch 2: no dmnt cheats, Switch 1 emulators do not run, shops only install games.
    std::erase_if(items, [](const auto& item) {
        return item.label == "Cheats"_i18n || item.label == "Emulators"_i18n || item.label == "Shops"_i18n;
    });
#endif
    return items;
}

GameToolsMenu::GameToolsMenu() : MenuBase{"Game Tools"_i18n, MenuFlag_None} {
    m_items = GameToolItems();

    this->SetActions(
        std::make_pair(Button::A, Action{"Open"_i18n, [this](){ OnSelect(); }}),
        std::make_pair(Button::B, Action{"Back"_i18n, [this](){ SetPop(); }})
    );

    const Vec2 pad{10.f, 10.f};
    const Vec4 v{75.f, 110.f, 370.f, 155.f};
    m_list = std::make_unique<List>(3, 9, m_pos, v, pad);
    m_list->SetLayout(List::Layout::GRID);
    LoadIcons();
    SetIndex(0);
}

GameToolsMenu::~GameToolsMenu() {
    if (auto* vg = App::GetVg()) {
        for (auto& item : m_items) {
            if (item.icon_texture) {
                nvgDeleteImage(vg, item.icon_texture);
                item.icon_texture = 0;
            }
        }
    }
}

void GameToolsMenu::Update(Controller* controller, TouchInfo* touch) {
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

void GameToolsMenu::Draw(NVGcontext* vg, Theme* theme) {
    MenuBase::Draw(vg, theme);
    DrawToolsGrid(vg, theme, *m_list, m_index, m_items);
}

void GameToolsMenu::OnFocusGained() {
    MenuBase::OnFocusGained();
    SetIndex(m_index);
}

void GameToolsMenu::LoadIcons() {
    auto* vg = App::GetVg();
    if (!vg) {
        return;
    }
    struct IconData { const u8* data; std::size_t size; };
    constexpr IconData icons[] = {
        { ICON_GAMES, sizeof(ICON_GAMES) },
        { ICON_SAVES, sizeof(ICON_SAVES) },
        { ICON_CHEATS, sizeof(ICON_CHEATS) },
        { ICON_EMULATORS, sizeof(ICON_EMULATORS) },
        { ICON_SHOPS, sizeof(ICON_SHOPS) },
    };
    const auto count = std::min(m_items.size(), std::size(icons));
    for (std::size_t i = 0; i < count; ++i) {
        m_items[i].icon_texture = LoadIcon(vg, icons[i].data, icons[i].size);
    }
}

void GameToolsMenu::SetIndex(s64 index) {
    m_index = index;
    if (!m_index) {
        m_list->SetYoff(0);
    }
    if (!m_items.empty()) {
        const auto& item = m_items[m_index];
        SetTitleSubHeading(item.label + " - " + item.description, true);
        SetSubHeading("");
    }
}

void GameToolsMenu::OnSelect() {
    if (!m_items.empty()) {
        m_items[m_index].action();
    }
}

} // namespace sphaira::ui::menu::tools
