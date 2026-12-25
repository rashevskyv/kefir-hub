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
constexpr u64 NEW_APP_SEEN_NS = 800'000'000ULL; // a new app is seen on the top level before it moves
constexpr u64 FADE_NS = 250'000'000ULL;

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
    TidyPanel(size_t total, bool hold)
    : m_seconds{std::clamp(0.45 + 0.04 * static_cast<double>(total), 1.5, 3.0)}
    , m_start{armGetSystemTick()}
    , m_hold{hold} {
        m_pos = {(SCREEN_WIDTH - 600.f) / 2.f, (SCREEN_HEIGHT - 150.f) / 2.f, 600.f, 150.f};
    }

    void Update(Controller*, TouchInfo*) override {
        if (!m_hold && Progress() >= 1.f) {
            SetPop();
        }
    }

    void Draw(NVGcontext* vg, Theme* theme) override {
        gfx::dimBackground(vg, 90); // light: the rows stay visible behind
        gfx::drawDialog(vg, theme, m_pos);
        gfx::drawText(vg, m_pos.x + m_pos.w / 2.f, m_pos.y + 55.f, 22.f, theme->GetColour(ThemeEntryID_TEXT),
            "One moment, putting things in order"_i18n.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        const Vec4 bar{m_pos.x + 50.f, m_pos.y + 100.f, m_pos.w - 100.f, 8.f};
        gfx::drawRect(vg, bar, theme->GetColour(ThemeEntryID_PROGRESSBAR_BACKGROUND), 3.f);
        gfx::drawRect(vg, bar.x, bar.y, bar.w * (m_hold ? 0.6f : Progress()), bar.h, theme->GetColour(ThemeEntryID_PROGRESSBAR), 3.f);
    }

    auto IsModal() const -> bool override { return true; }
    auto GetOpenStyle() const -> OpenStyle override { return OpenStyle::Dialog; }

private:
    auto Progress() const -> float {
        const auto seconds = static_cast<double>(armTicksToNs(armGetSystemTick() - m_start)) / 1e9;
        return static_cast<float>(std::min(1.0, seconds / m_seconds));
    }

    const double m_seconds;
    const u64 m_start;
    const bool m_hold;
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

auto Menu::Rearrange(const std::vector<std::string>& paths, hb_folders::Store store) -> bool {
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

    std::swap(m_store, store);
    if (DemoScreen().empty() && !SaveFolders()) {
        m_store = std::move(store); // the screen shows what the card has
        return false;
    }
    BuildView();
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
        m_list->EnsureVisible(m_index, m_entries_current.size());
    }
    m_fade_tick = armGetSystemTick();
    return true;
}

auto Menu::FadeAlpha() const -> float {
    const auto ns = armTicksToNs(armGetSystemTick() - m_fade_tick);
    return ns >= FADE_NS ? 1.f : static_cast<float>(ns) / static_cast<float>(FADE_NS);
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
    if (!Rearrange(PathsOf(plan.moves), std::move(store))) {
        // nothing moved: nothing to ask about or to put back
        next.phase = autosort::Phase::Done;
        next.placed.clear();
        next.made.clear();
        SortState() = next;
        SaveSortState(next);
        return;
    }
    App::Push<TidyPanel>(plan.moves.size(), DemoScreen() == "panel");
    if (first) {
        m_sort_next = SortNext::Ask;
    }
}

void Menu::SortNewApps() {
    if (armGetSystemTick() < m_sort_due) {
        return; // m_sort_check stays set
    }
    auto& state = SortState();
    auto apps = SortApps();
    const auto fresh = autosort::NewPaths(state, apps);
    autosort::Plan plan;
    auto store = m_store;
    auto next = state;

    if (!fresh.empty() && m_sort_new.Get()) {
        if (!m_sort_due) {
            m_sort_due = armGetSystemTick() + armNsToTicks(NEW_APP_SEEN_NS);
            return;
        }
        FillCategories(apps);
        plan = autosort::MakePlan(store, apps, autosort::Mode::Auto, hb_folders::ROOT, CategoryName, IsStarred);
        autosort::KeepNewCategories(plan, apps, fresh);
        autosort::Apply(store, plan.moves, hb_folders::ROOT, CategoryName,
            next.phase == autosort::Phase::Asked ? &next : nullptr);
    }
    m_sort_check = false;
    m_sort_due = 0;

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
            const auto removed = autosort::Undo(store, next);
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
        m_sort_new.Set(!back);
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
    auto apps = SortApps();
    FillCategories(apps);
    const auto plan = autosort::MakePlan(m_store, apps, marked ? autosort::Mode::Marked : autosort::Mode::All, cwd, CategoryName, IsStarred);
    ClearSelection();

    std::string text;
    if (plan.moves.empty()) {
        text = "Nothing to sort."_i18n;
    } else {
        auto store = m_store;
        autosort::Apply(store, plan.moves, cwd, CategoryName, nullptr);
        if (!Rearrange(PathsOf(plan.moves), std::move(store))) {
            return; // an error box is on the screen
        }
        text = "Moved into folders"_i18n + ": " + std::to_string(plan.moves.size());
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
