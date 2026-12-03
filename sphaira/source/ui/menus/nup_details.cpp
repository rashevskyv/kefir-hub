// Switch 2 NUP tab: the full-screen card of one game. Same layout as the installed games'
// Game Details (game_details.cpp): cover with badges, two stat columns, Content / Saves tabs.

#include "ui/menus/nup_games_internal.hpp"
#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/list.hpp"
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

struct SaveRow {
    std::string path;
    u64 bytes{};
    u32 files{};
};

void SumDir(fs::FsNativeSd& sd, const std::string& dir, int depth, SaveRow& out) {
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

auto FormatTime(fs::FsNativeSd& sd, const std::string& path) -> std::string {
    FsTimeStampRaw ts{};
    if (R_FAILED(sd.GetFileTimeStampRaw(fs::FsPath{path}, &ts)) || !ts.is_valid) {
        return {};
    }
    const auto t = static_cast<time_t>(ts.modified);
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
    DetailsMenu(const Game& g, std::string donor, std::function<void()> start)
    : MenuBase{"Game Details"_i18n, MenuFlag_None}, m_game{g}, m_donor{std::move(donor)} {
        SetActions(
            std::make_pair(Button::B, Action{"Back"_i18n, [this]() { SetPop(); }}),
            std::make_pair(Button::L, Action{"Previous tab"_i18n, [this]() { SetTab(m_tab ^ 1); }}),
            std::make_pair(Button::R, Action{"Next tab"_i18n, [this]() { SetTab(m_tab ^ 1); }}),
            std::make_pair(Button::A, Action{"Start with"_i18n, std::move(start)})
        );
        m_list = std::make_unique<List>(1, 4, Vec4{40, 97, 1200, 539}, Vec4{45, 382, 1190, 54}, Vec2{0, 5});
        Load();
    }

    auto GetShortTitle() const -> const char* override { return "Game Details"; }

    void Load() {
        fs::FsNativeSd sd;
        char id[17];
        std::snprintf(id, sizeof(id), "%016lX", m_game.info.title_id);
        for (const bool brerun : {true, false}) {
            for (const auto& dir : nup_launch::GameFolders(id, brerun)) {
                if (sd.DirExists(dir + "/save")) {
                    SaveRow row{dir + "/save"};
                    SumDir(sd, row.path, 0, row);
                    m_save_bytes += row.bytes;
                    m_saves.push_back(std::move(row));
                }
                if (m_last_played.empty() && brerun) {
                    m_last_played = FormatTime(sd, dir + "/log.txt");
                }
            }
        }
    }

    auto Count() const -> size_t {
        return m_tab ? m_saves.size() : m_game.info.parts.size();
    }

    void SetTab(s64 tab) {
        m_tab = tab;
        m_row = 0;
        m_list->SetYoff(0);
    }

    void Update(Controller* controller, TouchInfo* touch) override {
        MenuBase::Update(controller, touch);
        if (touch->is_clicked && touch->in_range(TAB_BAR)) {
            SetTab(touch->cur.x - BAR_X > TAB_W + TAB_GAP);
            return;
        }
        m_list->OnUpdate(controller, touch, m_row, Count(), [this](bool, auto i) { m_row = i; }, this);
    }

    // a bold label, then its value at one column; clipped to the column width
    void DrawStats(NVGcontext* vg, Theme* theme, float x, const std::vector<float>& ys, float w, const std::vector<Stat>& stats) {
        nvgFontSize(vg, 18.f);
        float label_w = 0;
        for (const auto& s : stats) {
            float b[4];
            gfx::textBounds(vg, 0, 0, b, s.label.c_str());
            label_w = std::max(label_w, b[2] - b[0]);
        }
        nvgSave(vg);
        nvgIntersectScissor(vg, x, ys.front() - 4.f, w, ys.back() - ys.front() + 30.f);
        for (size_t i = 0; i < stats.size(); i++) {
            gfx::drawTextBold(vg, x, ys[i], 18.f, theme->GetColour(ThemeEntryID_TEXT), stats[i].label.c_str());
            gfx::drawText(vg, x + label_w + 12.f, ys[i], 18.f, theme->GetColour(ThemeEntryID_TEXT_INFO), (stats[i].value.empty() ? "-" : stats[i].value).c_str());
        }
        nvgRestore(vg);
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
        gfx::drawTextArgs(vg, 265, 105, 28.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, text, "%s", g.name.c_str());
        gfx::drawTextArgs(vg, 265, 140, 18.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, info, "%s", g.info.publisher.c_str());

        char id[17];
        std::snprintf(id, sizeof(id), "%016lX", g.info.title_id);
        std::string mods;
        for (const auto& m : g.modsets) {
            mods += (mods.empty() ? "" : ", ") + m;
        }
        const auto fit = g.fit == nup_preview::Fit::Unknown ? std::string{} : g.fit == nup_preview::Fit::Fits ? "Fits"_i18n : "Too big"_i18n;
        const std::vector<float> rows{STAT_ROW_Y[0], STAT_ROW_Y[1], STAT_ROW_Y[2], STAT_ROW_Y[3]};

        DrawStats(vg, theme, 265.f, rows, 530.f, {
            {"Title ID"_i18n, id},
            {"Version"_i18n, g.info.version + (g.info.has_update ? " (v" + std::to_string(g.info.update_version) + ")" : "")},
            {"Memory"_i18n, npdm::Describe(g.info.memory)},
            {"Mods"_i18n, mods.empty() ? "None"_i18n : mods},
        });
        DrawStats(vg, theme, 810.f, {112.f, 142.f}, 425.f, {
            {"Last played"_i18n, m_last_played},
            {"Donor"_i18n, fit.empty() ? m_donor : fit + " \xC2\xB7 " + m_donor},
        });
        DrawStats(vg, theme, 810.f, rows, 425.f, {
            {"Components"_i18n, std::to_string(g.info.parts.size())},
            {"Size"_i18n, FormatBytes(g.size) + (g.parts > 1 ? " (" + std::to_string(g.parts) + " " + "files"_i18n + ")" : "")},
            {"Saves"_i18n, std::to_string(m_saves.size()) + " (" + FormatBytes(m_save_bytes) + ")"},
            {"Update"_i18n, g.info.has_update ? "v" + std::to_string(g.info.update_version) : g.update_beside ? "Found"_i18n : "None"_i18n},
        });
        nvgSave(vg);
        nvgIntersectScissor(vg, 265, 280, 970, 24);
        gfx::drawText(vg, 265, 289, 14.f, info, g.path.c_str());
        nvgRestore(vg);

        // the tab bar and the panel, as in the installed games' card
        const float body_top = TAB_TOP + TAB_H;
        const auto surface = theme->GetColour(ThemeEntryID_POPUP);
        gfx::drawRectVarying(vg, LIST_AREA, surface, 0.f, 0.f, 8.f, 8.f);
        const std::array<std::string, 2> names{"Content"_i18n, "Saves"_i18n};
        const std::array<size_t, 2> counts{g.info.parts.size(), m_saves.size()};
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
            const auto empty = m_tab ? "No save data found for this title"_i18n : "No installed components"_i18n;
            gfx::drawText(vg, 640, 475, 22.f, info, empty.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
            return;
        }

        m_list->Draw(vg, theme, Count(), m_row, [this](auto* vg, auto* theme, auto v, auto index) {
            const bool selected = index == m_row;
            const auto primary = theme->GetColour(selected ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT);
            const auto secondary = theme->GetColour(ThemeEntryID_TEXT_INFO);
            if (selected) {
                gfx::drawRectOutline(vg, theme, 4.f, v, 4.f);
            } else {
                gfx::drawRect(vg, v, theme->GetColour(ThemeEntryID_BACKGROUND), 4.f);
            }
            if (!m_tab) {
                const auto& p = m_game.info.parts[index];
                gfx::drawTextBold(vg, v.x + 15, v.y + 7, 18.f, theme->GetColour(ThemeEntryID_HIGHLIGHT_1), "[NUP]");
                gfx::drawTextArgs(vg, v.x + 105, v.y + 6, 20.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, primary, "%s", KindName(p.kind));
                if (p.kind == 0 && !m_game.info.version.empty()) {
                    gfx::drawTextArgs(vg, v.x + 430, v.y + 8, 17.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, secondary, "%s (v%u)", m_game.info.version.c_str(), p.version);
                } else {
                    gfx::drawTextArgs(vg, v.x + 430, v.y + 8, 17.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, secondary, "v%u", p.version);
                }
                gfx::drawTextArgs(vg, v.x + 15, v.y + 31, 16.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, secondary, "Title ID  %016lX", p.id);
            } else {
                const auto& s = m_saves[index];
                gfx::drawTextArgs(vg, v.x + 15, v.y + 7, 18.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, primary, "%s", s.path.c_str());
                gfx::drawTextArgs(vg, v.x + 15, v.y + 31, 16.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, secondary, "%s \xC2\xB7 %u %s",
                    FormatBytes(s.bytes).c_str(), s.files, "files"_i18n.c_str());
            }
        });
    }

    Game m_game;
    std::string m_donor;
    std::unique_ptr<List> m_list;
    std::vector<SaveRow> m_saves;
    u64 m_save_bytes{};
    std::string m_last_played;
    s64 m_tab{};
    s64 m_row{};
};

} // namespace

void ShowInfo(const Game& g, const std::string& donor_text, std::function<void()> start) {
    App::Push(std::make_unique<DetailsMenu>(g, donor_text, std::move(start)));
}

} // namespace sphaira::ui::menu::nup_games
