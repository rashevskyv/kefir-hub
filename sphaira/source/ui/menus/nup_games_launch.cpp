// Switch 2 NUP tab: starting a game through a launcher (NX2 Flow, N Launcher, NX2 BreRun).

#include "ui/menus/nup_games_internal.hpp"
#include "ui/menus/ghdl_internal.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "nro.hpp"
#include "nup_launch.hpp"

#include <algorithm>
#include <cstdio>
#include <span>

namespace sphaira::ui::menu::nup_games {
namespace {

using namespace sphaira::nup_launch;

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

// direct: NX2 Flow's loader runs the file and comes back to NX2 Flow; otherwise the NX2 Flow menu opens.
void LaunchFlow(const Game& game, bool direct) {
    std::string args;
    if (direct) {
        std::vector<u8> cfg;
        char path[48];
        std::snprintf(path, sizeof(path), "/nx2-flow/%016lx/game.cfg", game.info.title_id);
        if (R_FAILED(fs::FsNativeSd{}.read_entire_file(fs::FsPath{path}, cfg))) {
            cfg.clear(); // no options set yet
        }
        args = FlowArgs(game.path, {reinterpret_cast<const char*>(cfg.data()), cfg.size()});
    }
    const auto* nro = direct ? FLOW_LOADER : FLOW_MENU;
    log_write("[NUP] %s via %s %s\n", game.path.c_str(), nro, args.c_str());
    if ((direct && args.empty()) || R_FAILED(nro_launch(nro, args))) {
        App::Push<OptionBox>("NX2 Flow could not start."_i18n, "OK"_i18n);
    }
}

} // namespace

auto DefaultSaves(const Game& game, bool device) -> std::vector<nup_saves::Place> {
    fs::FsNativeSd sd;
    const auto accounts = App::GetAccountList();
    std::vector<nup_saves::Place> out;
    const auto add = [&](const char* launcher, const std::string& home, std::initializer_list<const char*> options) {
        std::vector<u8> cfg;
        for (const auto* name : options) {
            if (R_SUCCEEDED(sd.read_entire_file(fs::FsPath{home + name}, cfg))) {
                break;
            }
            cfg.clear();
        }
        for (const auto& a : accounts) {
            out.push_back(nup_saves::DefaultPlace(launcher, home, {reinterpret_cast<const char*>(cfg.data()), cfg.size()}, game.switch1, device, a.uid.uid));
            if (out.back().kind != nup_saves::Kind::User) {
                break; // one folder, whoever plays
            }
        }
    };
    char home[48];
    if (sd.FileExists(fs::FsPath{FLOW_MENU}) && FlowReads(game.path)) {
        std::snprintf(home, sizeof(home), "/nx2-flow/%016lx", game.info.title_id);
        add("NX2 Flow", home, {"/game.cfg"});
    }
    if (!FindFirst(NLAUNCHER_PATHS).empty()) {
        std::snprintf(home, sizeof(home), "/switch/n-launcher/%016lX", game.info.title_id);
        add("N Launcher", home, {"/game.cfg"});
    }
    const auto brerun = nup_saves::BreRunHomes(game.info.title_id);
    for (size_t i = 0; i < brerun.size(); i++) {
        if (sd.FileExists(fs::FsPath{BRERUN_PATHS[i]})) {
            add("BreRun", brerun[i], {"/loader.cfg", "/loader.cfg.previous"});
        }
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
    const auto there = [](const char* p) { return fs::FsNativeSd{}.FileExists(fs::FsPath{p}); };
    if (there(FLOW_MENU) && FlowReads(game.path)) {
        if (there(FLOW_LOADER) && (!game.switch1 || std::ranges::all_of(FLOW_SWITCH1_FILES, there))) {
            choices.push_back({"NX2 Flow: start this game"_i18n, [=] { LaunchFlow(game, true); }});
        }
        choices.push_back({"Open NX2 Flow"_i18n, [=] { LaunchFlow(game, false); }});
    }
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
    const bool from_list = static_cast<bool>(details); // the card only starts the game
    if (details && game.info.title_id) {
        choices.push_back({"Details"_i18n, std::move(details)});
    }

    PopupList::Items items;
    for (const auto& c : choices) {
        items.push_back(c.label);
    }
    App::Push<PopupList>(from_list ? "Actions"_i18n : "Start with"_i18n, items, [choices](auto op) {
        if (op && *op >= 0 && *op < static_cast<s64>(choices.size())) {
            choices[*op].run();
        }
    });
}

} // namespace sphaira::ui::menu::nup_games
