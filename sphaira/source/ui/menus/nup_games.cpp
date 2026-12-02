#include "ui/menus/nup_games.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/menus/ghdl_internal.hpp"
#include "ui/list.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "app.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "nro.hpp"
#include "nup_launch.hpp"
#include "nup_preview.hpp"
#include "sw2_dump.hpp"
#include "title_info.hpp"

#include <algorithm>
#include <memory>

namespace sphaira::ui::menu::nup_games {
namespace {

using namespace sphaira::nup_launch;
using nup_preview::Fit;

constexpr int MAX_DEPTH = 4; // Games/<series>/<game>/<parts>
constexpr float FIT_PILL_W = 150.f;

struct Game {
    std::string path;
    std::string name;
    s64 size{};
    nup_preview::Preview info{};
    Fit fit{Fit::Unknown};
    int image{};
    bool icon_tried{};
};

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
        auto info = Preview(sd, path, e.file_size);
        if (info.ok) {
            auto title = info.title.empty() ? DisplayName(path) : info.title;
            out.push_back({path, std::move(title), e.file_size, std::move(info)});
        }
    }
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

void LaunchBreRun(const std::string& brerun, const Game& game) {
    log_write("[NUP] %s via %s %s\n", game.path.c_str(), brerun.c_str(), LaunchArg(game.path).c_str());
    if (R_FAILED(nro_launch(brerun, LaunchArg(game.path)))) {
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

void ChooseLauncher(const Game& game) {
    const auto nlauncher = FindFirst(NLAUNCHER_PATHS);
    const bool loader = !nlauncher.empty() && fs::FsNativeSd{}.FileExists(fs::FsPath{NLAUNCHER_LOADER});
    const auto brerun = FindFirst(BRERUN_PATHS);

    struct Choice {
        std::string label;
        std::function<void()> run;
    };
    std::vector<Choice> choices;
    if (loader) {
        choices.push_back({"N Launcher: start this game"_i18n, [=] { LaunchNLauncher(nlauncher, game, true); }});
    }
    if (!nlauncher.empty()) {
        choices.push_back({"Open N Launcher"_i18n, [=] { LaunchNLauncher(nlauncher, game, false); }});
    }
    if (!brerun.empty()) {
        choices.push_back({"NX2 BreRun"_i18n, [=] { LaunchBreRun(brerun, game); }});
    } else {
        choices.push_back({"NX2 BreRun (download)"_i18n, [=] { DownloadBreRun(game); }});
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
    Menu(MenuBase* games, std::vector<Game> entries, npdm::Memory donor, std::string donor_name)
    : grid::Menu{"NUP games"_i18n, MenuFlag_TabBar}, m_entries{std::move(entries)}, m_donor{donor} {
        for (auto& g : m_entries) {
            g.fit = nup_preview::Fits(g.info.memory, m_donor);
        }
        if (m_donor.ok) {
            m_donor_text = "Donor"_i18n + ": " + donor_name + " \xC2\xB7 " + npdm::Describe(m_donor);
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
        SetAction(Button::A, Action{"Start"_i18n, [this]() {
            if (!m_entries.empty()) {
                ChooseLauncher(m_entries[m_index]);
            }
        }});
        OnLayoutChange(m_list, grid::LayoutType_List);
        SetIndex(0);
    }

    ~Menu() override {
        for (const auto& g : m_entries) {
            if (g.image) {
                nvgDeleteImage(App::GetVg(), g.image);
            }
        }
    }

    auto GetShortTitle() const -> const char* override { return "NUP"; }

    void Update(Controller* controller, TouchInfo* touch) override {
        MenuBase::Update(controller, touch);
        m_list->OnUpdate(controller, touch, m_index, m_entries.size(), [this](bool touch, auto i) {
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
        if (m_entries.empty()) {
            const float cx = SCREEN_WIDTH / 2.f, cy = (tab_bar::BOTTOM + 646.f) / 2.f;
            gfx::drawTextArgs(vg, cx, cy - 20.f, 28.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT), "%s", "No NUP games found"_i18n.c_str());
            gfx::drawTextArgs(vg, cx, cy + 20.f, 20.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", "Put .nup files (or all parts of a split one) in /Games on the card."_i18n.c_str());
            return;
        }

        bool loaded_icon = false; // one icon per frame: each is a read from the card
        m_list->Draw(vg, theme, m_entries.size(), m_index, [this, &loaded_icon](auto* vg, auto* theme, auto v, auto pos) {
            auto& g = m_entries[pos];
            if (!g.icon_tried && !loaded_icon) {
                g.icon_tried = loaded_icon = true;
                g.image = LoadIcon(vg, g);
            }
            const auto path_line = g.path + "  \xC2\xB7  " + grid::FormatBytes(g.size);
            const auto memory = npdm::Describe(g.info.memory);
            DrawEntry(vg, theme, grid::LayoutType_List, v, pos == m_index, g.image, g.name.c_str(), path_line.c_str(), memory.c_str(), false, FIT_PILL_W);
            DrawFit(vg, theme, v, g.fit);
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

    // green "Fits" / red "Too big" against the donor, at the right end of the row
    void DrawFit(NVGcontext* vg, Theme* theme, const Vec4& v, Fit fit) const {
        if (fit == Fit::Unknown) {
            return;
        }
        const bool ok = fit == Fit::Fits;
        const Vec4 pill{v.x + v.w - FIT_PILL_W + 10.f, v.y + v.h / 2.f - 15.f, FIT_PILL_W - 20.f, 30.f};
        gfx::drawRect(vg, pill, ok ? nvgRGB(30, 130, 60) : nvgRGB(170, 45, 45), 15.f);
        gfx::drawTextArgs(vg, pill.x + pill.w / 2.f, pill.y + pill.h / 2.f, 18.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, nvgRGB(255, 255, 255), "%s",
                          ok ? "Fits"_i18n.c_str() : "Too big"_i18n.c_str());
    }

    void SetIndex(s64 index) {
        m_index = m_entries.empty() ? 0 : std::clamp<s64>(index, 0, m_entries.size() - 1);
        if (!m_index) {
            m_list->SetYoff(0);
        }
        if (m_entries.empty()) {
            SetTitleSubHeading(m_donor_text);
            return;
        }
        const auto& g = m_entries[m_index];
        char id[17];
        std::snprintf(id, sizeof(id), "%016lX", g.info.title_id);
        SetTitleSubHeading(m_donor_text.empty() ? std::string{id} : m_donor_text);
        this->SetSubHeading(std::to_string(m_index + 1) + " / " + std::to_string(m_entries.size()));
    }

    std::vector<Game> m_entries;
    npdm::Memory m_donor;
    std::string m_donor_text;
    s64 m_index{};
    std::unique_ptr<List> m_list{};
};

} // namespace

void Open(MenuBase* games) {
    std::vector<Game> games_found;
    fs::FsNativeSd sd;
    for (const auto* root : SCAN_ROOTS) {
        Scan(sd, root, 0, games_found);
    }
    std::vector<u8> cfg;
    if (R_SUCCEEDED(sd.read_entire_file(fs::FsPath{NLAUNCHER_CFG}, cfg))) {
        if (const auto folder = NLauncherGamesFolder({reinterpret_cast<const char*>(cfg.data()), cfg.size()}); !folder.empty()) {
            Scan(sd, folder, 0, games_found);
        }
    }
    std::ranges::sort(games_found, [](const auto& a, const auto& b) { return a.name < b.name; });

    // the donor: the game whose process the Hub runs in. A NUP runs in that process, so it gets the
    // donor's main.npdm and with it the donor's RM and SR.
    npdm::Memory donor{};
    std::string donor_name;
    u64 program_id{};
    if (App::IsApplication() && R_SUCCEEDED(svcGetInfo(&program_id, InfoType_ProgramId, CUR_PROCESS_HANDLE, 0))) {
        const u64 app_id = program_id & ~u64{0xFFF};
        donor = sw2dump::Memory(app_id);
        const auto* t = title::Get(app_id);
        char id[17];
        std::snprintf(id, sizeof(id), "%016lX", app_id);
        donor_name = t && t->lang.name[0] ? t->lang.name : id;
        log_write("[NUP] donor %016lX %s\n", app_id, npdm::Describe(donor).c_str());
    }
    App::Push(std::make_unique<Menu>(games, std::move(games_found), donor, std::move(donor_name)));
}

} // namespace sphaira::ui::menu::nup_games
