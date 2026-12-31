// Switch 2: starting a game through a launcher (NX2 Flow, N Launcher, NX2 BreRun), and giving one a game.

#include "ui/menus/nup_games_internal.hpp"
#include "ui/menus/nup_games.hpp"
#include "ui/menus/ghdl_internal.hpp"
#include "remote_shop.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "game_file.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "nro.hpp"
#include "nsp_dump.hpp"
#include "nsz_unpack.hpp"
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

// leaving the Hub ends a copy or an install that runs in it
auto Busy() -> bool {
    if (!App::HasActiveTransfer()) {
        return false;
    }
    App::Push<OptionBox>("A copy or an install is still running. Wait until it finishes."_i18n, "OK"_i18n);
    return true;
}

// an NSP copied only in part starts and then fails: its own table says how long it is
auto Complete(const std::string& path) -> bool {
    fs::FsNativeSd sd;
    fs::File file;
    s64 size{};
    if (R_FAILED(sd.OpenFile(fs::FsPath{path}, FsOpenMode_Read, &file)) || R_FAILED(file.GetSize(&size))) {
        return false;
    }
    file.Close();
    auto dump = game_file::SplitReader(sd, path, size);
    nsp_dump::Table table;
    return nsp_dump::ReadTable([&dump](void* out, uint64_t off, size_t n) { return dump.Read(off, out, n); }, table) && table.end <= dump.Size();
}

// a NUP starts at once. A Switch 1 dump opens BreRun's library: only its card there (A) starts
// the LayeredFS runtime; no argument does, and --switch1-menu opens Compatibility mode (r129).
void LaunchBreRun(const std::string& brerun, const Game& game) {
    if (Busy()) {
        return;
    }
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
    if (Busy()) {
        return;
    }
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

// the file NX2 Flow's loader takes for the game: the game's own, or for an NSZ (which it does not read) the
// unpacked copy beside it. Empty: there is none
auto FlowPath(const Game& game) -> std::string {
    if (FlowReads(game.path)) {
        return game.path;
    }
    fs::FsNativeSd sd;
    const auto dir = Switch1Unpacked(game.path);
    return sd.FileExists(fs::FsPath{dir + "/exefs/main"}) && sd.FileExists(fs::FsPath{dir + "/romfs.bin"}) ? dir : std::string{};
}

// NX2 Flow is not on the card: its latest release is unzipped to the card's root, then the game starts
void DownloadFlow(Game game) {
    App::Push<ProgressBox>(0, "NX2 Flow"_i18n, "", [](auto pbox) -> Result {
        std::vector<gh::GhApiEntry> releases;
        R_TRY(gh::DownloadReleaseJsonJson(pbox, FLOW_RELEASE_API, releases));
        R_UNLESS(!releases.empty(), Result_GhdlEmptyAsset);
        // the release also has a kaiHEN fork zip: never that one
        for (const auto& a : releases.front().assets) {
            if (a.name.starts_with("nx2-flow-") && a.name.ends_with(".zip")) {
                const gh::AssetEntry target{.path = "/"};
                return gh::DownloadApp(pbox, a, &target);
            }
        }
        return Result_GhdlEmptyAsset;
    }, [game](Result rc) {
        if (R_SUCCEEDED(rc) && fs::FsNativeSd{}.FileExists(fs::FsPath{FLOW_LOADER})) {
            StartGame(game);
        } else if (rc != Result_TransferCancelled) {
            App::PushErrorBox(R_FAILED(rc) ? rc : Result_GhdlEmptyAsset, "NX2 Flow download failed!"_i18n);
        }
    });
}

// direct: NX2 Flow's loader runs the file, and closing the game comes back to the Hub; else the NX2 Flow menu opens.
void LaunchFlow(const Game& game, bool direct) {
    if (Busy()) {
        return;
    }
    std::string args;
    if (direct) {
        std::vector<u8> cfg;
        char path[48];
        std::snprintf(path, sizeof(path), "/nx2-flow/%016lx/game.cfg", game.info.title_id);
        if (R_FAILED(fs::FsNativeSd{}.read_entire_file(fs::FsPath{path}, cfg))) {
            cfg.clear(); // no options set yet
        }
        args = FlowArgs(game.path, App::GetExePath().s, {reinterpret_cast<const char*>(cfg.data()), cfg.size()});
    }
    const auto* nro = direct ? FLOW_LOADER : FLOW_MENU;
    log_write("[NUP] %s via %s %s\n", game.path.c_str(), nro, args.c_str());
    if ((direct && args.empty()) || R_FAILED(nro_launch(nro, args))) {
        App::Push<OptionBox>("NX2 Flow could not start."_i18n, "OK"_i18n);
    }
}

enum class To { Flow, BreRun, NLauncher };

struct Target {
    To to;
    const char* name;
    std::string nro;
    std::string folder;
    bool now{}; // the game starts as soon as its files are there, without a question
};

auto ReadText(const char* path) -> std::string {
    std::vector<u8> data;
    if (R_FAILED(fs::FsNativeSd{}.read_entire_file(fs::FsPath{path}, data))) {
        return {};
    }
    return {reinterpret_cast<const char*>(data.data()), data.size()};
}

auto FileName(const fs::FsPath& path) -> std::string_view {
    const std::string_view p{path.s};
    return p.substr(p.find_last_of('/') + 1);
}

auto Switch1GameAt(const std::string& path) -> Game {
    Game game{path, path.empty() ? std::string{} : Switch1Name(path)};
    game.switch1 = true;
    if (u64 id{}; shop::ParseTitleId(path, id)) {
        game.info.title_id = id & ~u64{0xFFF};
    }
    return game;
}

// the files are in the launcher's folder: start the game, or open the launcher. `path`: the one game, else empty.
void OfferStart(const Target& target, const std::string& path) {
    const auto game = Switch1GameAt(path);
    const auto ask = [](const std::string& message, const std::string& yes, std::function<void()> run) {
        App::Push<OptionBox>(message, "Close"_i18n, yes, 1, [run](auto op) {
            if (op && *op) {
                run();
            }
        });
    };

    const auto chosen = "The game is in the launcher's folder. Choose it there."_i18n;
    if (target.to == To::BreRun) {
        // BreRun's only argument for a Switch 1 file starts its experimental Compatibility mode: open the library
        ask(chosen, "NX2 BreRun"_i18n, [nro = target.nro, game] { LaunchBreRun(nro, game); });
    } else if (target.to == To::NLauncher) {
        ask(chosen, "Open N Launcher"_i18n, [nro = target.nro, game] { LaunchNLauncher(nro, game, false); });
    } else if (path.empty()) {
        App::Notify("The games are on the card. Start them from Games."_i18n);
    } else if (target.now) {
        StartGame(game);
    } else {
        ask("The game is in the launcher's folder. Start it now?"_i18n, "Start"_i18n, [game] { StartGame(game); });
    }
}

void CopyToLauncher(fs::Fs* src, const std::vector<fs::FsPath>& files, bool on_sd, const Target& target) {
    std::vector<std::string> to;
    std::vector<bool> copy;
    std::string game;
    int games = 0;
    for (const auto& file : files) {
        // already where the launcher looks: it stays there
        const bool there = on_sd && (target.to == To::BreRun ? BreRunSees(file.s) : IsUnder(file.s, target.folder));
        to.push_back(there ? std::string{file.s} : SendPath(target.folder, FileName(file)));
        copy.push_back(!there);
        if (Switch1Dump(FileName(file)) == Switch1::Game && !Switch1IsUpdate(FileName(file))) {
            game = to.back();
            games++;
        }
    }
    if (games != 1) {
        game.clear();
    }
    if (std::ranges::none_of(copy, [](bool c) { return c; })) {
        OfferStart(target, game);
        return;
    }

    App::Push<ProgressBox>(0, "Copying"_i18n, target.name, [src, files, to, copy](auto pbox) -> Result {
        fs::FsNativeSd sd;
        R_TRY(sd.GetFsOpenResult());
        for (size_t i = 0; i < files.size(); i++) {
            R_TRY(pbox->ShouldExitResult());
            if (!copy[i]) {
                continue;
            }
            pbox->SetTitle(std::string{FileName(files[i])});
            const fs::FsPath dst{to[i]};
            FsTimeStampRaw ts{};
            s64 have{}, want{};
            if (R_SUCCEEDED(sd.FileGetSizeAndTimestamp(dst, &ts, &have))) {
                // the same size: copied before. Another size: some other file, never written over
                R_TRY(src->FileGetSizeAndTimestamp(files[i], &ts, &want));
                R_UNLESS(have == want, FsError_PathAlreadyExists);
                continue;
            }
            sd.CreateDirectoryRecursivelyWithPath(dst);
            // a launcher never sees half a game: the file takes its name once it is whole
            const fs::FsPath part{to[i] + ".part"};
            sd.DeleteFile(part);
            if (const auto rc = pbox->CopyFile(src, &sd, files[i], part); R_FAILED(rc)) {
                sd.DeleteFile(part); // it has the full size from the start: gigabytes left on the card
                return rc;
            }
            R_TRY(sd.RenameFile(part, dst));
        }
        R_SUCCEED();
    }, [target, game](Result rc) {
        if (R_SUCCEEDED(rc)) {
            OfferStart(target, game);
        } else if (rc == FsError_PathAlreadyExists) {
            App::Push<OptionBox>("A different file with this name is already in the launcher folder. It was left as it is."_i18n, "OK"_i18n);
        } else if (rc != Result_TransferCancelled) {
            App::PushErrorBox(rc, "Copy failed!"_i18n);
        }
    });
}

} // namespace

void SendSwitch1(fs::Fs* src, std::vector<fs::FsPath> files, bool on_sd, std::function<void()> install_update, bool start, std::function<void()> changed) {
    const auto base = [](const fs::FsPath& f) { return Switch1Dump(FileName(f)) == Switch1::Game && !Switch1IsUpdate(FileName(f)); };
    if (start && std::ranges::count_if(files, base) == 1) {
        const auto game = Switch1GameAt(std::ranges::find_if(files, base)->s);
        if (on_sd && !FlowPath(game).empty()) {
            StartGame(game); // on the card already: nothing to copy
            return;
        }
        if (!on_sd && FlowReads(game.path)) {
            const Target target{To::Flow, "NX2 Flow", FLOW_MENU, CfgFolder(ReadText("/nx2-flow/menu.cfg"), "/nx2-flow/games"), true};
            CopyToLauncher(src, files, on_sd, target);
            return;
        }
    }

    const bool readable = std::ranges::all_of(files, [](const fs::FsPath& f) { return Switch1Dump(FileName(f)) != Switch1::No; });
    const bool flow_reads = std::ranges::all_of(files, [](const fs::FsPath& f) { return FlowReads(f.s); });
    const bool update = std::ranges::all_of(files, [](const fs::FsPath& f) { return Switch1IsUpdate(FileName(f)); });
    const bool flow = fs::FsNativeSd{}.FileExists(fs::FsPath{FLOW_MENU});

    std::vector<Target> targets;
    if (readable) {
        if (flow && flow_reads) {
            targets.push_back({To::Flow, "NX2 Flow", FLOW_MENU, CfgFolder(ReadText("/nx2-flow/menu.cfg"), "/nx2-flow/games")});
        }
        if (const auto brerun = FindFirst(BRERUN_PATHS); !brerun.empty()) {
            targets.push_back({To::BreRun, "NX2 BreRun", brerun, "/Games/Switch1"});
        }
        if (const auto nlauncher = FindFirst(NLAUNCHER_PATHS); !nlauncher.empty()) {
            targets.push_back({To::NLauncher, "N Launcher", nlauncher, CfgFolder(ReadText(NLAUNCHER_CFG), "/Games")});
        }
    }

    PopupList::Items items;
    std::vector<std::function<void()>> runs;
    for (const auto& target : targets) {
        items.push_back(target.name);
        runs.push_back([src, files, on_sd, target] { CopyToLauncher(src, files, on_sd, target); });
    }
    // NX2 Flow does not read NSZ: on the card it can be unpacked where it lies
    std::vector<std::string> packed;
    for (const auto& f : files) {
        const auto whole = Switch1Whole(f.s);
        const auto name = FolderKey(f.s);
        const bool later_part = name != whole && !name.ends_with(".001");
        if (on_sd && whole.ends_with(".nsz") && !later_part && !fs::FsNativeSd{}.FileExists(fs::FsPath{nsz::NspPath(f.s)})) {
            packed.emplace_back(f.s);
        }
    }
    if (!packed.empty()) {
        items.push_back("Unpack NSZ to NSP"_i18n);
        runs.push_back([packed, changed] { UnpackNsz(packed, changed); });
    }
    if (install_update) {
        const auto at = update ? 0 : items.size(); // first when the name says the file is an update
        items.insert(items.begin() + at, "Install as a game update"_i18n);
        runs.insert(runs.begin() + at, std::move(install_update));
    }
    if (items.empty()) {
        App::Push<OptionBox>("No launcher on this console can take this file. NX2 Flow reads NSP and XCI. NX2 BreRun and N Launcher read NSZ too."_i18n, "OK"_i18n);
        return;
    }
    const auto title = readable && flow && !flow_reads ? "Copy to a launcher (NX2 Flow does not read NSZ)"_i18n : "Copy to a launcher"_i18n;
    App::Push<PopupList>(title, items, [runs](auto op) {
        if (op && *op >= 0 && *op < static_cast<s64>(runs.size())) {
            runs[*op]();
        }
    });
}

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
    if (sd.FileExists(fs::FsPath{FLOW_MENU}) && !FlowPath(game).empty()) {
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

void StartGame(const Game& game, std::function<void()> details) {
    const auto path = FlowPath(game);
    if (path.empty()) {
        ChooseLauncher(game, std::move(details));
        return;
    }
    fs::FsNativeSd sd;
    if (!sd.FileExists(fs::FsPath{FLOW_LOADER})) {
        DownloadFlow(game);
        return;
    }
    if (game.switch1) {
        if (!HasSwitch1Modules()) {
            TakeSwitch1Modules([game] { StartGame(game); });
            return;
        }
        // an unpacked copy is read as it is; a dump is opened with the console's keys
        if (path == game.path && !sd.FileExists(fs::FsPath{FLOW_KEYS})) {
            App::Push<OptionBox>("Switch 1 games need the console's keys: /switch/prod.keys."_i18n, "OK"_i18n);
            return;
        }
        if (path == game.path && !Switch1IsXci(path)) {
            auto files = game.extras;
            std::erase_if(files, [](const std::string& file) { return !FlowReads(file); }); // an NSZ is not read, whole or not
            files.push_back(path);
            for (const auto& file : files) {
                if (!Switch1IsXci(file) && !Complete(file)) {
                    App::Push<OptionBox>("This file is not complete. Copy it again."_i18n + "\n" + file.substr(file.find_last_of('/') + 1), "OK"_i18n);
                    return;
                }
            }
        }
    }
    auto run = game;
    run.path = path;
    // the game is an NSP, its update or a DLC still is not: the list's badges would promise them
    if (const auto nsz = NszFiles(game); path == game.path && !nsz.empty()) {
        App::Push<OptionBox>("NX2 Flow does not read NSZ: the game starts without these files."_i18n, "Unpack"_i18n, "Start"_i18n, 1, [run, nsz](auto op) {
            if (!op) {
                return;
            }
            *op ? LaunchFlow(run, true) : UnpackNsz(nsz);
        });
        return;
    }
    LaunchFlow(run, true);
}

bool StartNupFile(const std::string& path) {
    fs::FsNativeSd sd;
    fs::File file;
    s64 size{};
    u8 head[4]{};
    u64 got{};
    if (R_FAILED(sd.OpenFile(fs::FsPath{path}, FsOpenMode_Read, &file)) || R_FAILED(file.GetSize(&size)) ||
        R_FAILED(file.Read(0, head, sizeof(head), FsReadOption_None, &got)) || !IsNupHeader({head, got})) {
        return false;
    }
    file.Close();
    Game game{path, DisplayName(path), size};
    if (u64 id{}; shop::ParseTitleId(path, id)) {
        game.info.title_id = id; // for the room= option of its game.cfg
    }
    StartGame(game);
    return true;
}

// the launchers that can start the game, and its details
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
    if (const auto nsz = NszFiles(game); !nsz.empty()) { // NX2 Flow does not read NSZ
        choices.push_back({"Unpack NSZ to NSP"_i18n, [nsz] { UnpackNsz(nsz); }});
    }
    if (!FlowPath(game).empty()) {
        choices.push_back({"NX2 Flow: start this game"_i18n, [=] { StartGame(game); }});
        if (there(FLOW_MENU)) {
            choices.push_back({"Open NX2 Flow"_i18n, [=] { LaunchFlow(game, false); }});
        }
    }
    if (loader && !game.switch1) {
        choices.push_back({"N Launcher: start this game"_i18n, [=] { LaunchNLauncher(nlauncher, game, true); }});
    }
    if (!nlauncher.empty()) {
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
