#include "ui/menus/nup_games_internal.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/menus/game/game_internal.hpp"
#include "ui/nvg_util.hpp"
#include "ui/sidebar.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "nup_badges.hpp"
#include "nup_launch.hpp"

#include <algorithm>
#include <ctime>

namespace sphaira::ui::menu::nup_games {
namespace {

using nup_preview::Fit;

struct Pill {
    std::string text;
    NVGcolor col;
};

const NVGcolor MEMORY_COL = nvgRGBA(90, 100, 130, 255);

auto TitleHex(const Game& g) -> std::string {
    char id[17];
    std::snprintf(id, sizeof(id), "%016lX", g.info.title_id);
    return id;
}

auto BadgePills(const Game& g) -> std::vector<Pill> {
    std::vector<Pill> out;
    const nup_badges::Input in{g.info.has_base, g.info.has_update || g.update_beside, g.info.dlc_count,
        static_cast<uint32_t>(g.modsets.size())};
    for (auto& b : nup_badges::Make(in)) {
        out.push_back({std::move(b.text), game::GameBadgeColour(b.kind)});
    }
    return out;
}

// RM over SR, as the badges of the game itself
auto MemoryPills(const Game& g, bool unit) -> std::vector<Pill> {
    if (!g.info.memory.ok) {
        return {};
    }
    const auto tail = unit ? " MiB" : "";
    return {{"RM " + std::to_string(g.info.memory.rm_mib) + tail, MEMORY_COL},
            {"SR " + std::to_string(g.info.memory.sr_mib) + tail, MEMORY_COL}};
}

auto PillWidth(NVGcontext* vg, float font, const Pill& p) -> float {
    float b[4]{};
    nvgFontSize(vg, font);
    gfx::textBounds(vg, 0, 0, b, p.text.c_str());
    return b[2] - b[0] + font * 0.8f;
}

void DrawPill(NVGcontext* vg, float x, float y, float w, float h, float font, const Pill& p) {
    gfx::drawRect(vg, x - 1.f, y - 1.f, w + 2.f, h + 2.f, nvgRGBA(0, 0, 0, 255), 4.f);
    gfx::drawRect(vg, x, y, w, h, p.col, 3.f);
    gfx::drawText(vg, x + w * 0.5f, y + h * 0.5f, font, nvgRGBA(255, 255, 255, 255), p.text.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
}

// the pills side by side from x, or the same width one under another
float DrawPillRow(NVGcontext* vg, float x, float y, float h, float font, const std::vector<Pill>& pills) {
    for (const auto& p : pills) {
        const float w = PillWidth(vg, font, p);
        DrawPill(vg, x, y, w, h, font, p);
        x += w + 5.f;
    }
    return x;
}

// ---- the saves and the log of a game, for the info page ----

struct SaveInfo {
    std::string path;
    u64 bytes{};
    u32 files{};
};

void SumDir(fs::FsNativeSd& sd, const std::string& dir, int depth, SaveInfo& out) {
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

} // namespace

void ProbeMods(Game& g) {
    fs::FsNativeSd sd;
    for (const auto& dir : nup_launch::GameFolders(TitleHex(g), true)) {
        fs::Dir d;
        std::vector<FsDirectoryEntry> entries;
        if (R_FAILED(sd.OpenDirectory(fs::FsPath{dir + "/modsets"}, FsDirOpenMode_ReadDirs, &d)) || R_FAILED(d.ReadAll(entries))) {
            continue;
        }
        d.Close();
        for (const auto& e : entries) {
            if (std::ranges::find(g.modsets, e.name) == g.modsets.end()) {
                g.modsets.emplace_back(e.name);
            }
        }
    }
}

void DrawListRow(NVGcontext* vg, Theme* theme, const Vec4& v, bool selected, const Game& g, RowText& text) {
    const float icon = v.h - 16.f;
    gfx::drawImage(vg, Vec4{v.x + 8.f, v.y + 8.f, icon, icon}, g.image ?: App::GetDefaultImage(), 5);

    // right to left: the size (always last), the fit pill, RM over SR
    const auto info_col = theme->GetColour(ThemeEntryID_TEXT_INFO);
    float x = v.x + v.w - 15.f;
    float b[4]{};
    nvgFontSize(vg, 18.f);
    gfx::textBounds(vg, 0, 0, b, grid::LIST_INFO_VALUE_SAMPLE);
    gfx::drawText(vg, x, v.y + v.h / 2.f, 18.f, info_col, grid::FormatBytes(g.size).c_str(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
    x -= (b[2] - b[0]) + grid::LIST_INFO_COL_GAP + 6.f;

    if (g.fit != Fit::Unknown) {
        const bool ok = g.fit == Fit::Fits;
        const Pill fit{ok ? "Fits"_i18n : "Too big"_i18n, ok ? nvgRGB(30, 130, 60) : nvgRGB(170, 45, 45)};
        const float w = std::max(80.f, PillWidth(vg, 18.f, fit));
        DrawPill(vg, x - w, v.y + v.h / 2.f - 14.f, w, 28.f, 18.f, fit);
        x -= w + 12.f;
    }

    const auto memory = MemoryPills(g, true);
    if (!memory.empty()) {
        const float w = std::max(PillWidth(vg, 15.f, memory[0]), PillWidth(vg, 15.f, memory[1]));
        for (size_t i = 0; i < memory.size(); i++) {
            DrawPill(vg, x - w, v.y + v.h / 2.f - 25.f + i * 28.f, w, 22.f, 15.f, memory[i]);
        }
        x -= w + 12.f;
    }

    const float text_x = v.x + 8.f + icon + 14.f;
    const float clip = x - text_x;
    const auto align = NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE;
    text.name.Draw(vg, selected, text_x, v.y + 24.f, clip, 21.f, align, theme->GetColour(selected ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT), g.name);
    text.path.Draw(vg, selected, text_x, v.y + 50.f, clip, 15.f, align, info_col, g.path);
    DrawPillRow(vg, text_x, v.y + v.h - 34.f, 22.f, 14.f, BadgePills(g));
}

void DrawTilePills(NVGcontext* vg, const Vec4& icon, const Game& g) {
    const bool small = icon.w < 130.f;
    const float font = small ? 11.f : 13.f;
    const float h = font + 6.f;
    const float gap = 3.f;
    const auto draw_column = [&](const std::vector<Pill>& pills, float y, bool up) {
        float widest = 0.f;
        for (const auto& p : pills) {
            widest = std::max(widest, PillWidth(vg, font, p));
        }
        widest = std::min(widest, icon.w - 10.f);
        for (size_t i = 0; i < pills.size(); i++) {
            DrawPill(vg, icon.x + 5.f, up ? y + i * (h + gap) : y - (pills.size() - i) * (h + gap) + gap, widest, h, font, pills[i]);
        }
    };
    draw_column(BadgePills(g), icon.y + 5.f, true);
    draw_column(MemoryPills(g, false), icon.y + icon.h - 5.f, false);
}

void ShowInfo(const Game& g, const std::string& donor_text) {
    auto sidebar = std::make_unique<Sidebar>("Details"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(sidebar)));
    const auto row = [&sidebar](const std::string& label, std::string value) {
        sidebar->Add<SidebarEntryTextBase>(label, value.empty() ? "-" : value, []() {});
    };

    sidebar->Add<SidebarEntryHeader>(g.name);
    row("Title ID"_i18n, TitleHex(g));
    row("Version"_i18n, g.info.version);
    std::string has;
    const auto add = [&has](const std::string& s) { has += (has.empty() ? "" : ", ") + s; };
    if (g.info.has_base) add("Base");
    if (g.info.has_update) add("Update v" + std::to_string(g.info.update_version));
    else if (g.update_beside) add("Update");
    if (g.info.dlc_count) add("DLC " + std::to_string(g.info.dlc_count));
    row("Content"_i18n, has);
    row("Memory"_i18n, npdm::Describe(g.info.memory));
    if (!donor_text.empty()) {
        const auto fit = g.fit == Fit::Unknown ? std::string{} : (g.fit == Fit::Fits ? "Fits"_i18n : "Too big"_i18n) + " Â· ";
        row("Donor"_i18n, fit + donor_text);
    }

    sidebar->Add<SidebarEntryHeader>("LOCATION"_i18n);
    row("Location"_i18n, g.path);
    row("Size"_i18n, grid::FormatBytes(g.size) + (g.parts > 1 ? " (" + std::to_string(g.parts) + " " + "files"_i18n + ")" : ""));

    sidebar->Add<SidebarEntryHeader>("Mods"_i18n);
    std::string mods;
    for (const auto& m : g.modsets) {
        mods += (mods.empty() ? "" : ", ") + m;
    }
    row("LayeredFS", mods.empty() ? "None"_i18n : mods);

    // saves and the last start, from the folders the launchers keep per game
    sidebar->Add<SidebarEntryHeader>("Saves"_i18n);
    fs::FsNativeSd sd;
    SaveInfo save;
    std::string started;
    const auto id = TitleHex(g);
    for (const bool brerun : {true, false}) {
        for (const auto& dir : nup_launch::GameFolders(id, brerun)) {
            if (save.path.empty() && sd.DirExists(dir + "/save")) {
                save.path = dir + "/save";
                SumDir(sd, save.path, 0, save);
            }
            if (started.empty() && brerun) {
                started = FormatTime(sd, dir + "/log.txt");
            }
        }
    }
    row("Folder"_i18n, save.path);
    if (!save.path.empty()) {
        row("Size"_i18n, grid::FormatBytes(save.bytes) + " (" + std::to_string(save.files) + " " + "files"_i18n + ")");
    }
    row("Last played"_i18n, started);
}

} // namespace sphaira::ui::menu::nup_games
