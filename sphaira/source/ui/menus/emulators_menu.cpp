#include "ui/menus/emulators_menu.hpp"
#include "ui/menus/emulators_internal.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/file_icon.hpp"
#include "ui/folder_icon.hpp"
#include "ui/list.hpp"
#include "ui/nvg_util.hpp"
#include "ui/platform_icon.hpp"
#include "ui/sidebar.hpp"
#include "app.hpp"
#include "bios_download.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "option.hpp"
#include "rom_download.hpp"
#include "rom_files.hpp"
#include "rom_target.hpp"
#include "rom_unpack.hpp"

#include <algorithm>
#include <array>

namespace sphaira::ui::menu::emulators {
namespace {

enum { Tab_Card, Tab_Sets, Tab_Count };

constexpr float EMPTY_TEXT_H = 76.f; // the two lines above the tiles of an empty card
constexpr u64 REST_MS = 150;         // the cursor stays this long on a folder before its covers are read

struct Row {
    enum class Kind { Folder, Set, AddSet, Install };
    Kind kind{};
    Platform platform; // Folder, Set
    std::string name, sub;
    std::string path;  // the second line of a list row
    std::string count, size; // "Games: 9", "1.88 MB"
    std::string info;  // the last line of an action's card
    std::vector<rom::Game> games;
    rom::Collection set;
    std::string app;   // Install

    auto IsAction() const { return kind == Kind::AddSet || kind == Kind::Install; }
};

auto FolderRow(const Platform& p) -> Row {
    Row row{.kind = Row::Kind::Folder, .platform = p, .name = p.name, .sub = p.maker};
    row.path = (p.maker.empty() ? "" : p.maker + " \u00B7 ") + rom::RomsDir(p.console);
    return row;
}

auto AddSetRow() -> Row {
    Row row{.kind = Row::Kind::AddSet, .name = "Add a collection"_i18n, .sub = "Popular, search, address"_i18n};
    row.path = row.sub;
    row.info = "archive.org";
    return row;
}

// the systems with games in the folder chosen for them
auto CardRows() -> std::vector<Row> {
    std::vector<Row> rows;
    for (const auto& c : rom::Consoles()) {
        auto games = rom::ListGames(c.folder);
        if (games.empty()) continue;
        u64 bytes{};
        for (const auto& g : games) bytes += g.bytes;
        auto row = FolderRow(PlatformOf(c.folder));
        row.count = "Games: "_i18n + std::to_string(games.size());
        if (bytes) row.size = grid::FormatBytes(bytes);
        row.games = std::move(games);
        rows.push_back(std::move(row));
    }
    return rows;
}

// the systems with a collection. One the Hub does not know keeps a folder of its own: the list on the card can have any name
auto SetFolderRows() -> std::vector<Row> {
    std::vector<std::pair<std::string, int>> counts;
    for (const auto& c : rom::Consoles()) counts.emplace_back(c.folder, 0);
    for (const auto& set : rom::Collections()) {
        auto it = std::ranges::find(counts, set.console, &std::pair<std::string, int>::first);
        if (it == counts.end()) it = counts.insert(counts.end(), {set.console, 0});
        it->second++;
    }
    std::vector<Row> rows;
    for (const auto& [console, count] : counts) {
        if (!count) continue;
        rows.push_back(FolderRow(PlatformOf(console)));
        rows.back().count = "Collections: "_i18n + std::to_string(count);
    }
    rows.push_back(AddSetRow());
    return rows;
}

// the collections of one system
auto SetRows(const Platform& p) -> std::vector<Row> {
    std::vector<Row> rows;
    for (const auto& set : rom::Collections()) {
        if (set.console != p.console) continue;
        Row row{.kind = Row::Kind::Set, .platform = p, .name = set.label, .sub = "archive.org/details/" + set.item};
        row.path = row.sub;
        row.set = set;
        rows.push_back(std::move(row));
    }
    if (rom::FindConsole(p.console)) rows.push_back(AddSetRow());
    return rows;
}

auto InstallRows() -> std::vector<Row> {
    std::vector<Row> rows;
    for (const auto& app : bios::NotInstalled()) {
        rows.push_back({.kind = Row::Kind::Install, .name = bios::StoreLabel(app), .sub = "Homebrew App Store"_i18n, .path = "Homebrew App Store"_i18n, .app = app});
    }
    return rows;
}

// where the games go now: the name of the emulator, or the user's own folder
auto TargetName() -> std::string {
    const auto target = rom::CurrentTarget();
    return target == rom::Target::Tico ? "Tico" : target == rom::Target::Custom ? rom::CustomBase() : "RetroArch";
}

struct Menu final : grid::Menu {
    // both tabs; with a system: its collections, a page of its own
    explicit Menu(std::shared_ptr<Shared> shared, const Platform& only = {})
    : grid::Menu{only.console.empty() ? "Emulators"_i18n : only.name + " \u00B7 " + "Collections"_i18n, only.console.empty() ? MenuFlag_TabBar : MenuFlag_None}
    , m_shared{std::move(shared)}, m_only{only} {
        SetAction(Button::B, Action{"Back"_i18n, [this]() { SetPop(); }});
        SetAction(Button::START, Action{"Options"_i18n, [this]() { Options(); }});
        grid::FixStoredLayout(m_layout);
        Scan();
        ShowTab(HasTabBar() ? Tab_Card : Tab_Sets);
    }

    auto GetShortTitle() const -> const char* override { return "Emulators"; }

    void OnFocusGained() override {
        grid::Menu::OnFocusGained();
        m_rest.Update();
        m_covers_asked = false;                             // the page of games had its own
        if (bios::NotInstalled() != m_not_installed) Scan(); // back from the store
    }

    void Update(Controller* controller, TouchInfo* touch) override {
        MenuBase::Update(controller, touch);
        if (m_seen != m_shared->changes) Scan();
        if (m_next != m_tab) ShowTab(m_next);
        auto& view = m_views[m_tab];
        view.list->OnUpdate(controller, touch, view.index, view.rows.size(), [this](bool touch, auto i) {
            if (touch && m_views[m_tab].index == i) {
                FireAction(Button::A);
            } else {
                App::PlaySoundEffect(SoundEffect_Focus);
                SetIndex(i);
            }
        }, this);

        // the covers of the folder under the cursor wait on the card: they are there when it opens
        if (!m_covers_asked && m_rest.GetMs() >= REST_MS) {
            m_covers_asked = true;
            if (const auto& row = Current(); !row.games.empty()) m_shared->covers.Want(FirstCovers(row.platform.console, row.games), false);
        }
        m_shared->covers.Poll();
    }

    void Draw(NVGcontext* vg, Theme* theme) override {
        MenuBase::Draw(vg, theme);
        const auto& view = m_views[m_tab];
        if (m_empty && m_tab == Tab_Card) {
            const float x = 75.f, y = tab_bar::BOTTOM + 44.f;
            gfx::drawTextArgs(vg, x, y, 22.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT), "%s", "No games yet"_i18n.c_str());
            gfx::drawTextArgs(vg, x, y + 28.f, 17.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", m_empty_text.c_str());
        }
        const auto layout = m_layout.Get();
        view.list->Draw(vg, theme, view.rows.size(), view.index, [this, layout, &view](auto* vg, auto* theme, auto v, auto pos) {
            DrawRow(vg, theme, v, layout, view.rows[pos], pos == view.index);
        });
    }

private:
    struct View {
        std::vector<Row> rows;
        s64 index{};
        std::unique_ptr<List> list;
    };

    void DrawRow(NVGcontext* vg, Theme* theme, const Vec4& v, s64 layout, const Row& row, bool selected) {
        std::string info = row.info;
        if (layout == grid::LayoutType_List) {
            info = row.count.empty() || row.size.empty() ? row.count + row.size : "[" + row.count + "]  " + row.size;
        } else if (!row.IsAction()) {
            info = row.count + (row.count.empty() || row.size.empty() ? "" : " \u00B7 ") + row.size;
        }
        const auto rect = DrawEntryNoImage(vg, theme, layout, v, selected, row.name.c_str(), (layout == grid::LayoutType_List ? row.path : row.sub).c_str(), info.c_str());
        const auto radius = TileRadius(theme, layout);

        // Onyx writes the name under every tile, the other themes only over the one with the cursor: there it goes on the tile
        auto first = row.count, second = row.size;
        if (!theme->onyx) {
            second = row.count;
            first = row.name;
        }
        if (layout != grid::LayoutType_Grid) first.clear();
        const auto own = row.kind == Row::Kind::Folder ? folder_icon::Get(folder_icon::PlatformKey(row.platform.console)) : 0;
        if (own) {
            gfx::drawRect(vg, rect, nvgRGB(0x0d, 0x1a, 0x22), radius);
            file_icon::DrawCover(vg, rect, own, radius);
        } else if (row.IsAction()) {
            gfx::drawActionTile(vg, rect, radius, theme->GetColour(ThemeEntryID_TEXT_SELECTED), row.kind == Row::Kind::Install);
        } else {
            gfx::drawPlatformTile(vg, rect, row.platform.look, radius, first.empty() ? 0.f : gfx::tileStripHeight(!second.empty()));
        }
        if (!first.empty()) gfx::drawTileStrip(vg, rect, radius, first.c_str(), second.c_str(), own);
    }

    auto Current() const -> const Row& { return m_views[m_tab].rows[m_views[m_tab].index]; }

    auto Changed() const -> std::function<void()> {
        return [shared = m_shared]() { shared->changes++; };
    }

    // reads the card again; the cursor stays on its folder
    void Scan() {
        m_seen = m_shared->changes;
        rom::LoadTarget();
        m_not_installed = bios::NotInstalled();
        const auto set = [](View& view, std::vector<Row> rows) {
            const auto name = view.rows.empty() ? std::string{} : view.rows[view.index].name;
            view.rows = std::move(rows);
            const auto it = std::ranges::find(view.rows, name, &Row::name);
            view.index = it != view.rows.end() ? it - view.rows.begin() : std::clamp<s64>(view.index, 0, view.rows.size() - 1);
        };
        if (HasTabBar()) {
            auto rows = CardRows();
            m_empty = rows.empty();
            if (m_empty) {
                rows = InstallRows();
                rows.push_back(AddSetRow());
                const auto target = rom::CurrentTarget();
                const auto base = target == rom::Target::Tico ? "/tico/roms/" : target == rom::Target::Custom ? rom::CustomBase() + "/" : "/roms/";
                m_empty_text = (rows.size() > 1 ? "Install an emulator or add a collection. Your own games can go to "_i18n : "Add a collection. Your own games can go to "_i18n) + base;
            }
            set(m_views[Tab_Card], std::move(rows));
            set(m_views[Tab_Sets], SetFolderRows());
        } else {
            auto rows = SetRows(m_only);
            if (rows.empty()) { // the last collection of a system the Hub does not know
                rows.push_back(AddSetRow());
                SetPop();
            }
            set(m_views[Tab_Sets], std::move(rows));
        }
        SetLayout(m_layout.Get());
        SetIndex(m_views[m_tab].index);
    }

    void SetLayout(s64 layout) {
        for (s64 tab = 0; tab < Tab_Count; tab++) {
            auto& view = m_views[tab];
            OnLayoutChange(view.list, layout, tab == Tab_Card && m_empty ? EMPTY_TEXT_H : 0.f);
            if (!view.rows.empty()) view.list->EnsureVisible(view.index, view.rows.size());
        }
    }

    void ShowTab(s64 tab) {
        m_tab = m_next = tab;
        if (HasTabBar()) {
            RemoveAction(Button::L); // SetTabBar adds only the ways that are there
            RemoveAction(Button::R);
            SetTabBar({"On the card"_i18n, "Collections"_i18n}, tab, [this](s64 i) { m_next = i; });
        }
        SetIndex(m_views[tab].index);
    }

    void SetIndex(s64 index) {
        auto& view = m_views[m_tab];
        view.index = index;
        if (!index) view.list->SetYoff(0);
        m_rest.Update();
        m_covers_asked = false;
        SetSubHeading(std::to_string(index + 1) + " / " + std::to_string(view.rows.size()));
        const auto kind = Current().kind;
        SetAction(Button::A, Action{kind == Row::Kind::AddSet ? "Add"_i18n : kind == Row::Kind::Install ? "Install"_i18n : "Open"_i18n, [this]() { Open(); }});
    }

    void Open() {
        const auto& row = Current();
        switch (row.kind) {
            case Row::Kind::Folder:
                if (m_tab == Tab_Card) {
                    // read again: the card can have changed since this page listed it (report 98)
                    const auto games = rom::ListGames(row.platform.console);
                    if (games.size() != row.games.size()) {
                        m_shared->changes++; // the tile of this system is out of date too
                    }
                    if (!games.empty()) {
                        OpenGames(row.platform, games, m_shared);
                    }
                } else {
                    App::Push<Menu>(m_shared, row.platform);
                }
                break;
            case Row::Kind::Set: rom::OpenCollection(row.set, Changed()); break;
            case Row::Kind::AddSet: rom::AddCollection(m_only.console, Changed()); break;
            case Row::Kind::Install: bios::OpenInStore(row.app); break;
        }
    }

    void Options() {
        auto options = std::make_unique<Sidebar>("Emulators"_i18n, Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));
        if (const auto& row = Current(); row.kind == Row::Kind::Folder) {
            options->Add<SidebarEntryHeader>("THIS FOLDER"_i18n);
            folder_icon::AddOptions(options.get(), folder_icon::PlatformKey(row.platform.console), row.platform.name);
        } else if (row.kind == Row::Kind::Set) {
            options->Add<SidebarEntryHeader>("ACTIONS"_i18n);
            options->Add<SidebarEntryCallback>("Remove the collection"_i18n, [this, set = row.set]() { rom::RemoveCollection(set, Changed()); }, true)->SetIcon(ActionIcon::Delete);
        }

        options->Add<SidebarEntryHeader>("THIS SCREEN"_i18n);
        const SidebarEntryArray::Items layouts{"List"_i18n, "Icon"_i18n, "Grid"_i18n};
        options->Add<SidebarEntryArray>("Layout"_i18n, layouts, [this](s64& i) {
            m_layout.Set(i);
            SetLayout(i);
        }, m_layout.Get(), "Choose how games are displayed on screen."_i18n)->SetIcon(ActionIcon::Layout);
        if (m_only.console.empty() || rom::FindConsole(m_only.console)) {
            options->Add<SidebarEntryCallback>("Add a collection"_i18n, [this]() { rom::AddCollection(m_only.console, Changed()); }, true,
                "An archive.org item you choose; its games go to the folder of your emulator. The Hub lists no sources."_i18n)->SetIcon(ActionIcon::FolderNew);
        }

        options->Add<SidebarEntryHeader>("EMULATORS"_i18n);
        auto* target = options->Add<SidebarEntryTextBase>("Folder for games"_i18n, TargetName(), nullptr,
            "The Hub puts the downloaded games here. Every system has a folder of its own in it."_i18n);
        target->SetIcon(ActionIcon::Folder);
        target->SetCallback([target, changed = Changed()]() {
            rom::ChooseTarget([target, changed]() { // the panel waits under the question
                target->SetValue(TargetName());
                changed();
            });
        });
        bios::AddEmulatorOptions(*options);
    }

    std::shared_ptr<Shared> m_shared;
    const Platform m_only;
    std::array<View, Tab_Count> m_views;
    s64 m_tab{Tab_Sets}, m_next{Tab_Sets};
    int m_seen{};
    bool m_empty{};
    std::string m_empty_text;
    std::vector<std::string> m_not_installed;
    TimeStamp m_rest;
    bool m_covers_asked{};
    option::OptionLong m_layout{"emulators", "layout", grid::LayoutType_Grid};
};

} // namespace

auto PlatformOf(const std::string& console) -> Platform {
    const auto* known = rom::FindConsole(console);
    auto [name, maker] = rom::SplitConsoleName(known ? known->name : console.c_str());
    return {console, std::move(name), std::move(maker), rom::LookOf(console)};
}

void Open() {
    App::Push<Menu>(std::make_shared<Shared>());
}

} // namespace sphaira::ui::menu::emulators
