#include "ui/menus/nup_games.hpp"
#include "ui/menus/tools_menu.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/menus/ghdl_internal.hpp"
#include "ui/menus/settings/settings_internal.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "app.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "nro.hpp"
#include "nup_launch.hpp"

#include <algorithm>
#include <memory>

namespace sphaira::ui::menu::nup_games {
namespace {

using namespace sphaira::nup_launch;

constexpr int MAX_DEPTH = 4; // Games/<series>/<game>/<parts>

struct Game {
    std::string path;
    std::string name;
    s64 size{};
};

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
        fs::File f;
        if (R_FAILED(sd.OpenFile(fs::FsPath{path}, FsOpenMode_Read, &f))) {
            continue;
        }
        uint8_t head[4]{};
        u64 read{};
        if (R_SUCCEEDED(f.Read(0, head, sizeof(head), FsReadOption_None, &read)) && IsNupHeader({head, read})) {
            out.push_back({path, DisplayName(path), e.file_size});
        }
    }
}

auto FindBreRun() -> std::string {
    fs::FsNativeSd sd;
    for (const auto* p : BRERUN_PATHS) {
        if (sd.FileExists(fs::FsPath{p})) {
            return p;
        }
    }
    return {};
}

void Launch(const std::string& brerun, const Game& game) {
    log_write("[NUP] %s via %s\n", game.path.c_str(), brerun.c_str());
    if (R_FAILED(nro_launch(brerun, LaunchArg(game.path)))) {
        App::Push<OptionBox>("NX2 BreRun could not start."_i18n, "OK"_i18n);
    }
}

void DownloadAndLaunch(Game game) {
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
            Launch(BRERUN_PATHS[0], game);
        } else if (rc != Result_TransferCancelled) {
            App::PushErrorBox(rc, "NX2 BreRun download failed!"_i18n);
        }
    });
}

void Start(const Game& game) {
    if (const auto brerun = FindBreRun(); !brerun.empty()) {
        Launch(brerun, game);
        return;
    }
    App::Push<OptionBox>(
        "NUP games run through NX2 BreRun. It is not on the card yet. Download it from GitHub now?"_i18n,
        "Back"_i18n, "Download"_i18n, 1, [game](auto op) {
        if (op && *op == 1) {
            DownloadAndLaunch(game);
        }
    });
}

} // namespace

void Open() {
    std::vector<Game> games;
    fs::FsNativeSd sd;
    for (const auto* root : SCAN_ROOTS) {
        Scan(sd, root, 0, games);
    }
    std::ranges::sort(games, [](const auto& a, const auto& b) { return a.name < b.name; });

    std::vector<settings::SettingsItem> rows;
    rows.push_back(settings::MakeHeader("Switch 2 games in NUP format on the card. A starts one through NX2 BreRun."_i18n));
    if (games.empty()) {
        rows.push_back({"No NUP games found"_i18n, "Put .nup files (or all parts of a split one) in /Games on the card."_i18n,
                        {}, nullptr, settings::SettingsItemKind::Normal});
    }
    for (auto& g : games) {
        auto desc = g.path + " · " + grid::FormatBytes(g.size);
        rows.push_back({g.name, std::move(desc), {}, [g]() { Start(g); }, settings::SettingsItemKind::Normal});
    }
    App::Push<tools::SystemToolsMenu>("NUP games"_i18n, std::move(rows));
}

} // namespace sphaira::ui::menu::nup_games
