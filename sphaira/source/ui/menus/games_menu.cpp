#include "ui/menus/games_menu.hpp"
#include "ui/menus/all_games_sort.hpp"
#include "ui/menus/game_menu.hpp"
#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/nup_games_internal.hpp"
#include "ui/nvg_util.hpp"
#include "ui/sidebar.hpp"
#include "utils/thread.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "log.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <memory>

namespace sphaira::ui::menu::games {
namespace {

using nup_games::Donor;
using FileGame = nup_games::Game;

// The third tab: a view over the two others. A row knows its game by id or path, because both lists change.
struct AllMenu final : grid::Menu {
    AllMenu(game::Menu& installed, std::vector<FileGame>& files, const Donor& donor, const bool& loading)
    : grid::Menu{"Games"_i18n, MenuFlag_TabBar}, m_installed{installed}, m_files{files}, m_donor{donor}, m_loading{loading} {
        SetAction(Button::B, Action{"Back"_i18n, [this]() { SetPop(); }});
        SetAction(Button::START, Action{"Options"_i18n, [this]() { Options(); }});
        grid::FixStoredLayout(m_layout);
        OnLayoutChange(m_list, m_layout.Get());
    }

    auto GetShortTitle() const -> const char* override { return "Games"; }

    void OnFocusGained() override {
        grid::Menu::OnFocusGained();
        m_installed.Reload(true);
        Rebuild();
    }

    void OnFocusLost() override {
        grid::Menu::OnFocusLost();
        m_installed.StopModsCount();
    }

    void Update(Controller* controller, TouchInfo* touch) override {
        const bool landed = m_was_loading && !m_loading; // the games from files are listed now
        m_was_loading = m_loading;
        if (m_installed.Poll() || landed) {
            Rebuild();
        }
        m_installed.CountMods();
        MenuBase::Update(controller, touch);
        m_list->OnUpdate(controller, touch, m_index, m_rows.size(), [this](bool touch, auto i) {
            if (touch && m_index == i) {
                FireAction(Button::A);
            } else {
                App::PlaySoundEffect(SoundEffect_Focus);
                SetIndex(i);
            }
        }, this);
    }

    void Draw(NVGcontext* vg, Theme* theme) override {
        MenuBase::Draw(vg, theme);
        if (m_rows.empty()) {
            gfx::drawTextArgs(vg, SCREEN_WIDTH / 2.f, (tab_bar::BOTTOM + 646.f) / 2.f, 28.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", "Empty..."_i18n.c_str());
            return;
        }
        Budget left;
        m_list->Draw(vg, theme, m_rows.size(), m_index, [this, &left](auto* vg, auto* theme, auto v, auto pos) {
            const auto& row = m_rows[pos];
            if (auto* g = File(row)) {
                DrawFile(vg, theme, v, pos == m_index, *g, left);
            } else if (auto* e = Installed(row)) {
                DrawInstalled(vg, theme, v, pos == m_index, *e, left);
            }
        });
    }

    // the games of both lists in the chosen order; the cursor stays on its game
    void Rebuild() {
        const Row current = m_rows.empty() ? Row{} : m_rows[m_index];
        const auto sort = m_sort.Get();
        m_rows.clear();
        for (const auto& g : m_files) {
            m_rows.push_back({true, g.info.title_id, g.path, g.name, static_cast<u64>(g.size)});
        }
        for (auto& e : m_installed.Entries()) {
            game::LoadControlEntry(e);
            if (sort == SortBy_Size && !App::GetProgressActive()) { // else the drawing reads them one by one
                game::LoadGameSummary(e);
            }
            m_rows.push_back({false, e.app_id, {}, e.GetName(), e.nand_size + e.sd_size + e.gc_size + e.ModsBytes()});
        }
        std::ranges::stable_sort(m_rows, [sort, descending = m_order.Get() == 1](const Row& a, const Row& b) {
            return Before(a, b, sort, descending);
        });
        const auto it = std::ranges::find_if(m_rows, [&current](const Row& r) { return r.SameGame(current); });
        SetIndex(it == m_rows.end() ? 0 : it - m_rows.begin());
        m_list->NewRows();
        m_list->EnsureVisible(m_index, m_rows.size());
    }

private:
    // reads per frame, as in the installed games' list
    struct Budget {
        int images{2}, states{4}, summaries{App::GetProgressActive() ? 0 : 1};
    };

    auto File(const Row& row) -> FileGame* {
        const auto it = std::ranges::find_if(m_files, [&row](const auto& g) { return row.file && g.path == row.path; });
        return it == m_files.end() ? nullptr : &*it;
    }

    auto Installed(const Row& row) -> game::Entry* {
        auto& entries = m_installed.Entries();
        const auto it = std::ranges::find_if(entries, [&row](const auto& e) { return !row.file && e.app_id == row.app_id; });
        return it == entries.end() ? nullptr : &*it;
    }

    void DrawFile(NVGcontext* vg, Theme* theme, const Vec4& v, bool selected, FileGame& g, Budget& left) {
        if (!g.icon_tried && left.images) {
            left.images--;
            g.icon_tried = true;
            g.image = nup_games::LoadIcon(vg, g);
        }
        const auto layout = m_layout.Get();
        const bool list = layout == grid::LayoutType_List;
        const auto icon = DrawEntry(vg, theme, layout, v, selected, g.image, g.name.c_str(), "Game from a file"_i18n.c_str(),
            grid::FormatBytes(g.size).c_str(), false, list ? nup_games::ListPills(vg, v, g, false) : 0.f);
        if (list) {
            nup_games::ListPills(vg, v, g, true);
        } else {
            nup_games::DrawTilePills(vg, icon, g);
            nup_games::DrawFitDot(vg, icon, g);
        }
    }

    void DrawInstalled(NVGcontext* vg, Theme* theme, const Vec4& v, bool selected, game::Entry& e, Budget& left) {
        if (!e.content_loaded && left.states) {
            left.states--;
            game::LoadContentState(e);
        }
        if (e.status == title::NacpLoadStatus::None) {
            title::PushAsync(e.app_id);
            e.status = title::NacpLoadStatus::Progress;
        } else if (e.status == title::NacpLoadStatus::Progress) {
            game::LoadResultIntoEntry(e, title::GetAsync(e.app_id));
        }
        if (left.images && game::LoadControlImage(e, title::GetAsync(e.app_id))) {
            left.images--;
        }
        if (!e.summary_attempted && left.summaries) {
            left.summaries--;
            game::LoadGameSummary(e);
        }

        const auto layout = m_layout.Get();
        const bool list = layout == grid::LayoutType_List;
        const auto bytes = e.nand_size + e.sd_size + e.gc_size + e.ModsBytes();
        const auto size = bytes ? grid::FormatBytes(bytes) : std::string{};
        const auto icon = DrawEntry(vg, theme, layout, v, selected, e.image, e.GetName(), e.GetAuthor(), size.c_str(), false,
            list ? game::MeasureListBadges(vg, e) : 0.f);
        if (e.on_gamecard) {
            game::DrawGameCardOutline(vg, icon);
        }
        if (e.IsArchived()) { // the home menu's cloud, as in the installed games' list
            const auto r = icon.w * 0.13f;
            const auto cx = icon.x + icon.w - r - 6, cy = icon.y + icon.h - r - 6;
            nvgBeginPath(vg);
            nvgCircle(vg, cx, cy, r);
            nvgFillColor(vg, nvgRGBA(0, 0, 0, 170));
            nvgFill(vg);
            gfx::drawCloud(vg, cx, cy, r * 1.25f, nvgRGB(255, 255, 255));
        }
        if (list) {
            game::DrawListBadges(vg, theme, v, e, bytes);
        } else {
            game::DrawGameBadges(vg, theme, icon, e);
        }
    }

    void SetIndex(s64 index) {
        m_index = index;
        if (!m_index) {
            m_list->SetYoff(0);
        }
        RemoveAction(Button::A);
        RemoveAction(Button::L3);
        SetTitleSubHeading("");
        SetSubHeading(std::to_string(m_rows.empty() ? 0 : m_index + 1) + " / " + std::to_string(m_rows.size()));
        if (m_rows.empty()) {
            return;
        }
        const auto& row = m_rows[m_index];
        if (row.file) {
            SetTitleSubHeading(row.path);
            SetAction(Button::A, Action{"Start"_i18n, [this]() { OpenFile(); }});
            return;
        }
        char id[17];
        std::snprintf(id, sizeof(id), "%016lX", row.app_id);
        SetTitleSubHeading(id);
        SetAction(Button::A, Action{"Details"_i18n, [this]() { ActInstalled(Button::A); }});
        SetAction(Button::L3, Action{"Launch"_i18n, [this]() { ActInstalled(Button::L3); }});
    }

    void OpenFile() {
        const auto* found = File(m_rows[m_index]);
        if (!found) {
            return;
        }
        nup_games::StartGame(*found, Details(*found));
    }

    // the card of a game from a file; a Switch 1 dump has one only if its name has the id
    auto Details(const FileGame& file) -> std::function<void()> {
        if (!file.info.title_id) {
            return {};
        }
        return [g = file, &donor = m_donor]() {
            nup_games::ShowInfo(g, donor, [g]() { nup_games::StartGame(g); });
        };
    }

    void ActInstalled(Button button) {
        if (const auto* e = Installed(m_rows[m_index])) {
            m_installed.Act(e - m_installed.Entries().data(), button);
        }
    }

    void Options() {
        auto options = std::make_unique<Sidebar>("All games"_i18n, Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));
        if (const auto* found = m_rows.empty() || !m_rows[m_index].file ? nullptr : File(m_rows[m_index])) {
            options->Add<SidebarEntryHeader>("ACTIONS"_i18n);
            if (auto details = Details(*found)) {
                options->Add<SidebarEntryCallback>("Details"_i18n, details, true)->SetIcon(ActionIcon::Info);
            }
            options->Add<SidebarEntryCallback>("Start with"_i18n, [g = *found]() { nup_games::ChooseLauncher(g, {}); }, true)->SetIcon(ActionIcon::Launch);
        }
        options->Add<SidebarEntryHeader>("VIEW"_i18n);
        const SidebarEntryArray::Items layouts{"List"_i18n, "Icon"_i18n, "Grid"_i18n};
        options->Add<SidebarEntryArray>("Layout"_i18n, layouts, [this](s64& i) {
            m_layout.Set(i);
            OnLayoutChange(m_list, i);
            SetIndex(0);
        }, m_layout.Get(), "Choose how games are displayed on screen."_i18n)->SetIcon(ActionIcon::Layout);
        const SidebarEntryArray::Items sorts{"Alphabetical"_i18n, "Size"_i18n, "Games from files first"_i18n, "Installed games first"_i18n};
        options->Add<SidebarEntryArray>("Sort"_i18n, sorts, [this](s64& i) {
            m_sort.Set(i);
            Rebuild();
        }, m_sort.Get(), "Select which field to sort games by."_i18n)->SetIcon(ActionIcon::Sort);
        const SidebarEntryArray::Items orders{"Ascending"_i18n, "Descending"_i18n};
        options->Add<SidebarEntryArray>("Order"_i18n, orders, [this](s64& i) {
            m_order.Set(i);
            Rebuild();
        }, m_order.Get())->SetIcon(ActionIcon::Sort);
    }

    static constexpr const char* INI_SECTION = "all_games";
    game::Menu& m_installed;
    std::vector<FileGame>& m_files;
    const Donor& m_donor;
    const bool& m_loading;
    bool m_was_loading{true};
    std::vector<Row> m_rows;
    s64 m_index{};
    std::unique_ptr<List> m_list{};
    option::OptionLong m_layout{INI_SECTION, "layout", grid::LayoutType_Grid};
    option::OptionLong m_sort{INI_SECTION, "sort", SortBy_Name};
    option::OptionLong m_order{INI_SECTION, "order", 0};
};

// The page itself: it stays while the tabs change, so the tab row does not move. The shown tab draws and
// has the buttons, as in MainMenu.
struct Shell final : Widget {
    enum { Tab_Files, Tab_Installed, Tab_All, Tab_Count };

    Shell() {
        const TimeStamp ts;
        Tab(Tab_Installed); // starts title::, which names the donor; it reads its list when it is shown
        // the donor and the game files take a while to read: on a thread, so that the page opens at once
        m_scan = std::make_unique<utils::Async>([this]() { Scan(); });
        if (!m_scan->Started()) {
            Scan();
        }
        m_tab = m_next = Tab_Files;
        m_current = Tab(m_tab);
        log_write("[Games] page up in %zu ms\n", ts.GetMs());
    }

    ~Shell() override {
        for (const auto& g : m_files) {
            if (g.image) {
                nvgDeleteImage(App::GetVg(), g.image);
            }
        }
    }

    void Update(Controller* controller, TouchInfo* touch) override {
        if (m_loading && m_scanned) {
            m_scan.reset();
            m_donor = std::move(m_found_donor);
            m_files = std::move(m_found_files);
            m_loading = false;
            if (m_files.empty() && m_next == Tab_Files) {
                m_next = Tab_Installed; // no game files: the installed games are what there is to show
            }
        }
        // game files copied over MTP, or installed, while "Games from files" or "All games" is on screen.
        // Before the tab's Update: that one may open a popup over the games as they are now
        if (m_tab != Tab_Installed && nup_games::PollTab(*m_tabs[Tab_Files]) && m_tab == Tab_All) {
            static_cast<AllMenu&>(*m_current).Rebuild();
        }
        m_current->Update(controller, touch);
        if (m_current->ShouldPop()) {
            SetPop();
        } else if (m_next != m_tab) {
            m_current->OnFocusLost();
            m_tab = m_next;
            m_current = Tab(m_tab);
            m_current->OnFocusGained();
        }
    }

    void Draw(NVGcontext* vg, Theme* theme) override { m_current->Draw(vg, theme); }

    void OnFocusGained() override {
        Widget::OnFocusGained();
        m_current->OnFocusGained();
    }

    void OnFocusLost() override {
        Widget::OnFocusLost();
        m_current->OnFocusLost();
    }

    auto IsMenu() const -> bool override { return true; }
    auto GetOpenStyle() const -> OpenStyle override { return OpenStyle::Page; }
    auto GetFooterOwner() -> Widget* override { return m_current; }
    auto GetChromeOwner() -> MenuBase* override { return m_current; }

private:
    // worker thread: it writes only m_found_*, and Update takes them when m_scanned says so
    void Scan() {
        const TimeStamp ts;
        m_found_donor = nup_games::ReadDonor();
        log_write("[Games] donor in %zu ms\n", ts.GetMs());
        m_found_files = nup_games::LoadGames(m_found_donor);
        m_scanned = true;
    }

    // a tab is made the first time it is shown, and then kept with its cursor
    auto Tab(s64 tab) -> MenuBase* {
        auto& menu = m_tabs[tab];
        if (menu) {
            return menu.get();
        }
        if (tab == Tab_Files) {
            menu = nup_games::MakeTab(m_files, m_donor, m_loading);
        } else if (tab == Tab_Installed) {
            menu = std::make_unique<game::Menu>(MenuFlag_TabBar);
        } else {
            menu = std::make_unique<AllMenu>(static_cast<game::Menu&>(*Tab(Tab_Installed)), m_files, m_donor, m_loading);
        }
        menu->SetTabBar({"Games from files"_i18n, "Installed Games"_i18n, "All games"_i18n}, tab, [this](s64 i) { m_next = i; });
        return menu.get();
    }

    Donor m_donor;
    std::vector<FileGame> m_files;
    bool m_loading{true};
    std::array<std::unique_ptr<MenuBase>, Tab_Count> m_tabs; // after what the tabs refer to
    MenuBase* m_current{};
    s64 m_tab{};
    s64 m_next{};
    Donor m_found_donor;
    std::vector<FileGame> m_found_files;
    std::atomic_bool m_scanned{};
    std::unique_ptr<utils::Async> m_scan{}; // last: joined before what it writes, and the tabs, go away
};

} // namespace

void Open() {
    App::Push<Shell>();
}

} // namespace sphaira::ui::menu::games
