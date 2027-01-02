#include "ui/menus/nup_games.hpp"
#include "ui/menus/nup_games_internal.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/list.hpp"
#include "ui/marks.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/sidebar.hpp"
#include "app.hpp"
#include "content_changes.hpp"
#include "defines.hpp"
#include "option.hpp"
#include "swkbd.hpp"
#include "fs.hpp"
#include "game_file.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "nsz_unpack.hpp"
#include "nup_launch.hpp"
#include "nup_preview.hpp"
#include "nup_split_reader.hpp"
#include "remote_shop.hpp"
#include "sw2_dump.hpp"
#include "title_info.hpp"

#include <algorithm>
#include <cctype>
#include <memory>

namespace sphaira::ui::menu::nup_games {

namespace {

using game_file::SplitReader;
using namespace sphaira::nup_launch;
using nup_preview::Fit;

constexpr int MAX_DEPTH = 4; // Games/<series>/<game>/<parts>

// whether a delete of `path` takes `extra` too. Its own NSZ stays: it can be the only good copy of the game.
auto GoesWith(const std::string& path, const std::string& extra) -> bool {
    return FolderKey(nsz::NspPath(extra)) != FolderKey(path);
}

auto Preview(fs::FsNativeSd& sd, const std::string& path, s64 size) -> nup_preview::Preview {
    if (size < 0) return {};
    auto file = SplitReader(sd, path, size);
    const auto read = [&file](uint64_t at, void* out, size_t n) { return file.Read(at, out, n); };
    // Read() checks actual availability; the first part need not hold the entire header.
    return nup_preview::Read(read, path.ends_with(".001") ? UINT64_MAX : static_cast<uint64_t>(size));
}

void Scan(fs::FsNativeSd& sd, const std::string& dir, int depth, std::vector<Game>& out) {
    fs::Dir d;
    if (R_FAILED(sd.OpenDirectory(fs::FsPath{dir}, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &d))) {
        return;
    }
    std::vector<FsDirectoryEntry> entries;
    if (R_FAILED(d.ReadAll(entries))) {
        return;
    }
    d.Close();
    for (const auto& e : entries) {
        const std::string name = e.name;
        const auto path = dir + "/" + name;
        if (e.type == FsDirEntryType_Dir) {
            if (depth < MAX_DEPTH && !SkipFolder(name)) {
                Scan(sd, path, depth + 1, out);
            }
            continue;
        }
        if (name.ends_with(".nro") || name.ends_with(".NRO")) {
            continue;
        }
        // the same folder can be reached from two roots (N Launcher's folder is one of ours)
        if (std::ranges::any_of(out, [&path](const Game& g) { return sphaira::path::EqualsIC(g.path, path); })) {
            continue;
        }
        if (const auto sw1 = Switch1Dump(name); sw1 != Switch1::No) {
            // the later parts of a split dump go with its first
            if (Switch1Whole(name) == FolderKey(name) || name.ends_with(".001")) {
                out.push_back(Switch1Row(sd, path, e.file_size, sw1 == Switch1::Other));
            }
            continue;
        }
        auto info = Preview(sd, path, e.file_size);
        if (info.ok) {
            auto title = info.title.empty() ? DisplayName(path) : info.title;
            out.push_back({path, std::move(title), e.file_size, std::move(info)});
        }
    }
}

// the user's folders of the last LoadGames: others mean that the list is stale
std::vector<std::string> g_listed_folders;

// every game of the standard folders and the user's own, by name
auto ScanAll(fs::FsNativeSd& sd) -> std::vector<Game> {
    std::vector<Game> out;
    for (const auto& folder : StandardFolders(sd)) {
        Scan(sd, folder, 0, out);
    }
    for (const auto& folder : GameFolders()) {
        Scan(sd, folder, 0, out);
    }
    GroupSwitch1(out);
    std::ranges::sort(out, [](const auto& a, const auto& b) { return a.name < b.name; });
    return out;
}

enum SortBy { SortBy_Name, SortBy_Size, SortBy_Fit, SortBy_Console };

struct Menu final : grid::Menu {
    // the tick of a shown row (ui/marks.hpp). Above its users: the type is deduced.
    auto Mark() {
        return [this](size_t i) -> bool& { return m_all[m_view[i]].selected; };
    }

    auto IsMarkRow() -> bool override { return marks::Count(m_view.size(), Mark()) > 0; }

    Menu(std::vector<Game>& games, const Donor& donor, const bool& loading)
    : grid::Menu{"Games"_i18n, MenuFlag_TabBar}, m_all{games}, m_donor{donor}, m_loading{loading} {
        // the buttons of the installed games' list: X ticks, Y inverts, B drops the ticks.
        SetAction(Button::B, Action{"Back"_i18n, [this]() {
            if (marks::Count(m_view.size(), Mark())) {
                marks::SetAll(m_view.size(), false, Mark());
                return;
            }
            SetPop();
        }});
        SetAction(Button::A, Action{"Start"_i18n, [this]() {
            if (!m_view.empty()) {
                StartGame(Current(), [this] { Details(); });
            }
        }});
        SetAction(Button::X, Action{"Select"_i18n, [this]() {
            if (const auto next = marks::Toggle(m_view.size(), m_index, Mark()); next != m_index) {
                SetIndex(next);
                m_list->EnsureVisible(m_index, m_view.size());
            }
        }});
        SetAction(Button::Y, Action{"Invert"_i18n, [this]() { marks::OnY(m_view.size(), Mark()); }});
        SetAction(Button::START, Action{"Options"_i18n, [this]() { Options(); }});
        grid::FixStoredLayout(m_layout);
        SetLayout(m_layout.Get());
        Refresh();
        Land();
    }

    auto GetShortTitle() const -> const char* override { return "NUP"; }

    // the game's card may have switched or deleted a mod
    void OnFocusGained() override {
        grid::Menu::OnFocusGained();
        Land();
        // folders changed on their page or in the file browser, or a game's file was unpacked, moved or deleted.
        // Not while the list is being made: a Reload here would read the card on this thread at the same time
        if (!m_loading && (GameFolders() != g_listed_folders || ListStale(m_all))) {
            Reload();
        }
        if (!m_view.empty() && Current().info.title_id) {
            auto& g = m_all[m_view[m_index]];
            g.mods = mods::LoadLoaderMods(g.info.title_id);
        }
    }

    // the same while the list is on screen; the cursor stays on its game. true when it was read again
    auto Poll() -> bool {
        const bool ticked = std::ranges::any_of(m_all, [](const Game& g) { return g.selected; });
        if (m_loading || !m_watch.Due(armTicksToNs(armGetSystemTick()), ticked || App::GetProgressActive())) {
            return false;
        }
        const auto path = m_view.empty() ? std::string{} : Current().path;
        const auto yoff = m_list->GetYoff();
        Reload(); // it puts the list at the top
        const auto it = std::ranges::find_if(m_view, [&](auto i) { return m_all[i].path == path; });
        if (it != m_view.end()) {
            m_list->SetYoff(yoff);
            SetIndex(it - m_view.begin());
            m_list->EnsureVisible(m_index, m_view.size());
        }
        return true;
    }

    void Update(Controller* controller, TouchInfo* touch) override {
        Land();
        MenuBase::Update(controller, touch);
        m_list->OnUpdate(controller, touch, m_index, m_view.size(), [this](bool touch, auto i) {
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
        if (m_loading) {
            gfx::drawTextArgs(vg, SCREEN_WIDTH / 2.f, (tab_bar::BOTTOM + 646.f) / 2.f, 28.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", "Loading..."_i18n.c_str());
            return;
        }
        if (m_view.empty() && !m_all.empty()) { // the search hides every game
            gfx::drawTextArgs(vg, SCREEN_WIDTH / 2.f, (tab_bar::BOTTOM + 646.f) / 2.f, 28.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", "Empty..."_i18n.c_str());
            return;
        }
        if (m_view.empty()) {
            const float cx = SCREEN_WIDTH / 2.f, cy = (tab_bar::BOTTOM + 646.f) / 2.f;
            gfx::drawTextArgs(vg, cx, cy - 20.f, 28.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT), "%s", "No games found."_i18n.c_str());
            gfx::drawTextArgs(vg, cx, cy + 20.f, 20.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", "Put .nup / .nsp / .nsz / .xci files (or all parts of a split one) in /Games on the card."_i18n.c_str());
            gfx::drawTextArgs(vg, cx, cy + 50.f, 20.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", "Or add your own folder: open Options and choose Game folders."_i18n.c_str());
            return;
        }

        const auto layout = m_layout.Get();
        const bool any_marked = marks::Count(m_view.size(), Mark()) > 0;
        bool loaded_icon = false; // one icon per frame: each is a read from the card
        m_list->Draw(vg, theme, m_view.size(), m_index, [this, layout, any_marked, &loaded_icon](auto* vg, auto* theme, auto v, auto pos) {
            auto& g = m_all[m_view[pos]];
            if (!g.icon_tried && !loaded_icon) {
                g.icon_tried = loaded_icon = true;
                g.image = LoadIcon(vg, g);
            }
            const bool selected = pos == m_index;
            if (layout == grid::LayoutType_List) {
                if (selected) {
                    gfx::drawRectOutline(vg, theme, 4.f, v, 5.f);
                } else {
                    DrawElement(v, ThemeEntryID_GRID);
                }
                if (g.selected) {
                    gfx::drawMarkedRow(vg, theme, v);
                }
                DrawListRow(vg, theme, v, selected, g, selected ? m_row_text : m_idle_text);
                return;
            }
            const auto memory = npdm::Describe(g.info.memory);
            const auto icon = DrawEntry(vg, theme, layout, v, selected, g.image, g.name.c_str(), memory.c_str(), grid::FormatBytes(g.size).c_str(), g.selected);
            DrawTilePills(vg, icon, g);
            DrawFitDot(vg, icon, g);
            DrawSelectionMark(vg, theme, layout, v, v, g.selected, any_marked);
        });
    }

private:
    auto Current() -> Game& { return m_all[m_view[m_index]]; }

    // once, when the caller has listed the games
    void Land() {
        if (!m_waiting || m_loading) {
            return;
        }
        m_waiting = false;
        if (m_donor.limits.ok) {
            m_donor_text = "Donor"_i18n + ": " + m_donor.name + " \xC2\xB7 " + m_donor.memory;
        }
        Refresh();
        if (GameFolders() != g_listed_folders) { // changed on their page while the list was being made
            Reload();
        }
    }

    // the shown games: the search filter, then the sort
    void Refresh() {
        auto query = m_query;
        std::ranges::transform(query, query.begin(), ::tolower);
        m_view.clear();
        for (size_t i = 0; i < m_all.size(); i++) {
            auto name = m_all[i].name;
            std::ranges::transform(name, name.begin(), ::tolower);
            if (name.find(query) != std::string::npos) {
                m_view.push_back(i);
            } else {
                m_all[i].selected = false; // a hidden tick would join a later Delete unseen
            }
        }
        const auto sort = m_sort.Get();
        const bool descending = m_order.Get() == 1;
        std::ranges::stable_sort(m_view, [&](size_t x, size_t y) {
            const auto& a = m_all[x];
            const auto& b = m_all[y];
            // fits first, then the unknown ones, then too big
            const auto rank = [](Fit f) { return f == Fit::Fits ? 0 : f == Fit::Unknown ? 1 : 2; };
            int c = sort == SortBy_Size ? (a.size > b.size) - (a.size < b.size)
                  : sort == SortBy_Fit ? rank(a.fit) - rank(b.fit)
                  : sort == SortBy_Console ? a.switch1 - b.switch1 : 0; // Switch 2 first
            if (!c) {
                c = a.name.compare(b.name);
            }
            return descending ? c > 0 : c < 0;
        });
        SetIndex(0);
    }

    void Options() {
        auto options = std::make_unique<Sidebar>("Games from files"_i18n, Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));
        if (!m_view.empty()) {
            // what is done with the ticked games, or with the one under the cursor
            std::vector<std::string> targets;
            std::vector<Game> rows;
            for (const auto i : marks::Targets(m_view.size(), m_index, Mark())) {
                targets.push_back(m_all[m_view[i]].path);
                rows.push_back(m_all[m_view[i]]);
            }
            options->Add<SidebarEntryHeader>("ACTIONS"_i18n);
            if (targets.size() == 1) {
                if (targets.front() == Current().path) { // not some other ticked game
                    if (Current().info.title_id) {
                        options->Add<SidebarEntryCallback>("Details"_i18n, [this]() { Details(); }, true)->SetIcon(ActionIcon::Info);
                    }
                    options->Add<SidebarEntryCallback>("Start with"_i18n, [g = Current()]() { ChooseLauncher(g, {}); }, true)->SetIcon(ActionIcon::Launch);
                }
                const auto folder = targets.front().substr(0, targets.front().find_last_of('/'));
                options->Add<SidebarEntryCallback>("Open in file browser"_i18n, [folder]() {
                    constexpr filebrowser::FsEntry sd{"microSD card", "/", filebrowser::FsType::Sd};
                    App::Push<filebrowser::Menu>(MenuFlag_None, sd, fs::FsPath{folder.empty() ? "/" : folder});
                }, true)->SetIcon(ActionIcon::Folder);
            }
            AddFileOptions(*options, rows);
            const auto count = targets.size() > 1 ? " (" + std::to_string(targets.size()) + ")" : std::string{};
            options->Add<SidebarEntryCallback>("Delete"_i18n + count, [this, targets]() { Delete(targets); }, true,
                "Delete the NUP file, and every part of a split one."_i18n)->SetIcon(ActionIcon::Delete);
        }
        options->Add<SidebarEntryHeader>("VIEW"_i18n);
        options->Add<SidebarEntryCallback>("Game folders"_i18n, []() { OpenGameFolders(); }, true,
            "See where games are searched. Add, change or remove your own folders."_i18n)->SetIcon(ActionIcon::Folder);
        options->Add<SidebarEntryCallback>("Search"_i18n, [this]() {
            std::string out;
            if (R_SUCCEEDED(swkbd::ShowText(out, "Search games"_i18n.c_str(), m_query.c_str(), 0, 128))) {
                m_query = out;
                Refresh();
            }
        }, m_query.empty() ? "Show only games whose name contains what you type."_i18n : "Searching for: "_i18n + m_query)->SetIcon(ActionIcon::Search);
        if (!m_query.empty()) {
            options->Add<SidebarEntryCallback>("Clear search"_i18n, [this]() {
                m_query.clear();
                Refresh();
            }, "Show every game again."_i18n)->SetIcon(ActionIcon::Undo);
        }
        const SidebarEntryArray::Items layouts{"List"_i18n, "Icon"_i18n, "Grid"_i18n};
        options->Add<SidebarEntryArray>("Layout"_i18n, layouts, [this](s64& i) {
            m_layout.Set(i);
            SetLayout(i);
            SetIndex(0);
        }, m_layout.Get(), "Choose how games are displayed on screen."_i18n)->SetIcon(ActionIcon::Layout);
        const SidebarEntryArray::Items sorts{"Alphabetical"_i18n, "Size"_i18n, "Enough memory"_i18n, "Switch 2 / Switch 1"_i18n};
        options->Add<SidebarEntryArray>("Sort"_i18n, sorts, [this](s64& i) {
            m_sort.Set(i);
            Refresh();
        }, m_sort.Get(), "Select which field to sort games by."_i18n)->SetIcon(ActionIcon::Sort);
        const SidebarEntryArray::Items orders{"Ascending"_i18n, "Descending"_i18n};
        options->Add<SidebarEntryArray>("Order"_i18n, orders, [this](s64& i) {
            m_order.Set(i);
            Refresh();
        }, m_order.Get())->SetIcon(ActionIcon::Sort);
    }

    // the list from the card again, in the same vector: the other tabs hold it
    void Reload() {
        for (const auto& g : m_all) {
            if (g.image) {
                nvgDeleteImage(App::GetVg(), g.image);
            }
        }
        m_watch.Looked();
        m_all = LoadGames(m_donor);
        Refresh();
    }

    void Details() {
        if (!m_view.empty() && Current().info.title_id) { // a Switch 1 dump: only if its name has the id
            ShowInfo(Current(), m_donor, [g = Current()] { StartGame(g); });
        }
    }

    // the list rows are taller here than in the other lists: a bigger icon and a line of pills
    void SetLayout(s64 layout) {
        OnLayoutChange(m_list, layout);
        m_row_text = {};
        if (layout == grid::LayoutType_List) {
            const float dy = HeaderShift();
            const Vec4 content{40, 97 + dy, 1200, 539 - dy};
            m_list = std::make_unique<List>(1, 4, content, Vec4{75, 110 + dy, 1130, LIST_ROW_H}, Vec2{0, 2});
        }
    }

    auto Find(const std::string& path) {
        return std::ranges::find_if(m_all, [&path](const Game& e) { return e.path == path; });
    }

    // another copy of the game in its folder that is not deleted still needs the update and DLC
    bool SharesExtras(const Game& game, const std::vector<std::string>& deleted) {
        return std::ranges::any_of(m_all, [&](const Game& o) {
            return o.switch1 && o.path != game.path && o.info.title_id == game.info.title_id
                && o.path.substr(0, o.path.find_last_of('/')) == game.path.substr(0, game.path.find_last_of('/'))
                && std::ranges::find(deleted, o.path) == deleted.end();
        });
    }

    // `paths`: games of the list, at least one
    void Delete(const std::vector<std::string>& paths) {
        std::string question;
        int image{};
        if (paths.size() == 1) {
            const auto it = Find(paths.front());
            if (it == m_all.end()) {
                return;
            }
            question = "Are you sure you want to delete "_i18n + it->name + "?";
            image = it->image;
        } else {
            question = "Delete the selected games?"_i18n + " (" + std::to_string(paths.size()) + ")";
            for (size_t i = 0; i < paths.size() && i < 4; i++) {
                if (const auto it = Find(paths[i]); it != m_all.end()) {
                    question += "\n" + it->name;
                }
            }
            if (paths.size() > 4) {
                question += "\n...";
            }
        }
        if (std::ranges::any_of(paths, [this, &paths](const auto& path) {
                const auto it = Find(path);
                return it != m_all.end() && !SharesExtras(*it, paths)
                    && std::ranges::any_of(it->extras, [&path](const auto& extra) { return GoesWith(path, extra); });
            })) {
            question += "\n" + "Its update and DLC files are deleted too."_i18n;
        }
        App::Push<OptionBox>(question, "Back"_i18n, "Delete"_i18n, 0, [this, paths](auto op) {
            if (!op || !*op) {
                return;
            }
            fs::FsNativeSd sd;
            Result rc{};
            bool kept{};
            for (const auto& path : paths) {
                Result failed{};
                auto files = DumpFiles(sd, path);
                if (const auto it = Find(path); it != m_all.end() && !it->extras.empty()) {
                    if (SharesExtras(*it, paths)) {
                        kept = true;
                    } else {
                        for (const auto& extra : it->extras) {
                            if (!GoesWith(path, extra)) {
                                kept = true; // it gets a row of its own
                                continue;
                            }
                            std::ranges::copy(DumpFiles(sd, extra), std::back_inserter(files));
                        }
                    }
                }
                for (const auto& file : files) {
                    log_write("[NUP] delete %s\n", file.c_str());
                    if (const auto r = sd.DeleteFile(fs::FsPath{file}); R_FAILED(r)) {
                        failed = r;
                    }
                }
                if (R_FAILED(failed)) {
                    rc = failed; // it stays in the list
                    continue;
                }
                if (const auto it = Find(path); it != m_all.end()) {
                    if (it->image) {
                        nvgDeleteImage(App::GetVg(), it->image);
                    }
                    m_all.erase(it);
                }
            }
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, "Could not delete the game."_i18n);
            }
            kept ? Reload() : Refresh();
        }, image);
    }

    void SetIndex(s64 index) {
        m_index = m_view.empty() ? 0 : std::clamp<s64>(index, 0, m_view.size() - 1);
        if (!m_index) {
            m_list->SetYoff(0);
        }
        if (m_view.empty()) {
            SetTitleSubHeading(m_donor_text);
            this->SetSubHeading("0 / 0");
            return;
        }
        char id[17];
        std::snprintf(id, sizeof(id), "%016lX", Current().info.title_id);
        SetTitleSubHeading(m_donor_text.empty() ? std::string{id} : m_donor_text);
        this->SetSubHeading(std::to_string(m_index + 1) + " / " + std::to_string(m_view.size()));
    }

    static constexpr const char* INI_SECTION = "nup_games";
    std::vector<Game>& m_all; // the Games screen owns it: the "All games" tab shows the same games
    std::vector<size_t> m_view; // indexes into m_all
    std::string m_query;
    const Donor& m_donor;
    const bool& m_loading;
    bool m_waiting{true}; // Land() has not run yet
    ContentWatch m_watch{}; // installs and transfers since the files were listed
    std::string m_donor_text;
    RowText m_row_text{};  // the selected row scrolls its long name and path
    RowText m_idle_text{}; // the other rows only clip
    s64 m_index{};
    std::unique_ptr<List> m_list{};
    option::OptionLong m_layout{INI_SECTION, "layout", grid::LayoutType_List};
    option::OptionLong m_sort{INI_SECTION, "sort", SortBy_Name};
    option::OptionLong m_order{INI_SECTION, "order", 0};
};

} // namespace

auto Titles() -> std::vector<std::pair<u64, std::string>> {
    fs::FsNativeSd sd;
    std::vector<std::pair<u64, std::string>> out;
    for (const auto& g : ScanAll(sd)) {
        const auto id = g.info.title_id;
        if (id && std::ranges::none_of(out, [id](const auto& o) { return o.first == id; })) {
            out.emplace_back(id, g.name);
        }
    }
    return out;
}

auto LoadGames(const Donor& donor) -> std::vector<Game> {
    TimeStamp ts;
    fs::FsNativeSd sd;
    g_listed_folders = GameFolders();
    auto games = ScanAll(sd);
    // an update NUP beside its base marks the base too; mods and split parts for the pills and details
    for (auto& g : games) {
        // (a Switch 1 update counts only in its game's folder: GroupSwitch1)
        g.update_beside = std::ranges::any_of(games, [&g](const Game& o) {
            return &o != &g && !o.switch1 && !g.switch1 && o.info.title_id == g.info.title_id && o.info.has_update && !o.info.has_base;
        });
        const auto files = DumpFiles(sd, g.path);
        g.parts = static_cast<u32>(files.size());
        auto file = SplitReader(sd, g.path, g.size);
        g.size = static_cast<s64>(file.Size());
        if (g.info.title_id) {
            g.mods = mods::LoadLoaderMods(g.info.title_id);
        }
        g.fit = nup_preview::Fits(g.info.memory, donor.limits);
    }
    log_write("[NUP] %zu games from files in %zu ms\n", games.size(), ts.GetMs());
    return games;
}

auto ReadDonor() -> Donor {
    Donor out;
    u64 program_id{};
    if (App::IsApplication() && R_SUCCEEDED(svcGetInfo(&program_id, InfoType_ProgramId, CUR_PROCESS_HANDLE, 0))) {
        const u64 app_id = program_id & ~u64{0xFFF};
        out.limits = sw2dump::Memory(app_id);
        if (out.limits.ok) {
            out.memory = npdm::Describe(out.limits);
        }
        const auto* t = title::Get(app_id);
        char id[17];
        std::snprintf(id, sizeof(id), "%016lX", app_id);
        out.id = app_id;
        out.name = t && t->lang.name[0] ? t->lang.name : id;
        log_write("[NUP] donor %016lX %s\n", app_id, out.memory.c_str());
    }
    return out;
}

auto LoadIcon(NVGcontext* vg, const Game& g) -> int {
    if (g.switch1) {
        auto data = game_file::ReadIcon(g.path);
        return data.empty() ? 0 : nvgCreateImageMem(vg, 0, data.data(), data.size());
    }
    if (!g.info.icon_size) {
        return 0;
    }
    fs::FsNativeSd sd;
    fs::File first;
    s64 first_size{};
    if (R_FAILED(sd.OpenFile(fs::FsPath{g.path}, FsOpenMode_Read, &first)) ||
        R_FAILED(first.GetSize(&first_size)) || first_size < 0) return 0;
    std::vector<u8> data(g.info.icon_size);
    auto file = SplitReader(sd, g.path, first_size);
    if (!file.Read(g.info.icon_at, data.data(), data.size())) {
        return 0;
    }
    return nvgCreateImageMem(vg, 0, data.data(), data.size());
}

auto MakeTab(std::vector<Game>& games, const Donor& donor, const bool& loading) -> std::unique_ptr<MenuBase> {
    return std::make_unique<Menu>(games, donor, loading);
}

auto PollTab(MenuBase& tab) -> bool {
    return static_cast<Menu&>(tab).Poll();
}

} // namespace sphaira::ui::menu::nup_games
