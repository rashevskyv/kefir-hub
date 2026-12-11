#include "ui/menus/nup_games.hpp"
#include "ui/menus/nup_games_internal.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/menus/ghdl_internal.hpp"
#include "ui/list.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "ui/sidebar.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "option.hpp"
#include "swkbd.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "nro.hpp"
#include "nup_launch.hpp"
#include "nup_preview.hpp"
#include "remote_shop.hpp"
#include "sw2_dump.hpp"
#include "title_info.hpp"

#include <algorithm>
#include <cctype>
#include <memory>

namespace sphaira::ui::menu::nup_games {
namespace {

using namespace sphaira::nup_launch;
using nup_preview::Fit;

constexpr int MAX_DEPTH = 4; // Games/<series>/<game>/<parts>

auto Preview(fs::FsNativeSd& sd, const std::string& path, s64 size) -> nup_preview::Preview {
    fs::File f;
    if (R_FAILED(sd.OpenFile(fs::FsPath{path}, FsOpenMode_Read, &f))) {
        return {};
    }
    const auto read = [&f](uint64_t at, void* out, size_t n) {
        u64 got{};
        return R_SUCCEEDED(f.Read(static_cast<s64>(at), out, n, FsReadOption_None, &got)) && got == n;
    };
    return nup_preview::Read(read, static_cast<uint64_t>(size));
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
        if (std::ranges::any_of(out, [&path](const Game& g) { return g.path == path; })) {
            continue;
        }
        if (const auto sw1 = Switch1Dump(name); sw1 != Switch1::No) {
            if (sw1 == Switch1::Game) {
                Game g{path, Switch1Name(path), e.file_size};
                g.switch1 = true;
                if (u64 id{}; shop::ParseTitleId(path, id)) { // all that is known without unpacking it
                    g.info.title_id = id & ~u64{0xFFF};
                }
                out.push_back(std::move(g));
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

// every game of the scan folders and N Launcher's own, by name
auto ScanAll(fs::FsNativeSd& sd) -> std::vector<Game> {
    std::vector<Game> out;
    for (const auto* root : SCAN_ROOTS) {
        Scan(sd, root, 0, out);
    }
    std::vector<u8> cfg;
    if (R_SUCCEEDED(sd.read_entire_file(fs::FsPath{NLAUNCHER_CFG}, cfg))) {
        if (const auto folder = NLauncherGamesFolder({reinterpret_cast<const char*>(cfg.data()), cfg.size()}); !folder.empty()) {
            Scan(sd, folder, 0, out);
        }
    }
    std::ranges::sort(out, [](const auto& a, const auto& b) { return a.name < b.name; });
    return out;
}

auto FindFirst(std::span<const char* const> paths) -> std::string {
    fs::FsNativeSd sd;
    for (const auto* p : paths) {
        if (sd.FileExists(fs::FsPath{p})) {
            return p;
        }
    }
    return {};
}

// a NUP starts at once. A Switch 1 dump opens BreRun's library: only its card there (A) starts
// the LayeredFS runtime; no argument does, and --switch1-menu opens Compatibility mode (r129).
void LaunchBreRun(const std::string& brerun, const Game& game) {
    const auto args = game.switch1 ? std::string{} : LaunchArg(game.path);
    log_write("[NUP] %s via %s %s\n", game.path.c_str(), brerun.c_str(), args.c_str());
    if (R_FAILED(nro_launch(brerun, args))) {
        App::Push<OptionBox>("NX2 BreRun could not start."_i18n, "OK"_i18n);
    }
}

void DownloadBreRun(Game game) {
    App::Push<ProgressBox>(0, "NX2 BreRun"_i18n, "", [](auto pbox) -> Result {
        std::vector<gh::GhApiEntry> releases;
        R_TRY(gh::DownloadReleaseJsonJson(pbox, BRERUN_RELEASE_API, releases));
        // the asset name has the version in it: nx2-brerun-v0.8.15.nro
        for (const auto& a : releases.front().assets) {
            if (a.name.starts_with("nx2-brerun") && a.name.ends_with(".nro")) {
                const gh::AssetEntry target{.path = BRERUN_PATHS[0]};
                return gh::DownloadApp(pbox, a, &target);
            }
        }
        return Result_GhdlEmptyAsset;
    }, [game](Result rc) {
        if (R_SUCCEEDED(rc)) {
            LaunchBreRun(BRERUN_PATHS[0], game);
        } else if (rc != Result_TransferCancelled) {
            App::PushErrorBox(rc, "NX2 BreRun download failed!"_i18n);
        }
    });
}

// N Launcher prepares the game (its code into a cache) before its loader runs, so the loader is started
// directly only once N Launcher has put it on the card; otherwise N Launcher itself opens.
void LaunchNLauncher(const std::string& nlauncher, const Game& game, bool direct) {
    Result rc;
    if (direct) {
        const auto args = NLauncherArgs(game.path, nlauncher);
        log_write("[NUP] %s via %s %s\n", game.path.c_str(), NLAUNCHER_LOADER, args.c_str());
        rc = args.empty() ? Result{1} : nro_launch(NLAUNCHER_LOADER, args);
    } else {
        log_write("[NUP] open %s for %s\n", nlauncher.c_str(), game.path.c_str());
        rc = nro_launch(nlauncher);
    }
    if (R_FAILED(rc)) {
        App::Push<OptionBox>("N Launcher could not start."_i18n, "OK"_i18n);
    }
}

enum SortBy { SortBy_Name, SortBy_Size, SortBy_Fit };

// the game file and the later parts of a split one beside it
auto DumpFiles(fs::FsNativeSd& sd, const std::string& path) -> std::vector<std::string> {
    std::vector<std::string> out{path};
    const auto slash = path.find_last_of('/');
    const auto prefix = path.substr(0, slash + 1);
    fs::Dir d;
    std::vector<FsDirectoryEntry> entries;
    if (R_FAILED(sd.OpenDirectory(fs::FsPath{slash ? path.substr(0, slash) : "/"}, FsDirOpenMode_ReadFiles, &d)) || R_FAILED(d.ReadAll(entries))) {
        return out;
    }
    d.Close();
    for (const auto& e : entries) {
        const auto other = prefix + e.name;
        if (!SameDump(path, other)) {
            continue;
        }
        fs::File f;
        u8 head[4]{};
        u64 got{};
        if (R_SUCCEEDED(sd.OpenFile(fs::FsPath{other}, FsOpenMode_Read, &f)) &&
            R_SUCCEEDED(f.Read(0, head, sizeof(head), FsReadOption_None, &got)) && IsNupHeader({head, got})) {
            continue; // a NUP of its own
        }
        out.push_back(other);
    }
    return out;
}

// A: the launchers that can start the game, and its details
void ChooseLauncher(const Game& game, std::function<void()> details) {
    const auto nlauncher = FindFirst(NLAUNCHER_PATHS);
    const bool loader = !nlauncher.empty() && fs::FsNativeSd{}.FileExists(fs::FsPath{NLAUNCHER_LOADER});
    const auto brerun = FindFirst(BRERUN_PATHS);

    struct Choice {
        std::string label;
        std::function<void()> run;
    };
    std::vector<Choice> choices;
    if (loader && !game.switch1) {
        choices.push_back({"N Launcher: start this game"_i18n, [=] { LaunchNLauncher(nlauncher, game, true); }});
    }
    if (!nlauncher.empty() && !game.switch1) {
        choices.push_back({"Open N Launcher"_i18n, [=] { LaunchNLauncher(nlauncher, game, false); }});
    }
    if (!brerun.empty()) {
        choices.push_back({game.switch1 ? "NX2 BreRun: game library"_i18n : "NX2 BreRun"_i18n, [=] { LaunchBreRun(brerun, game); }});
    } else {
        choices.push_back({"NX2 BreRun (download)"_i18n, [=] { DownloadBreRun(game); }});
    }
    if (details && game.info.title_id) {
        choices.push_back({"Details"_i18n, std::move(details)});
    }

    PopupList::Items items;
    for (const auto& c : choices) {
        items.push_back(c.label);
    }
    App::Push<PopupList>("Start with"_i18n, items, [choices](auto op) {
        if (op && *op >= 0 && *op < static_cast<s64>(choices.size())) {
            choices[*op].run();
        }
    });
}

struct Menu final : grid::Menu {
    Menu(MenuBase* games, std::vector<Game> entries, npdm::Memory donor, Donor info)
    : grid::Menu{"NUP games"_i18n, MenuFlag_TabBar}, m_all{std::move(entries)}, m_donor{donor}, m_donor_info{std::move(info)} {
        for (auto& g : m_all) {
            g.fit = nup_preview::Fits(g.info.memory, m_donor);
        }
        if (m_donor.ok) {
            m_donor_info.memory = npdm::Describe(m_donor);
            m_donor_text = "Donor"_i18n + ": " + m_donor_info.name + " \xC2\xB7 " + m_donor_info.memory;
        }
        SetTabBar({"Installed Games"_i18n, "NUP games"_i18n}, 1, [this](s64 tab) {
            if (tab == 0) {
                SetPop();
            }
        });
        SetAction(Button::B, Action{"Back"_i18n, [this, games]() {
            games->SetPop();
            SetPop();
        }});
        SetAction(Button::A, Action{"Start with"_i18n, [this]() {
            if (!m_view.empty()) {
                ChooseLauncher(Current(), [this] { Details(); });
            }
        }});
        SetAction(Button::Y, Action{"Details"_i18n, [this]() { Details(); }});
        SetAction(Button::START, Action{"Options"_i18n, [this]() { Options(); }});
        SetLayout(m_layout.Get());
        Refresh();
    }

    ~Menu() override {
        for (const auto& g : m_all) {
            if (g.image) {
                nvgDeleteImage(App::GetVg(), g.image);
            }
        }
    }

    auto GetShortTitle() const -> const char* override { return "NUP"; }

    // the game's card may have switched or deleted a mod
    void OnFocusGained() override {
        grid::Menu::OnFocusGained();
        if (!m_view.empty() && Current().info.title_id) {
            auto& g = m_all[m_view[m_index]];
            g.mods = mods::LoadLoaderMods(g.info.title_id);
        }
    }

    void Update(Controller* controller, TouchInfo* touch) override {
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
        if (m_view.empty() && !m_all.empty()) { // the search hides every game
            gfx::drawTextArgs(vg, SCREEN_WIDTH / 2.f, (tab_bar::BOTTOM + 646.f) / 2.f, 28.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", "Empty..."_i18n.c_str());
            return;
        }
        if (m_view.empty()) {
            const float cx = SCREEN_WIDTH / 2.f, cy = (tab_bar::BOTTOM + 646.f) / 2.f;
            gfx::drawTextArgs(vg, cx, cy - 20.f, 28.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT), "%s", "No NUP games found"_i18n.c_str());
            gfx::drawTextArgs(vg, cx, cy + 20.f, 20.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", "Put .nup files (or all parts of a split one) in /Games on the card."_i18n.c_str());
            return;
        }

        const auto layout = m_layout.Get();
        if (layout == grid::LayoutType_HbMenu) {
            const auto& g = Current();
            DrawHbMenuHeader(vg, theme, g.image, g.name.c_str(), npdm::Describe(g.info.memory).c_str(), grid::FormatBytes(g.size).c_str(), g.path.c_str());
        }

        bool loaded_icon = false; // one icon per frame: each is a read from the card
        m_list->Draw(vg, theme, m_view.size(), m_index, [this, layout, &loaded_icon](auto* vg, auto* theme, auto v, auto pos) {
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
                DrawListRow(vg, theme, v, selected, g, selected ? m_row_text : m_idle_text);
                return;
            }
            const auto memory = npdm::Describe(g.info.memory);
            const auto icon = DrawEntry(vg, theme, layout, v, selected, g.image, g.name.c_str(), memory.c_str(), grid::FormatBytes(g.size).c_str());
            DrawTilePills(vg, icon, g);
            if (g.fit != Fit::Unknown) { // the fit as a dot in the icon's corner
                nvgBeginPath(vg);
                nvgCircle(vg, icon.x + icon.w - 16.f, icon.y + 16.f, 10.f);
                nvgFillColor(vg, g.fit == Fit::Fits ? nvgRGB(30, 130, 60) : nvgRGB(170, 45, 45));
                nvgFill(vg);
            }
        });
    }

private:
    static auto LoadIcon(NVGcontext* vg, const Game& g) -> int {
        if (!g.info.icon_size) {
            return 0;
        }
        fs::FsNativeSd sd;
        fs::File f;
        std::vector<u8> data(g.info.icon_size);
        u64 got{};
        if (R_FAILED(sd.OpenFile(fs::FsPath{g.path}, FsOpenMode_Read, &f)) ||
            R_FAILED(f.Read(g.info.icon_at, data.data(), data.size(), FsReadOption_None, &got)) || got != data.size()) {
            return 0;
        }
        return nvgCreateImageMem(vg, 0, data.data(), data.size());
    }

    auto Current() -> Game& { return m_all[m_view[m_index]]; }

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
                  : sort == SortBy_Fit ? rank(a.fit) - rank(b.fit) : 0;
            if (!c) {
                c = a.name.compare(b.name);
            }
            return descending ? c > 0 : c < 0;
        });
        SetIndex(0);
    }

    void Options() {
        auto options = std::make_unique<Sidebar>("NUP games"_i18n, Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));
        options->Add<SidebarEntryHeader>("VIEW"_i18n);
        const SidebarEntryArray::Items layouts{"List"_i18n, "Icon"_i18n, "Grid"_i18n, "HB Menu"_i18n};
        options->Add<SidebarEntryArray>("Layout"_i18n, layouts, [this](s64& i) {
            m_layout.Set(i);
            SetLayout(i);
            SetIndex(0);
        }, m_layout.Get(), "Choose how games are displayed on screen."_i18n)->SetIcon(ActionIcon::Layout);
        const SidebarEntryArray::Items sorts{"Alphabetical"_i18n, "Size"_i18n, "Fits"_i18n};
        options->Add<SidebarEntryArray>("Sort"_i18n, sorts, [this](s64& i) {
            m_sort.Set(i);
            Refresh();
        }, m_sort.Get(), "Select which field to sort games by."_i18n)->SetIcon(ActionIcon::Sort);
        const SidebarEntryArray::Items orders{"Ascending"_i18n, "Descending"_i18n};
        options->Add<SidebarEntryArray>("Order"_i18n, orders, [this](s64& i) {
            m_order.Set(i);
            Refresh();
        }, m_order.Get())->SetIcon(ActionIcon::Sort);
        if (!m_view.empty()) {
            options->Add<SidebarEntryCallback>("Details"_i18n, [this]() { Details(); }, true);
        }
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
            }, "Show every game again."_i18n)->SetIcon(ActionIcon::Delete);
        }
        if (!m_view.empty()) {
            options->Add<SidebarEntryCallback>("Delete"_i18n, [this]() { Delete(); }, true,
                "Delete the NUP file, and every part of a split one."_i18n)->SetIcon(ActionIcon::Delete);
        }
    }

    void Details() {
        if (!m_view.empty() && Current().info.title_id) { // a Switch 1 dump: only if its name has the id
            ShowInfo(Current(), m_donor_info,[g = Current()] { ChooseLauncher(g, {}); });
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

    void Delete() {
        const auto& g = Current();
        const auto path = g.path;
        App::Push<OptionBox>("Are you sure you want to delete "_i18n + g.name + "?", "Back"_i18n, "Delete"_i18n, 0, [this, path](auto op) {
            if (!op || !*op) {
                return;
            }
            fs::FsNativeSd sd;
            Result rc{};
            for (const auto& file : DumpFiles(sd, path)) {
                log_write("[NUP] delete %s\n", file.c_str());
                if (const auto r = sd.DeleteFile(fs::FsPath{file}); R_FAILED(r)) {
                    rc = r;
                }
            }
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, "Could not delete the game."_i18n);
            }
            const auto it = std::ranges::find_if(m_all, [&path](const Game& e) { return e.path == path; });
            if (it != m_all.end() && R_SUCCEEDED(rc)) {
                if (it->image) {
                    nvgDeleteImage(App::GetVg(), it->image);
                }
                m_all.erase(it);
                Refresh();
            }
        }, g.image);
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
    std::vector<Game> m_all;
    std::vector<size_t> m_view; // indexes into m_all
    std::string m_query;
    npdm::Memory m_donor;
    std::string m_donor_text;
    Donor m_donor_info;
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

void Open(MenuBase* games) {
    fs::FsNativeSd sd;
    auto games_found = ScanAll(sd);
    // an update NUP beside its base marks the base too; mods and split parts for the pills and details
    for (auto& g : games_found) {
        g.update_beside = std::ranges::any_of(games_found, [&g](const Game& o) {
            return &o != &g && o.info.title_id == g.info.title_id && o.info.has_update && !o.info.has_base;
        });
        const auto files = DumpFiles(sd, g.path);
        g.parts = static_cast<u32>(files.size());
        if (g.switch1) { // the size of all 7-Zip parts
            for (size_t i = 1; i < files.size(); i++) {
                fs::File f;
                s64 size{};
                if (R_SUCCEEDED(sd.OpenFile(fs::FsPath{files[i]}, FsOpenMode_Read, &f)) && R_SUCCEEDED(f.GetSize(&size))) {
                    g.size += size;
                }
            }
        }
        if (g.info.title_id) {
            g.mods = mods::LoadLoaderMods(g.info.title_id);
        }
    }

    // the donor: the game whose process the Hub runs in. A NUP runs in that process, so it gets the
    // donor's main.npdm and with it the donor's RM and SR.
    npdm::Memory donor{};
    Donor info;
    u64 program_id{};
    if (App::IsApplication() && R_SUCCEEDED(svcGetInfo(&program_id, InfoType_ProgramId, CUR_PROCESS_HANDLE, 0))) {
        const u64 app_id = program_id & ~u64{0xFFF};
        donor = sw2dump::Memory(app_id);
        const auto* t = title::Get(app_id);
        char id[17];
        std::snprintf(id, sizeof(id), "%016lX", app_id);
        info.id = app_id;
        info.name = t && t->lang.name[0] ? t->lang.name : id;
        log_write("[NUP] donor %016lX %s\n", app_id, npdm::Describe(donor).c_str());
    }
    App::Push(std::make_unique<Menu>(games, std::move(games_found), donor, std::move(info)));
}

} // namespace sphaira::ui::menu::nup_games
