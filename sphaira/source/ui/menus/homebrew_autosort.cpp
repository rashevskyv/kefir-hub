// "Sort by category" of the Homebrew menu: the first tidy, new apps, the question and the options.
// Every decision is in homebrew_autosort.hpp; here are the files, the screens and the rows.

#include "app.hpp"
#include "app_paths.hpp"
#include "fs.hpp"
#include "log.hpp"
#include "ui/menus/homebrew.hpp"
#include "ui/menus/homebrew_internal.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
#include "ui/nvg_onyx.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/sidebar.hpp"
#include "defines.hpp"
#include "i18n.hpp"

#include <minIni.h>
#include <algorithm>
#include <cstdio>

namespace sphaira::ui::menu::homebrew {

namespace {

namespace autosort = hb_autosort;

const auto STATE_FILE = paths::DATA_ROOT + "/homebrew_sort.txt";
constexpr float FIRST_SEEN_S = 0.8f; // the rows are seen before the first tidy
constexpr float NEW_SEEN_S = 0.6f;   // a new app is seen on the top level before it moves

// DocsDemo only: [demo] sort = panel | ask | again | back shows a screen of the first tidy and writes nothing,
// so the demo card stays as it is for the other shots.
auto DemoScreen() -> std::string {
    char value[16]{};
    if constexpr (DOCS_DEMO) {
        ini_gets("demo", "sort", "", value, sizeof(value), App::CONFIG_PATH);
    }
    return value;
}

auto LoadSortState() -> autosort::State {
    const auto demo = DemoScreen();
    if (!demo.empty()) {
        autosort::State state;
        if (demo == "back") {
            state.phase = autosort::Phase::Asked;
            state.kept = false;
            state.boot = 1; // another boot: ask
        }
        return state;
    }
    const auto text = LoadText(STATE_FILE);
    if (!text) { // not "new": the first tidy must not run again
        autosort::State state;
        state.phase = autosort::Phase::Done;
        return state;
    }
    return autosort::Parse(*text);
}

auto SaveSortState(const autosort::State& state) -> bool {
    if (!DemoScreen().empty()) {
        return true;
    }
    const auto rc = settings::detail::WriteTextFile(STATE_FILE, autosort::Format(state));
    if (R_FAILED(rc)) {
        log_write("[homebrew] failed to save the sort state: 0x%X\n", rc);
    }
    return R_SUCCEEDED(rc);
}

// the name of a new folder, in the UI language
auto CategoryName(std::string_view category) -> std::string {
    if (category == "port") return "Ports"_i18n;
    if (category == "recomp") return "Recompilations"_i18n;
    if (category == "decomp") return "Decompilations"_i18n;
    if (category == "emulator") return "Emulators"_i18n;
    if (category == "game") return "Games"_i18n;
    if (category == "installer") return "Installers"_i18n;
    return "Tools"_i18n;
}

void ReadTable(const char* path, autosort::Table& table) {
    if (auto f = std::fopen(path, "rb")) {
        std::string text;
        char chunk[4096];
        for (size_t n; (n = std::fread(chunk, 1, sizeof(chunk), f)) > 0;) {
            text.append(chunk, n);
        }
        std::fclose(f);
        autosort::ParseTable(text, table);
    }
}

auto IsStarred(const std::string& path) -> bool {
    return fs::FsNativeSd().FileExists(GenerateStarPath(fs::FsPath{path}));
}

// the apps of a plan, or the ones the sort placed
auto PathsOf(const auto& items) -> std::vector<std::string> {
    std::vector<std::string> paths;
    for (const auto& item : items) {
        paths.push_back(item.path);
    }
    return paths;
}

// the panel of the first tidy: no actions, so buttons do nothing while the apps move
class TidyPanel final : public Widget {
public:
    // icons: draws the icons of the flight. They are not in the shade, and in the air they are over the panel.
    using Icons = std::function<void(NVGcontext*, Theme*, Flight::Layer)>;
    TidyPanel(float seconds, bool hold, Icons icons)
    : m_seconds{seconds}
    , m_hold{hold}
    , m_icons{std::move(icons)} {
        m_pos = {(SCREEN_WIDTH - 600.f) / 2.f, (SCREEN_HEIGHT - 150.f) / 2.f, 600.f, 150.f};
    }

    void Update(Controller*, TouchInfo*) override {
        if (!m_hold && Progress() >= 1.f) {
            SetPop();
        }
    }

    void Draw(NVGcontext* vg, Theme* theme) override {
        if (!m_start) {
            m_start = armGetSystemTick(); // with the first frame of the flight
        }
        gfx::dimBackground(vg, 90); // light: the rows stay visible behind
        m_icons(vg, theme, Flight::Layer::Waiting);
        gfx::drawDialog(vg, theme, m_pos);
        gfx::drawText(vg, m_pos.x + m_pos.w / 2.f, m_pos.y + 55.f, 22.f, theme->GetColour(ThemeEntryID_TEXT),
            "One moment, putting things in order"_i18n.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        const Vec4 bar{m_pos.x + 50.f, m_pos.y + 100.f, m_pos.w - 100.f, 8.f};
        gfx::drawRect(vg, bar, theme->GetColour(ThemeEntryID_PROGRESSBAR_BACKGROUND), 3.f);
        gfx::drawRect(vg, bar.x, bar.y, bar.w * (m_hold ? 0.6f : Progress()), bar.h, theme->GetColour(ThemeEntryID_PROGRESSBAR), 3.f);
        m_icons(vg, theme, Flight::Layer::InAir);
    }

    auto IsModal() const -> bool override { return true; }
    auto GetOpenStyle() const -> OpenStyle override { return OpenStyle::Dialog; }

private:
    auto Progress() const -> float {
        const auto seconds = m_start ? static_cast<double>(armTicksToNs(armGetSystemTick() - m_start)) / 1e9 : 0.0;
        return static_cast<float>(std::min(1.0, seconds / m_seconds));
    }

    const double m_seconds;
    const bool m_hold;
    const Icons m_icons;
    u64 m_start{}; // 0: not drawn yet
};

} // namespace

auto Menu::SortState() -> hb_autosort::State& {
    if (!m_sort_state) {
        m_sort_state = LoadSortState();
    }
    return *m_sort_state;
}

auto Menu::SortApps() const -> std::vector<hb_autosort::App> {
    std::vector<hb_autosort::App> apps;
    apps.reserve(m_entries.size());
    for (const auto& e : m_entries) {
        apps.push_back({e.path.s, {}, e.hbini.hidden, IsKefirUpdaterStub(e), e.selected});
    }
    return apps;
}

// the table is read only when a plan is made, and freed with it
void Menu::FillCategories(std::vector<hb_autosort::App>& apps) const {
    autosort::Table table;
    // romfs is mounted only around reads
    if (R_SUCCEEDED(romfsInit())) {
        ReadTable("romfs:/homebrew_categories.txt", table);
        romfsExit();
    }
    if constexpr (DOCS_DEMO) { // categories of the fictional demo apps
        ReadTable("sdmc:/config/kefir/demo/homebrew_categories.txt", table);
    }
    for (size_t i = 0; i < apps.size(); i++) {
        apps[i].category = autosort::Lookup(table, apps[i].path, m_entries[i].GetName());
    }
}

auto Menu::RowKey(s64 i) const -> Flight::Key {
    const auto entry = m_entries_current[i];
    return entry < m_entries.size() ? Flight::Key{false, entry} : Flight::Key{true, m_folders[entry - m_entries.size()].folder_id};
}

auto Menu::RowsAtRest() const -> std::vector<Flight::Row> {
    std::vector<Flight::Row> rows;
    const auto count = static_cast<s64>(m_entries_current.size());
    for (s64 i = 0; i < count; i++) {
        const auto v = m_list->GetRect(i, count);
        rows.push_back({RowKey(i), {v.x, v.y, v.w, v.h}, {}});
    }
    return rows;
}

void Menu::DrawFlight(NVGcontext* vg, Theme* theme, Flight::Layer layer) {
    m_flight.Draw(vg, theme, [this, vg](u32 app) {
        return m_tiles.Image(vg, m_entries[app]);
    }, layer);
}

auto Menu::Rearrange(const std::vector<std::string>& paths, hb_folders::Store store, const hb_flight::Look& look) -> bool {
    std::string focus_path;
    u32 focus_folder = hb_folders::ROOT;
    if (!m_entries_current.empty()) {
        const auto& e = GetEntry();
        if (e.is_dir) {
            focus_folder = e.folder_id;
        } else {
            focus_path = e.path.s;
        }
    }

    const auto drawn = m_flight.Rows(); // where the icons are now
    const auto old_rows = RowsAtRest();
    const auto old_folder = m_folder;
    const auto old_store = m_store;
    if (!DemoScreen().empty()) {
        m_store = std::move(store);
    } else if (!SaveFolders(std::move(store))) {
        return false;
    }
    auto folders = std::exchange(m_folders, {});
    BuildView();
    KeepPictures(folders, m_folders);
    Sort();

    // the cursor stays on its app; an app that left the screen is followed to its folder
    if (!focus_path.empty() && std::ranges::find(paths, focus_path) != paths.end() && !hb_folders::IsIn(m_store, focus_path, m_folder)) {
        focus_folder = hb_folders::FoldersOf(m_store, focus_path).front();
    }
    s64 index = m_index;
    for (s64 i = 0; i < static_cast<s64>(m_entries_current.size()); i++) {
        const auto& e = GetEntry(i);
        if (e.is_dir ? e.folder_id == focus_folder : focus_path == e.path.s) {
            index = i;
            break;
        }
    }
    SetIndex(index);
    if (!m_entries_current.empty()) {
        m_list->NewRows(); // the apps fly to their rows, the list itself stays still
        m_list->EnsureVisible(m_index, m_entries_current.size());
    }

    // An app that had a row flies from it to its new row, else to the folder it went to. One that did not
    // comes out of its folder.
    const auto new_rows = RowsAtRest();
    const auto position = [](const std::vector<Flight::Row>& rows, Flight::Key key) {
        return std::ranges::find(rows, key, &Flight::Row::key) - rows.begin();
    };
    // the folder of `a` that `b` does not have, else the first
    const auto changed = [](const std::vector<u32>& a, const std::vector<u32>& b) {
        const auto it = std::ranges::find_if(a, [&](u32 id) { return std::ranges::find(b, id) == b.end(); });
        return Flight::Key{true, it == a.end() ? a.front() : *it};
    };
    std::vector<std::pair<s64, Flight::Move>> moves; // the icons start in the order of the app rows
    for (u32 i = 0; i < m_entries.size(); i++) {
        const std::string path = m_entries[i].path.s;
        if (std::ranges::find(paths, path) == paths.end()) {
            continue;
        }
        const Flight::Key app{false, i};
        const auto was = hb_folders::FoldersOf(old_store, path);
        const auto now = hb_folders::FoldersOf(m_store, path);
        const auto from = hb_folders::IsIn(old_store, path, old_folder) ? app : changed(was, now);
        const auto to = hb_folders::IsIn(m_store, path, m_folder) ? app : changed(now, was);
        if (was != now && from != to) {
            moves.emplace_back(position(from == app ? old_rows : new_rows, app), Flight::Move{i, from, to});
        }
    }
    std::ranges::stable_sort(moves, {}, &std::pair<s64, Flight::Move>::first);
    std::vector<Flight::Move> sorted;
    for (const auto& [_, move] : moves) {
        sorted.push_back(move);
    }
    m_flight.Start(look, m_list->GetPos(), drawn, old_rows, new_rows, sorted);
    return true;
}

// once per frame, after the input; does something only after a scan or an answer
void Menu::SortTick() {
    if (!m_sort_check && m_sort_next == SortNext::None) {
        return;
    }
    // the visible page with no popup and no options; not under marks or a download that fills its row
    if (!App::IsMainScreen() || m_dirty || m_selected_count || m_tiles.Busy() || m_entries.empty()) {
        return;
    }

    // no move and no question while icons fly. After a scan the rows stay as they are for a moment: a new
    // app is seen on the top level, and the flight has rows and icons to start from
    const float seen = SortState().phase == autosort::Phase::New ? FIRST_SEEN_S : NEW_SEEN_S;
    if (m_flight.Busy() || (m_sort_next == SortNext::None && m_flight.SeenSeconds() < seen)) {
        return;
    }

    const auto next = std::exchange(m_sort_next, SortNext::None);
    if (next == SortNext::Ask) {
        AskKeep(DemoScreen() == "again"); // false in a release build
        return;
    }
    if (next == SortNext::Tidy) {
        TidyUp(false);
        return;
    }

    auto& state = SortState();
    if (state.phase == autosort::Phase::New) {
        m_sort_check = false;
        TidyUp(true);
    } else if (autosort::AskAgain(state, BootTime())) {
        // the last question. Recorded before it comes: the Hub may be closed under it, and a card that
        // cannot be written must not ask after every app
        state.phase = autosort::Phase::Done;
        if (!SaveSortState(state)) {
            return;
        }
        if (state.kept) {
            AskKeep(true);
        } else {
            AskSortAgain();
        }
    } else {
        SortNewApps();
    }
}

// the panel, then everything that may move goes into its folder. first: the tidy of the new version,
// which is recorded and asked about; else the "Sort into folders" answer.
void Menu::TidyUp(bool first) {
    auto apps = SortApps();
    FillCategories(apps);

    auto next = SortState();
    next.phase = autosort::Phase::Done;
    next.boot = BootTime();
    autosort::SetKnown(next, apps);

    auto plan = autosort::MakePlan(m_store, apps, autosort::Mode::Auto, hb_folders::ROOT, CategoryName, IsStarred);
    // the user already turned the sort off (a lost state file): do not move anything
    if (first && !m_sort_new.Get()) {
        plan.moves.clear();
    }

    auto store = m_store;
    if (!plan.moves.empty() && first) {
        next.phase = autosort::Phase::Asked;
        next.kept = true;
        autosort::Apply(store, plan.moves, hb_folders::ROOT, CategoryName, &next);
    } else {
        autosort::Apply(store, plan.moves, hb_folders::ROOT, CategoryName, nullptr);
    }

    // the state goes to the card first: without it the tidy would start again at every launch
    if (!SaveSortState(next)) {
        SortState().phase = autosort::Phase::Done;
        return;
    }
    SortState() = next;
    if (plan.moves.empty()) {
        return;
    }
    if (!Rearrange(PathsOf(plan.moves), std::move(store), first ? hb_flight::SHOW : hb_flight::QUICK)) {
        // nothing moved: nothing to ask about or to put back
        next.phase = autosort::Phase::Done;
        next.placed.clear();
        next.made.clear();
        SortState() = next;
        SaveSortState(next);
        return;
    }
    App::Push<TidyPanel>(hb_flight::PanelSeconds(plan.moves.size(), m_flight.Seconds()), DemoScreen() == "panel",
        [this](NVGcontext* vg, Theme* theme, Flight::Layer layer) { DrawFlight(vg, theme, layer); });
    if (first) {
        m_sort_next = SortNext::Ask;
    }
}

void Menu::SortNewApps() {
    auto& state = SortState();
    auto apps = SortApps();
    const auto fresh = autosort::NewPaths(state, apps);
    autosort::Plan plan;
    auto store = m_store;
    auto next = state;

    if (!fresh.empty() && m_sort_new.Get()) {
        FillCategories(apps);
        plan = autosort::MakePlan(store, apps, autosort::Mode::Auto, hb_folders::ROOT, CategoryName, IsStarred);
        autosort::KeepNewCategories(plan, apps, fresh);
        autosort::Apply(store, plan.moves, hb_folders::ROOT, CategoryName,
            next.phase == autosort::Phase::Asked ? &next : nullptr);
    }
    m_sort_check = false;

    if (!autosort::SetKnown(next, apps) && plan.moves.empty()) {
        return;
    }
    if (!SaveSortState(next)) {
        state.known = std::move(next.known); // not again in this run; the apps stay where they are
        return;
    }
    state = std::move(next);

    if (!plan.moves.empty()) {
        Rearrange(PathsOf(plan.moves), std::move(store));
    }
}

// again: the question after the restart of the console
void Menu::AskKeep(bool again) {
    const auto text = again
        ? "Your apps are now in folders by category. Keep it like this? If you are not sure, keep the folders."_i18n
        : "Your apps are now in folders by category. Keep it like this? If you are not sure, keep the folders. We will ask again after the next restart of the console."_i18n;
    // "Keep" is the first option: B answers with it
    App::Push<OptionBox>(text, "Keep the folders"_i18n, "Put everything back"_i18n, 0, [this, again](auto op_index){
        if (!op_index) {
            return;
        }
        const bool back = *op_index == 1;
        auto next = SortState();
        next.kept = !back;
        if (back) {
            const auto paths = PathsOf(next.placed);
            auto store = m_store;
            const auto removed = autosort::Undo(store, next, CategoryName);
            if (!Rearrange(paths, std::move(store))) {
                return; // the folders are still there
            }
            if (DemoScreen().empty()) {
                for (const auto id : removed) {
                    fs::FsNativeSd().DeleteFile(FolderIconPath(id));
                }
            }
        } else if (again) {
            next.placed.clear();
            next.made.clear();
        }
        if (back) { // "keep" leaves the switch as the user set it
            m_sort_new.Set(false);
        }
        SortState() = next;
        SaveSortState(next);
    });
}

void Menu::AskSortAgain() {
    App::Push<OptionBox>("Sort your apps into folders by category?"_i18n, "Leave it as it is"_i18n, "Sort into folders"_i18n, 0, [this](auto op_index){
        if (op_index && *op_index) {
            m_sort_new.Set(true);
            m_sort_next = SortNext::Tidy; // after the box is gone
        }
    });
}

void Menu::ForgetSortFolder(u32 id) {
    autosort::Forget(SortState(), id);
    SaveSortState(SortState());
}

// "Sort by category": the marked apps, or everything on the top level
void Menu::SortByCategory() {
    const bool marked = m_selected_count > 0;
    const auto cwd = marked ? m_folder : hb_folders::ROOT;
    if constexpr (!DOCS_DEMO) {
        LoadFolders();
    }
    auto apps = SortApps();
    FillCategories(apps);
    const auto plan = autosort::MakePlan(m_store, apps, marked ? autosort::Mode::Marked : autosort::Mode::All, cwd, CategoryName, IsStarred);
    auto reclassify = marked ? std::vector<autosort::ReclassifyMove>{} : autosort::Reclassify(m_store, SortState(), apps);
    std::erase_if(reclassify, [](const auto& item) { return IsStarred(item.move.path); });
    ClearSelection();

    std::string text;
    if (plan.moves.empty() && reclassify.empty()) {
        text = "Nothing to sort."_i18n;
    } else {
        auto store = m_store;
        autosort::Apply(store, plan.moves, cwd, CategoryName, nullptr);
        auto paths = PathsOf(plan.moves);
        for (const auto& item : reclassify) {
            autosort::Apply(store, {item.move}, item.from, CategoryName, nullptr);
            paths.push_back(item.move.path);
        }
        if (!Rearrange(paths, std::move(store))) {
            return; // an error box is on the screen
        }
        if (!reclassify.empty()) {
            auto& state = SortState();
            for (auto& p : state.placed) {
                for (const auto& item : reclassify) {
                    if (p.id == item.from && p.path == item.move.path) {
                        p.id = autosort::FindCategoryFolder(m_store, item.move.category, CategoryName(item.move.category));
                    }
                }
            }
            SaveSortState(state);
        }
        text = "Moved into folders"_i18n + ": " + std::to_string(paths.size());
    }
    if (plan.unknown) {
        text += "  " + "No known category"_i18n + ": " + std::to_string(plan.unknown);
    }
    App::Notify(text);
}

// in the VIEW part of the options menu
void Menu::AddSortOptions(Sidebar* options) {
    if (m_selected_count > 0 || m_folder == hb_folders::ROOT) {
        options->Add<SidebarEntryCallback>("Sort by category"_i18n, [this](){
            SortByCategory();
        }, true, "Put apps into folders by category: ports, emulators, games, tools and so on. Files on the SD card do not move."_i18n)->SetIcon(ActionIcon::FolderMove);
    }
    options->Add<SidebarEntryBool>("Sort new apps automatically"_i18n, m_sort_new,
        "A new app on the SD card goes into the folder of its category."_i18n)->SetIcon(ActionIcon::Toggle);
}

} // namespace sphaira::ui::menu::homebrew
