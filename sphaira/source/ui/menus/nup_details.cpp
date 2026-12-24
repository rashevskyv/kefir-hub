// Switch 2 NUP tab: the full-screen card of one game. Same layout as the installed games'
// Game Details (game_details.cpp): cover with badges, two stat columns, Content / Mods / Saves tabs.

#include "ui/menus/nup_games_internal.hpp"
#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/game/game_save_actions.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/menus/loader_mod_actions.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/list.hpp"
#include "ui/marks.hpp"
#include "ui/nvg_util.hpp"
#include "yati/nx/ncm.hpp"
#include "app.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "nup_launch.hpp"

#include <algorithm>
#include <array>
#include <ctime>

namespace sphaira::ui::menu::nup_games {
namespace {

using grid::FormatBytes;
using namespace game; // COVER, STAT_ROW_Y, TAB_* and LIST_AREA of the installed games' card

enum Tab : s64 { Tab_Content, Tab_Mods, Tab_Saves, Tab_Count };

// a row of the Mods and Saves tabs: the program it belongs to, then two lines
struct Row {
    std::string program;
    std::string title;
    std::string detail;
    s64 donor{-1}; // Saves tab: the console save behind the row; -1: a folder on the card
};

struct DirSize {
    u64 bytes{};
    u32 files{};
};

void SumDir(fs::FsNativeSd& sd, const std::string& dir, int depth, DirSize& out) {
    fs::Dir d;
    std::vector<FsDirectoryEntry> entries;
    if (depth > 6 || R_FAILED(sd.OpenDirectory(fs::FsPath{dir}, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &d)) || R_FAILED(d.ReadAll(entries))) {
        return;
    }
    d.Close();
    for (const auto& e : entries) {
        if (e.type == FsDirEntryType_Dir) {
            SumDir(sd, dir + "/" + e.name, depth + 1, out);
        } else {
            out.bytes += e.file_size;
            out.files++;
        }
    }
}

auto Describe(const DirSize& s) -> std::string {
    return FormatBytes(s.bytes) + " \xC2\xB7 " + std::to_string(s.files) + " " + "files"_i18n;
}

auto FormatTime(u64 posix) -> std::string {
    if (!posix) {
        return {};
    }
    const auto t = static_cast<time_t>(posix);
    char out[32];
    std::strftime(out, sizeof(out), "%Y-%m-%d %H:%M", std::localtime(&t));
    return out;
}

// NUP package kind -> the content meta type the installed card names
auto KindName(u8 kind) -> const char* {
    constexpr u8 types[]{NcmContentMetaType_Application, NcmContentMetaType_Patch, NcmContentMetaType_AddOnContent, NcmContentMetaType_DataPatch};
    return ncm::GetMetaTypeStr(kind < 4 ? types[kind] : u8(NcmContentMetaType_Unknown));
}

struct Stat {
    std::string label;
    std::string value;
};

struct DetailsMenu final : MenuBase {
    DetailsMenu(const Game& g, Donor donor, std::function<void()> start)
    : MenuBase{"Game Details"_i18n, MenuFlag_None}, m_game{g}, m_donor{std::move(donor)} {
        SetActions(
            std::make_pair(Button::B, Action{"Back"_i18n, [this]() { SetPop(); }}),
            std::make_pair(Button::L, Action{"Previous tab"_i18n, [this]() { SetTab((m_tab + Tab_Count - 1) % Tab_Count); }}),
            std::make_pair(Button::R, Action{"Next tab"_i18n, [this]() { SetTab((m_tab + 1) % Tab_Count); }}),
            std::make_pair(Button::A, Action{"Start with"_i18n, std::move(start)})
        );
        m_list = std::make_unique<List>(1, 4, Vec4{40, 97, 1200, 539}, Vec4{45, 382, 1190, 54}, Vec2{0, 5});
        Load();
        if (g.switch1) {
            SetTab(Tab_Mods); // there is no content list for a Switch 1 dump
        }
    }

    auto ModKey(size_t i) const -> std::string {
        return m_loader_mods[i].home + "/" + m_loader_mods[i].name;
    }

    void LoadMods() {
        // ticks are kept by mod: a reload may reorder the list.
        std::vector<std::string> ticked;
        if (m_tab == Tab_Mods) {
            for (size_t i = 0; i < m_marks.size() && i < m_loader_mods.size(); i++) {
                if (m_marks[i]) {
                    ticked.push_back(ModKey(i));
                }
            }
        }
        fs::FsNativeSd sd;
        m_loader_mods = mods::LoadLoaderMods(m_game.info.title_id);
        m_mods.clear();
        for (const auto& m : m_loader_mods) {
            const auto path = mods::LoaderModPath(m);
            DirSize size;
            SumDir(sd, path, 0, size);
            m_mods.push_back({mods::LoaderName(m.loader), mods::LoaderModLabel(m), path + " \xC2\xB7 " + Describe(size)});
        }
        if (m_tab == Tab_Mods) {
            m_marks.assign(m_mods.size(), 0);
            for (size_t i = 0; i < m_mods.size(); i++) {
                m_marks[i] = std::ranges::find(ticked, ModKey(i)) != ticked.end();
            }
        }
        m_row = std::clamp<s64>(m_row, 0, std::max<s64>(Count(), 1) - 1);
    }

    // a folder on the card takes no tick: the saves menu works on console saves.
    auto IsMarkRow() -> bool override {
        return m_row < Count() && CanMark(m_row) && std::ranges::any_of(m_marks, [](u8 m) { return m; });
    }

    auto CanMark(size_t i) const -> bool {
        return m_tab == Tab_Mods || (m_tab == Tab_Saves && m_saves[i].donor >= 0);
    }

    auto Targets() -> std::vector<size_t> {
        m_marks.resize(Count(), 0);
        return marks::Targets(Count(), m_row, [this](size_t i) -> u8& { return m_marks[i]; },
            [this](size_t i) { return CanMark(i); });
    }

    auto TargetMods() -> std::vector<mods::LoaderMod> {
        std::vector<mods::LoaderMod> out;
        for (const auto i : Targets()) {
            out.push_back(m_loader_mods[i]);
        }
        return out;
    }

    // the buttons of a tab, as in the installed games' card: X / Y tick rows, + opens their
    // menu; on Mods right switches them on and left switches them off.
    void SyncActions() {
        if (m_tab == Tab_Content) {
            RemoveAction(Button::X);
            RemoveAction(Button::Y);
            RemoveAction(Button::START);
        } else {
            SetAction(Button::X, Action{"Select"_i18n, [this]() {
                m_marks.resize(Count(), 0);
                m_row = marks::Toggle(Count(), m_row, [this](size_t i) -> u8& { return m_marks[i]; },
                    [this](size_t i) { return CanMark(i); });
                m_list->EnsureVisible(m_row, Count());
            }});
            SetAction(Button::Y, Action{"Invert"_i18n, [this]() {
                m_marks.resize(Count(), 0);
                marks::OnY(Count(), [this](size_t i) -> u8& { return m_marks[i]; }, [this](size_t i) { return CanMark(i); });
            }});
            SetAction(Button::START, Action{m_tab == Tab_Mods ? "Mod Actions"_i18n : "Save Actions"_i18n, [this]() { ShowActions(); }});
        }
        // left / right switch mods, so the list must not page with them.
        m_list->SetPageJump(m_tab != Tab_Mods);
        if (m_tab == Tab_Mods) {
            SetAction(Button::LEFT, Action{"Disable"_i18n, [this]() {
                SwitchLoaderMods(TargetMods(), false, [this]() { LoadMods(); });
            }});
            SetAction(Button::RIGHT, Action{"Enable"_i18n, [this]() {
                SwitchLoaderMods(TargetMods(), true, [this]() { LoadMods(); });
            }});
        } else {
            RemoveAction(Button::LEFT);
            RemoveAction(Button::RIGHT);
        }
    }

    void ShowActions() {
        if (m_tab == Tab_Mods) {
            ShowLoaderModActions(TargetMods(), [this]() { LoadMods(); });
            return;
        }
        const auto targets = Targets();
        if (targets.empty()) {
            if (m_row < static_cast<s64>(m_saves.size())) { // a launcher's save folder: only files
                constexpr filebrowser::FsEntry sd{"microSD card", "/", filebrowser::FsType::Sd};
                App::Push<filebrowser::Menu>(MenuFlag_None, sd, fs::FsPath{m_saves[m_row].title});
            }
            return;
        }
        std::vector<game::GameSaveRow> rows;
        for (const auto i : targets) {
            rows.push_back(m_donor_saves[m_saves[i].donor]);
        }
        game::ShowSaveActions(m_save_helper, m_donor.id, m_donor.name, rows, m_donor_saves, [this]() { ReloadSaves(); });
    }

    // a changed list drops the ticks: they go by position.
    void ReloadSaves() {
        const auto before = m_saves.size();
        Load();
        if (m_saves.size() != before) {
            m_marks.clear();
        }
    }

    void OnFocusGained() override {
        MenuBase::OnFocusGained();
        if (m_tab == Tab_Saves) { // a restore or a delete has just ended
            ReloadSaves();
        }
    }

    auto GetShortTitle() const -> const char* override { return "Game Details"; }

    void Load() {
        fs::FsNativeSd sd;
        char id[17];
        std::snprintf(id, sizeof(id), "%016lX", m_game.info.title_id);
        u64 last_played{};
        m_saves.clear();
        m_donor_saves.clear();
        m_save_bytes = 0;

        // every launcher's folder of the game: save/ and saves/<slot>/, and log.txt for the last run
        std::vector<std::string> seen;
        for (const auto& home : nup_launch::GameHomes(id)) {
            const auto key = nup_launch::FolderKey(home.dir);
            if (std::ranges::find(seen, key) != seen.end() || !sd.DirExists(home.dir)) {
                continue;
            }
            seen.push_back(key);
            std::vector<std::string> slots;
            if (sd.DirExists(home.dir + "/save")) {
                slots.push_back(home.dir + "/save");
            }
            fs::Dir d;
            std::vector<FsDirectoryEntry> entries;
            if (R_SUCCEEDED(sd.OpenDirectory(fs::FsPath{home.dir + "/saves"}, FsDirOpenMode_ReadDirs, &d)) && R_SUCCEEDED(d.ReadAll(entries))) {
                d.Close();
                for (const auto& e : entries) {
                    slots.push_back(home.dir + "/saves/" + e.name);
                }
            }
            for (const auto& path : slots) {
                DirSize size;
                SumDir(sd, path, 0, size);
                m_save_bytes += size.bytes;
                m_saves.push_back({home.launcher, path, Describe(size)});
            }
            FsTimeStampRaw ts{};
            if (R_SUCCEEDED(sd.GetFileTimeStampRaw(fs::FsPath{home.dir + "/log.txt"}, &ts)) && ts.is_valid) {
                last_played = std::max<u64>(last_played, ts.modified);
            }
        }
        m_last_played = FormatTime(last_played);

        // the donor's own saves on the console: the game runs in the donor, so these are its saves too
        if (m_donor.id) {
            u64 allocated{};
            game::LoadGameSaves(m_donor.id, m_donor_saves, allocated);
            for (size_t i = 0; i < m_donor_saves.size(); i++) {
                const auto& r = m_donor_saves[i];
                char save_id[64];
                std::snprintf(save_id, sizeof(save_id), ("Save ID: %016lX"_i18n).c_str(), r.info.save_data_id);
                m_saves.push_back({m_donor.name, r.account, std::string{save_id} + " \xC2\xB7 " + FormatBytes(r.info.size), static_cast<s64>(i)});
            }
            m_save_bytes += allocated;
        }
        std::ranges::stable_sort(m_saves, {}, &Row::program);
        LoadMods();
    }

    auto Rows() const -> const std::vector<Row>& {
        return m_tab == Tab_Mods ? m_mods : m_saves;
    }

    auto Count() const -> size_t {
        return m_tab == Tab_Content ? m_game.info.parts.size() : Rows().size();
    }

    void SetTab(s64 tab) {
        m_tab = tab;
        m_row = 0;
        m_marks.clear();
        m_list->SetYoff(0);
        SyncActions();
    }

    void Update(Controller* controller, TouchInfo* touch) override {
        MenuBase::Update(controller, touch);
        if (touch->is_clicked && touch->in_range(TAB_BAR)) {
            SetTab(std::clamp<s64>((touch->cur.x - BAR_X) / (TAB_W + TAB_GAP), 0, Tab_Count - 1));
            return;
        }
        m_list->OnUpdate(controller, touch, m_row, Count(), [this](bool, auto i) { m_row = i; }, this);
    }

    // a bold label, then its value at one column; a value wider than the column scrolls
    void DrawStats(NVGcontext* vg, Theme* theme, float x, const std::vector<float>& ys, float w, const std::vector<Stat>& stats, size_t scroll) {
        gfx::fontSize(vg, 18.f);
        float label_w = 0;
        for (const auto& s : stats) {
            float b[4];
            gfx::textBounds(vg, 0, 0, b, s.label.c_str());
            label_w = std::max(label_w, b[2] - b[0]);
        }
        const float value_x = x + label_w + 12.f;
        for (size_t i = 0; i < stats.size(); i++) {
            gfx::drawTextBold(vg, x, ys[i], 18.f, theme->GetColour(ThemeEntryID_TEXT), stats[i].label.c_str());
            m_scroll[scroll + i].Draw(vg, true, value_x, ys[i], x + w - value_x, 18.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP,
                theme->GetColour(ThemeEntryID_TEXT_INFO), stats[i].value.empty() ? "-" : stats[i].value);
        }
    }

    void Draw(NVGcontext* vg, Theme* theme) override {
        MenuBase::Draw(vg, theme);
        const auto& g = m_game;
        const auto text = theme->GetColour(ThemeEntryID_TEXT);
        const auto info = theme->GetColour(ThemeEntryID_TEXT_INFO);
        const auto accent = theme->GetColour(ThemeEntryID_HIGHLIGHT_1);

        gfx::drawRect(vg, 30, 90, 1220, 550, theme->GetColour(ThemeEntryID_GRID), 5.f);
        gfx::drawImage(vg, COVER, g.image ?: App::GetDefaultImage(), 7.f);
        DrawTilePills(vg, COVER, g);
        m_scroll[SCROLL_NAME].Draw(vg, true, 265, 105, 530, 28.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, text, g.name);
        gfx::drawTextArgs(vg, 265, 140, 18.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, info, "%s", g.info.publisher.c_str());

        char id[17];
        std::snprintf(id, sizeof(id), "%016lX", g.info.title_id);
        // "3 (BreRun, N Launcher)": how many mods, and whose folders hold them
        std::string summary;
        for (const auto& m : m_loader_mods) {
            const std::string launcher = mods::LoaderName(m.loader);
            if (summary.find(launcher) == std::string::npos) {
                summary += (summary.empty() ? "" : ", ") + launcher;
            }
        }
        if (!summary.empty()) {
            summary = std::to_string(m_loader_mods.size()) + " (" + summary + ")";
        }
        // the donor's second line: does the game fit in it, and the donor's memory
        std::string fit = g.fit == nup_preview::Fit::Unknown ? std::string{} : g.fit == nup_preview::Fit::Fits ? "Fits"_i18n : "Too big"_i18n;
        if (!m_donor.memory.empty()) {
            fit += (fit.empty() ? "" : " \xC2\xB7 ") + m_donor.memory;
        }
        const std::vector<float> rows{STAT_ROW_Y[0], STAT_ROW_Y[1], STAT_ROW_Y[2], STAT_ROW_Y[3]};

        DrawStats(vg, theme, 265.f, rows, 530.f, {
            {"Title ID"_i18n, id},
            {"Version"_i18n, g.info.version + (g.info.has_update ? " (v" + std::to_string(g.info.update_version) + ")" : "")},
            {"Memory"_i18n, npdm::Describe(g.info.memory)},
            {"Mods"_i18n, summary.empty() ? "None"_i18n : summary},
        }, SCROLL_LEFT);
        DrawStats(vg, theme, 810.f, {112.f, 142.f}, 425.f, {
            {"Donor"_i18n, m_donor.name},
            {"", fit},
        }, SCROLL_DONOR);
        // the components' count is on the Content tab
        DrawStats(vg, theme, 810.f, rows, 425.f, {
            {"Last played"_i18n, m_last_played},
            {"Size"_i18n, FormatBytes(g.size) + (g.parts > 1 ? " (" + std::to_string(g.parts) + " " + "files"_i18n + ")" : "")},
            {"Saves"_i18n, std::to_string(m_saves.size()) + " (" + FormatBytes(m_save_bytes) + ")"},
            {"Update"_i18n, g.info.has_update ? "v" + std::to_string(g.info.update_version) : g.update_beside ? "Found"_i18n : "None"_i18n},
        }, SCROLL_RIGHT);
        m_scroll[SCROLL_PATH].Draw(vg, true, 265, 289, 970, 14.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, info, g.path);

        // the tab bar and the panel, as in the installed games' card
        const float body_top = TAB_TOP + TAB_H;
        const auto surface = theme->GetColour(ThemeEntryID_POPUP);
        gfx::drawRectVarying(vg, LIST_AREA, surface, 0.f, 0.f, 8.f, 8.f);
        const std::array<std::string, Tab_Count> names{"Content"_i18n, "Mods"_i18n, "Saves"_i18n};
        const std::array<size_t, Tab_Count> counts{g.info.parts.size(), m_mods.size(), m_saves.size()};
        for (size_t i = 0; i < names.size(); i++) {
            const bool selected = static_cast<s64>(i) == m_tab;
            const float x = BAR_X + i * (TAB_W + TAB_GAP);
            const float y = selected ? TAB_TOP : TAB_TOP + 5.f;
            gfx::drawRectVarying(vg, Vec4{x, y, TAB_W, body_top - y}, selected ? surface : theme->GetColour(ThemeEntryID_BACKGROUND), 8.f, 8.f, 0.f, 0.f);
            if (selected) {
                gfx::drawRectVarying(vg, Vec4{x, y, TAB_W, 3.f}, accent, 8.f, 8.f, 0.f, 0.f);
            }
            const auto label = names[i] + "  " + std::to_string(counts[i]);
            const auto col = selected ? text : info;
            if (selected) {
                gfx::drawTextBold(vg, x + TAB_W * 0.5f, (y + body_top) * 0.5f, 20.f, col, label.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
            } else {
                gfx::drawText(vg, x + TAB_W * 0.5f, (y + body_top) * 0.5f, 20.f, col, label.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
            }
        }

        if (!Count()) {
            const auto empty = m_tab == Tab_Saves ? "No save data found for this title"_i18n
                : m_tab == Tab_Mods ? "No mods found for this game"_i18n : "No installed components"_i18n;
            gfx::drawText(vg, 640, 475, 22.f, info, empty.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
            return;
        }

        m_list->Draw(vg, theme, Count(), m_row, [this](auto* vg, auto* theme, auto v, auto index) {
            const bool selected = index == m_row;
            const auto primary = theme->GetColour(selected ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT);
            const auto secondary = theme->GetColour(ThemeEntryID_TEXT_INFO);
            const auto tag_col = theme->GetColour(ThemeEntryID_HIGHLIGHT_1);
            if (selected) {
                gfx::drawRectOutline(vg, theme, 4.f, v, 4.f);
            } else {
                gfx::drawRect(vg, v, theme->GetColour(ThemeEntryID_BACKGROUND), 4.f);
            }
            if (index < static_cast<s64>(m_marks.size()) && m_marks[index]) {
                gfx::drawMarkedRow(vg, theme, v);
            }
            if (m_tab == Tab_Content) {
                const auto& p = m_game.info.parts[index];
                gfx::drawTextBold(vg, v.x + 15, v.y + 7, 18.f, tag_col, "[NUP]");
                gfx::drawTextArgs(vg, v.x + 105, v.y + 6, 20.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, primary, "%s", KindName(p.kind));
                if (p.kind == 0 && !m_game.info.version.empty()) {
                    gfx::drawTextArgs(vg, v.x + 430, v.y + 8, 17.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, secondary, "%s (v%u)", m_game.info.version.c_str(), p.version);
                } else {
                    gfx::drawTextArgs(vg, v.x + 430, v.y + 8, 17.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, secondary, "v%u", p.version);
                }
                gfx::drawTextArgs(vg, v.x + 15, v.y + 31, 16.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, secondary, "Title ID  %016lX", p.id);
                return;
            }
            // "[N Launcher] name" over the path or the save's details; the program groups the rows
            const auto& r = Rows()[index];
            const auto tag = "[" + r.program + "]";
            float b[4]{};
            gfx::fontSize(vg, 18.f);
            gfx::textBounds(vg, 0, 0, b, tag.c_str());
            nvgSave(vg);
            nvgIntersectScissor(vg, v.x, v.y, v.w - 10.f, v.h);
            gfx::drawTextBold(vg, v.x + 15, v.y + 7, 18.f, tag_col, tag.c_str());
            auto title_x = v.x + 15 + (b[2] - b[0]) + 12.f;
            if (m_tab == Tab_Mods) { // on: bold green; off: plain grey
                if (m_loader_mods[index].on) {
                    gfx::drawTextBold(vg, title_x, v.y + 7, 18.f, nvgRGB(60, 190, 80), "[ON]");
                } else {
                    gfx::drawText(vg, title_x, v.y + 7, 18.f, nvgRGB(130, 130, 130), "[OFF]");
                }
                title_x += 62.f;
            }
            gfx::drawTextArgs(vg, title_x, v.y + 7, 18.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, primary, "%s", r.title.c_str());
            gfx::drawTextArgs(vg, v.x + 15, v.y + 31, 16.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, secondary, "%s", r.detail.c_str());
            nvgRestore(vg);
        });
    }

    // the scrolling values: the name, the path, and the three stat blocks
    enum { SCROLL_NAME, SCROLL_PATH, SCROLL_LEFT, SCROLL_DONOR = SCROLL_LEFT + 4, SCROLL_RIGHT = SCROLL_DONOR + 2, SCROLL_COUNT = SCROLL_RIGHT + 4 };

    Game m_game;
    Donor m_donor;
    std::unique_ptr<List> m_list;
    std::vector<Row> m_mods;
    std::vector<mods::LoaderMod> m_loader_mods; // the same rows as m_mods
    std::vector<u8> m_marks; // ticked rows of the open tab
    std::vector<Row> m_saves;
    std::vector<game::GameSaveRow> m_donor_saves;
    std::shared_ptr<save::Menu> m_save_helper; // does the work of the Saves tab
    u64 m_save_bytes{};
    std::string m_last_played;
    std::array<ScrollingText, SCROLL_COUNT> m_scroll{};
    s64 m_tab{};
    s64 m_row{};
};

} // namespace

void ShowInfo(const Game& g, const Donor& donor, std::function<void()> start) {
    App::Push(std::make_unique<DetailsMenu>(g, donor, std::move(start)));
}

} // namespace sphaira::ui::menu::nup_games
