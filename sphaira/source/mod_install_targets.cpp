// Switch 2 with a game loader or an nx2-relink port on the card: "Where to install the mod?" with a tick per
// place, any number of them at once (docs/dev/MODS-DESIGN.md, section 17). A release packed for the loaders goes
// into their mods/ folder of the game; any other mod becomes a named mod, as in mod_install.cpp.
#ifdef __SWITCH2__
#include "mod_install_job.hpp"

#include "mod_store.hpp"
#include "mod_targets.hpp"
#include "ui/menus/kefir/kefir_sync.hpp"
#include "ui/menus/nup_games.hpp"
#include "title_info.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "swkbd.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/sidebar.hpp"

#include <algorithm>
#include <map>
#include <memory>
#include <set>

namespace sphaira::mods {
namespace {

namespace text = release::detail;

constexpr const char* KAIHEN = "kaiHEN";
constexpr const char* RELINK = "NX2 Relink";

struct Row {
    std::string name; // KAIHEN, RELINK or a loader's name
    bool present{};
    bool on{};
};

struct Choice {
    std::vector<std::string> places; // the ticked rows
    std::string port;                // the nx2-relink folder
    std::vector<std::string> notes;  // the places that were left out, and why
};
using ChoicePtr = std::shared_ptr<Choice>;

struct Target {
    std::string label;
    std::optional<LoaderMod> loader{};
    std::string merge{}; // the mods/ folder the files go straight into; empty: a named mod
};

struct Done {
    Target target;
    Job job;
    Result rc{};
};

auto Ticked(const Choice& choice, std::string_view name) -> bool {
    return std::ranges::find(choice.places, name) != choice.places.end();
}

auto ReadRelinkPorts() -> std::vector<RelinkPort> {
    fs::FsNativeSd fs;
    std::vector<RelinkPort> ports;
    fs::Dir dir;
    std::vector<FsDirectoryEntry> entries;
    const std::string root{RELINK_DIR};
    if (R_FAILED(fs.OpenDirectory(fs::FsPath{root}, FsDirOpenMode_ReadDirs, &dir)) || R_FAILED(dir.ReadAll(entries))) {
        return ports;
    }
    for (const auto& e : entries) {
        if (e.name[0] == '.') {
            continue;
        }
        std::vector<u8> json;
        fs.read_entire_file(fs::FsPath{root + "/" + e.name + "/port.json"}, json);
        ports.push_back({e.name, RelinkPortGame({reinterpret_cast<const char*>(json.data()), json.size()})});
    }
    return ports;
}

// the files of the variant straight into a mods/ folder that the loader or the port reads as the game's RomFS.
::Result Merge(ui::ProgressBox* pbox, Job& job, const Target& target) {
    fs::FsNativeSd fs;
    if (target.loader) { // the default set: it is brought back if it was parked, and chosen
        const auto before = LoadLoaderMods(job.game);
        // as in WriteMod: the files are copied even when the set cannot be switched on (mods/ and mods.off both
        // there, for one), and the summary says it is off
        job.left_off = R_FAILED(SetLoaderMod(*target.loader, true));
        for (const auto& now : LoadLoaderMods(job.game)) {
            for (const auto& old : before) {
                if (old.on && !now.on && old.home == target.loader->home && now.home == old.home && Same(old.name, now.name)) {
                    job.turned_off.push_back(LoaderModLabel(now));
                }
            }
        }
    }
    std::map<std::string, std::string> places; // source entry -> where it goes
    std::set<std::string> taken;
    for (const auto& w : Resolve(job.variant, job.game)) {
        if (w.dest == TRANSLATION_FILE) {
            continue; // here it would be a file of the game
        }
        const bool info = w.dest == OLD_TRANSLATION_FILE;
        if (w.kind != Kind::Payload || w.tid != job.game || (!info && !w.dest.starts_with("romfs/"))) {
            job.skipped++;
            continue;
        }
        const auto dest = target.merge + "/" + (info ? w.dest : w.dest.substr(6));
        if (dest.size() >= FS_MAX_PATH || !taken.insert(text::Lower(dest)).second) {
            job.skipped++;
            continue;
        }
        places.emplace(w.path, dest);
        job.files++;
    }
    R_UNLESS(!places.empty(), FsError_PathNotFound);
    return CopyFiles(pbox, fs, job, places);
}

// a release names its update entries: the ones for the places it went to are added to Updater, Apps. They are
// read from a temporary copy, so a drop file that still waits in DROP_DIR stays as it is.
auto AddUpdates(ui::ProgressBox* pbox, const Job& job, const std::vector<std::string>& homes, const std::string& port) -> bool {
    fs::FsNativeSd fs;
    const std::string temp{"/config/kefir/tmp/mod_sync.json"};
    std::vector<folder_sync::Entry> entries;
    for (const auto& file : job.sync_files) {
        if (R_SUCCEEDED(CopyFiles(pbox, fs, job, {{file, temp}}))) {
            std::ranges::copy(SyncEntriesFor(ui::menu::kefir::SyncRead(temp), homes, port), std::back_inserter(entries));
        }
        fs.DeleteFile(fs::FsPath{temp});
    }
    return !entries.empty() && ui::menu::kefir::SyncAdd(entries);
}

void Run(JobPtr job, std::vector<Target> targets, ChoicePtr choice) {
    if (App::HasActiveTransfer() || App::GetProgressActive()) {
        App::Notify("Another transfer is in progress."_i18n);
        return;
    }
    auto done = std::make_shared<std::vector<Done>>();
    auto synced = std::make_shared<bool>();
    const auto name = job->name.empty() ? text::Basename(job->source.s) : job->name;
    auto box = std::make_unique<ui::ProgressBox>(0, "Installing"_i18n, name, [job, targets, choice, done, synced](auto pbox) -> ::Result {
        std::vector<std::string> homes;
        std::string port;
        for (const auto& target : targets) {
            R_TRY(pbox->ShouldExitResult());
            Done r{target, *job};
            r.job.loader = target.loader;
            if (target.merge.empty()) {
                const auto off = Existing(r.job);
                r.job.replace = off.has_value();
                r.job.keep_off = off.value_or(false);
                r.rc = WriteMod(pbox, r.job);
            } else {
                r.rc = Merge(pbox, r.job, target);
                if (R_SUCCEEDED(r.rc)) {
                    if (target.loader) {
                        homes.push_back(target.loader->home);
                    } else {
                        port = std::string{RELINK_DIR} + "/" + choice->port;
                    }
                }
            }
            done->push_back(std::move(r));
        }
        *synced = (!homes.empty() || !port.empty()) && AddUpdates(pbox, *job, homes, port);
        R_SUCCEED();
    }, [choice, done, synced, name](::Result rc) {
        if (R_FAILED(rc) && done->empty()) {
            App::PushErrorBox(rc, "Install failed!"_i18n);
            return;
        }
        auto message = "Mod installed"_i18n + ": " + name;
        ::Result failed{};
        bool applies{};
        for (const auto& r : *done) {
            message += "\n" + r.target.label + ": ";
            if (R_FAILED(r.rc)) {
                failed = r.rc;
                char code[32];
                std::snprintf(code, sizeof(code), " (0x%X)", r.rc);
                message += "Install failed!"_i18n + code;
                continue;
            }
            message += std::to_string(r.job.files) + " " + "files"_i18n;
            if (r.job.skipped) {
                message += "\n" + "Skipped: "_i18n + std::to_string(r.job.skipped);
            }
            for (const auto& other : r.job.turned_off) {
                message += "\n" + "Turned off: "_i18n + (other.empty() ? "Unnamed mod"_i18n : other);
            }
            if (r.job.left_off) {
                message += "\n" + "The mod is off. Turn it on in the game's Mods tab."_i18n;
            } else {
                applies = true;
            }
        }
        for (const auto& note : choice->notes) {
            message += "\n" + note;
        }
        if (*synced) {
            message += "\n" + "Updates: Updater, Apps"_i18n;
        }
        if (applies) {
            message += "\n" + "Applies at the next start of the game"_i18n;
        }
        if (R_FAILED(failed) && std::ranges::all_of(*done, [](const auto& r) { return R_FAILED(r.rc); })) {
            App::PushErrorBox(failed, message);
            return;
        }
        App::Push<ui::OptionBox>(message, "OK"_i18n);
    });
    App::PushTransfer(std::move(box));
}

// the ticked places of one game. A single named mod keeps the usual name dialog (Update, Replace, Rename).
void Start(JobPtr job, ChoicePtr choice) {
    const bool release = IsLoaderRelease(job->variant);
    std::vector<Target> targets;
    for (const auto& place : choice->places) {
        if (place == KAIHEN) {
            if (std::ranges::find(job->installed, job->game) == job->installed.end()) {
                choice->notes.push_back(std::string{KAIHEN} + ": " + "not installed"_i18n);
            } else {
                targets.push_back({KAIHEN});
            }
        } else if (place == RELINK) {
            targets.push_back({std::string{RELINK} + " (" + choice->port + ")", {}, std::string{RELINK_DIR} + "/" + choice->port + "/mods"});
        } else {
            for (const auto& home : LoaderHomes(job->game)) {
                if (place == LoaderName(home.loader)) {
                    const bool merge = release && !HasPacks(home.loader);
                    targets.push_back({place, home, merge ? home.home + "/mods" : std::string{}});
                    break;
                }
            }
        }
    }
    if (targets.empty()) {
        std::string message = "No games found."_i18n;
        for (const auto& note : choice->notes) {
            message += "\n" + note;
        }
        App::Push<ui::OptionBox>(message, "OK"_i18n);
        return;
    }

    const auto named = std::ranges::count_if(targets, [](const auto& t) { return t.merge.empty(); });
    if (named && choice->places.size() == 1 && choice->notes.empty()) { // a note must reach the summary below
        job->loader = targets[0].loader;
        AskName(job);
        return;
    }
    if (named) {
        std::string out;
        const auto suggested = DefaultModName(text::Basename(job->variant.root.empty() ? std::string_view{job->source.s} : std::string_view{job->variant.root}));
        if (R_FAILED(swkbd::ShowText(out, "Mod name"_i18n.c_str(), suggested.c_str(), 1, MAX_NAME)) || out.empty()) {
            return;
        }
        job->name = SafeName(out);
    }
    for (const auto& t : targets) {
        auto probe = *job;
        probe.loader = t.loader;
        if (t.loader ? IsLoaderLocked(*t.loader) : t.merge.empty() && IsLocked(job->game)) {
            App::Push<ui::OptionBox>(LockedText(), "OK"_i18n);
            return;
        }
        if (t.merge.empty() && Existing(probe)) {
            App::Push<ui::OptionBox>("A mod with this name is already installed. Replace it?"_i18n,
                "Back"_i18n, "Replace"_i18n, 0, [job, targets, choice](auto op) {
                    if (op && *op) {
                        Run(job, targets, choice);
                    }
                });
            return;
        }
    }
    Run(job, targets, choice);
}

// which port of the game; a folder that does not say its game is never taken without asking.
void ChoosePort(JobPtr job, ChoicePtr choice) {
    if (!Ticked(*choice, RELINK)) {
        Start(job, choice);
        return;
    }
    const auto ports = ReadRelinkPorts();
    const auto names = RelinkPortsFor(ports, job->game);
    if (names.empty()) {
        std::erase(choice->places, RELINK);
        choice->notes.push_back(std::string{RELINK} + ": " + "Not found"_i18n);
        Start(job, choice);
        return;
    }
    const bool sure = names.size() == 1 && std::ranges::any_of(ports, [&](const auto& p) { return p.name == names[0] && p.game == job->game; });
    if (sure) {
        choice->port = names[0];
        Start(job, choice);
        return;
    }
    auto list = std::make_unique<ui::PopupList>("Choose the NX2 Relink folder of the game"_i18n, ui::PopupList::Items{names.begin(), names.end()},
        [job, choice, names](std::optional<s64> op) {
            if (op && *op >= 0 && *op < static_cast<s64>(names.size())) {
                choice->port = names[*op];
                Start(job, choice);
            }
        });
    list->SetMenuStyle(true);
    App::Push(std::move(list));
}

// the game of every ticked place: the one the mod names, else one of the games the loaders see.
void ChooseGameFor(JobPtr job, ChoicePtr choice) {
    if (const auto named = Games(job->variant); named.size() == 1) {
        job->game = named.front();
        ChoosePort(job, choice);
        return;
    }
    auto games = std::make_shared<std::vector<std::pair<u64, std::string>>>();
    App::Push<ui::ProgressBox>(0, "Loading"_i18n, "", [games](auto) -> ::Result {
        *games = ui::menu::nup_games::Titles();
        R_SUCCEED();
    }, [job, games, choice](::Result) {
        if (games->empty()) {
            App::Push<ui::OptionBox>("No games found."_i18n, "OK"_i18n);
            return;
        }
        ui::PopupList::Items rows;
        for (const auto& [id, name] : *games) {
            char hex[17];
            std::snprintf(hex, sizeof(hex), "%016lX", id);
            rows.push_back(name + "  [" + hex + "]");
        }
        auto list = std::make_unique<ui::PopupList>("Choose a game"_i18n, std::move(rows), [job, games, choice](std::optional<s64> op) {
            if (op && *op >= 0 && *op < static_cast<s64>(games->size())) {
                job->game = (*games)[*op].first;
                ChoosePort(job, choice);
            }
        });
        list->SetMenuStyle(true);
        App::Push(std::move(list));
    });
}

} // namespace

auto ChooseTargets(JobPtr job) -> bool {
    bool loaders[3]{}; // NX2 Flow, N Launcher, BreRun
    for (const auto& home : LoaderHomes(0)) { // only which loaders there are
        const std::string_view name = LoaderName(home.loader);
        loaders[name == LoaderName(Loader::Flow) ? 0 : name == LoaderName(Loader::NLauncher) ? 1 : 2] = true;
    }
    const bool relink = !ReadRelinkPorts().empty();
    if (!loaders[0] && !loaders[1] && !loaders[2] && !relink) {
        return false;
    }

    auto rows = std::make_shared<std::vector<Row>>(std::vector<Row>{
        {KAIHEN, true},
        {LoaderName(Loader::Flow), loaders[0]},
        {LoaderName(Loader::NLauncher), loaders[1]},
        {RELINK, relink},
    });
    if (loaders[2]) {
        rows->push_back({LoaderName(Loader::BreRun), true});
    }

    auto side = std::make_unique<ui::Sidebar>("Where to install the mod?"_i18n, ui::Sidebar::Side::RIGHT);
    for (size_t i = 0; i < rows->size(); i++) {
        const auto& row = (*rows)[i];
        auto entry = side->Add<ui::SidebarEntryCheckbox>(row.name == KAIHEN ? "kaiHEN: installed game"_i18n : row.name,
            [rows, i] { return (*rows)[i].on; }, [rows, i](bool on) { (*rows)[i].on = on; }, "");
        entry->Depends([present = row.present] { return present; }, "Not found"_i18n);
    }
    side->Add<ui::SidebarEntryCallback>("Install to selected"_i18n, [job, rows, raw = side.get()] {
        auto choice = std::make_shared<Choice>();
        for (const auto& row : *rows) {
            if (row.on) {
                choice->places.push_back(row.name);
            }
        }
        if (choice->places.empty()) {
            App::Notify("Tick at least one place"_i18n);
            return;
        }
        raw->m_pop_after_child = true; // B on the next question returns to these ticks
        if (choice->places == std::vector<std::string>{KAIHEN}) {
            ChooseGame(job); // installed games, with the question when the mod names another one
        } else {
            ChooseGameFor(job, choice);
        }
    }); // no third argument: "" there would be pop_on_click = true, and an empty tick list would close
    App::Push(std::move(side));
    return true;
}

} // namespace sphaira::mods
#endif
