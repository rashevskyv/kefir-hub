// "Install as mod" (docs/dev/MODS-DESIGN.md, section 6): look into the source, ask which
// variant, game and name, write into a staging folder, then rename it into a mod. A source
// that turns out broken leaves the installed mods as they were.
#include "mod_install.hpp"

#include "mod_install_plan.hpp"
#include "mod_store.hpp"
#include "mod_merge_store.hpp"
#include "mod_loader_store.hpp"
#ifdef __SWITCH2__
#include "ui/menus/nup_games.hpp"
#endif
#include "archive_extract.hpp"
#include "title_folder.hpp"
#include "title_info.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "evman.hpp"
#include "i18n.hpp"
#include "swkbd.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"

#include <algorithm>
#include <map>
#include <memory>
#include <set>

namespace sphaira::mods {
namespace {

namespace text = release::detail;

struct Job {
    fs::FsPath source;
    bool archive{};
    std::string inner; // the folder inside the archive to install from

    std::vector<Variant> variants;
    std::vector<u64> installed;
    Variant variant;
    u64 game{};
    std::string name;
    bool replace{};
    bool update{};   // same name: the files go into the folders the mod already has; nothing is deleted
    bool keep_off{}; // the mod being replaced or updated was off: so is the result
    bool left_off{}; // installed, but it could not be switched on
    bool switched_off{}; // an update turned the mod off to write into it: when it fails, the mod stays off

    size_t files{}, cheats{}, skipped{};
    double wall_seconds{};
    ui::ProgressBox::Stats stats{};
    std::vector<std::string> turned_off;
    std::optional<LoaderMod> loader; // Switch 2: the game loader chosen instead of kaiHEN
};
using JobPtr = std::shared_ptr<Job>;

auto SourceName(const Job& job) -> std::string {
    return text::Basename(job.inner.empty() ? std::string_view{job.source.s} : std::string_view{job.inner});
}

Result ListFolder(ui::ProgressBox* pbox, fs::Fs& fs, const fs::FsPath& path, const std::string& rel, std::vector<std::string>& out) {
    R_TRY(pbox->ShouldExitResult());
    std::vector<FsDirectoryEntry> entries;
    {
        fs::Dir dir;
        R_TRY(fs.OpenDirectory(path, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &dir));
        R_TRY(dir.ReadAll(entries));
    }
    for (const auto& e : entries) {
        const auto child = rel + "/" + e.name;
        if (e.type == FsDirEntryType_Dir) {
            R_TRY(ListFolder(pbox, fs, fs::AppendPath(path, e.name), child, out));
        } else {
            out.push_back(child);
        }
    }
    R_SUCCEED();
}

Result Scan(ui::ProgressBox* pbox, Job& job) {
    fs::FsNativeSd fs;
    std::vector<std::string> files;
    if (job.archive) {
        R_TRY(archive::List(pbox, &fs, job.source, files));
        std::erase_if(files, [&job](const std::string& f) { return !text::IsUnder(text::Normalize(f), job.inner); });
    } else {
        // the folder's own name is part of the path: the user may pick "romfs" itself.
        R_TRY(ListFolder(pbox, fs, job.source, text::Basename(job.source.s), files));
    }
    job.variants = Variants(files);

    return title::ForEachApplicationRecord([&job](std::span<const NsApplicationRecord> records) {
        for (const auto& r : records) {
            job.installed.push_back(r.application_id);
        }
    });
}

// `places`: source entry -> where it goes
Result CopyFiles(ui::ProgressBox* pbox, fs::FsNativeSd& fs, const Job& job, const std::map<std::string, std::string>& places) {
    if (job.archive) {
        // the speed plot of the install view, and the file that is being unpacked under the title
        pbox->SetShowGraph(true).NewTransfer("");
        return archive::ExtractMapped(pbox, &fs, job.source, [&places, pbox](std::string_view entry) -> std::optional<std::string> {
            const auto it = places.find(std::string{entry});
            if (it == places.end()) {
                return std::nullopt;
            }
            pbox->SetTransfer(text::Basename(it->second));
            return it->second;
        }, true);
    }
    const auto parent = text::Parent(job.source.s);
    for (const auto& [from, to] : places) {
        R_TRY(pbox->ShouldExitResult());
        pbox->NewTransfer(text::Basename(from));
        R_TRY(fs.CreateDirectoryRecursivelyWithPath(to));
        R_TRY(pbox->CopyFile(&fs, &fs, parent + "/" + from, to));
    }
    R_SUCCEED();
}

#ifdef __SWITCH2__
// into a game loader's folder: only RomFS files. A staging folder becomes the mod, then the
// loader's selection is told about it.
Result WriteLoaderMod(ui::ProgressBox* pbox, Job& job) {
    fs::FsNativeSd fs;
    auto mod = *job.loader;
    mod.name = job.name;
    R_UNLESS(!IsLoaderLocked(mod), FsError_TargetLocked);
    const auto staging = mod.home + "/" + std::string{STAGING};
    const auto target = mod.home + "/" + SetFolder(mod.loader, mod.name);
    fs.DeleteDirectoryRecursively(staging); // what an interrupted install left behind

    std::map<std::string, std::string> places;
    std::set<std::string> taken;
    for (const auto& w : Resolve(job.variant, job.game)) {
        if (w.kind != Kind::Payload || w.tid != job.game || !w.dest.starts_with("romfs/")) {
            job.skipped++;
            continue;
        }
        // a pack holds romfs/; a set is the RomFS itself
        const auto dest = staging + "/" + (HasPacks(mod.loader) ? w.dest : w.dest.substr(6));
        if (dest.size() + MAX_NAME >= FS_MAX_PATH || !taken.insert(text::Lower(dest)).second) {
            job.skipped++;
            continue;
        }
        places.emplace(w.path, dest);
        job.files++;
    }
    R_UNLESS(!places.empty(), FsError_PathNotFound);
    if (const auto rc = CopyFiles(pbox, fs, job, places); R_FAILED(rc)) {
        fs.DeleteDirectoryRecursively(staging);
        return rc;
    }

    const auto before = LoadLoaderMods(job.game);
    for (const auto& old : before) {
        if (job.replace && old.home == mod.home && Same(old.name, mod.name)) {
            R_TRY(DeleteLoaderMod(old)); // the new copy stays in the staging folder
        }
    }
    R_TRY(fs.CreateDirectoryRecursivelyWithPath(target));
    fs.DeleteDirectory(target); // an empty folder of that name is in no list; only an empty one goes
    R_TRY(fs.RenameDirectory(staging, target));
    if (!job.keep_off) {
        job.left_off = R_FAILED(SetLoaderMod(mod, true));
        // a loader that takes one mod at a time switches the others off
        for (const auto& now : LoadLoaderMods(job.game)) {
            for (const auto& old : before) {
                if (old.on && !now.on && old.home == mod.home && now.home == mod.home && Same(old.name, now.name)) {
                    job.turned_off.push_back(LoaderModLabel(now));
                }
            }
        }
    }
    R_SUCCEED();
}
#endif

// writes the chosen variant and turns it into a mod.
Result WriteMod(ui::ProgressBox* pbox, Job& job) {
#ifdef __SWITCH2__
    if (job.loader) {
        return WriteLoaderMod(pbox, job);
    }
#endif
    fs::FsNativeSd fs;
    const auto writes = Resolve(job.variant, job.game);
    const auto contents = [](u64 tid, std::string_view sub) {
        return std::string{title::GetContentsPath(tid).s} + "/" + std::string{sub};
    };
    const std::string patch_staging = PatchFolderPath(job.game, STAGING).s;

    // an update writes into the mod's own "disabled_" folders: a mod that is on is switched off first (renames
    // only; a mod that does not stack has its parts at the top of the game folder, and only the switch-off moves
    // them back) and on again at the end. A new mod or a replacement is written next to them and renamed in.
    const auto own = FolderName(job.name, false);
    const auto patch_home = job.update ? PatchFolderPath(job.game, job.name).s : patch_staging;

    std::set<u64> titles;
    for (const auto& w : writes) {
        if (w.kind == Kind::Payload) {
            titles.insert(w.tid);
        }
    }
    // file by file with a bar (see mods::Delete): the 17k files an aborted unpack left hung the console (2026-12-15).
    const auto clean = [&]() -> Result {
        std::vector<fs::FsPath> stale;
        for (const auto tid : titles) {
            if (const fs::FsPath path{contents(tid, STAGING).c_str()}; fs.DirExists(path)) {
                stale.push_back(path);
            }
        }
        if (const fs::FsPath path{patch_staging.c_str()}; fs.DirExists(path)) {
            stale.push_back(path);
        }
        return RemoveTrees(pbox, fs, stale);
    };
    for (const auto tid : titles) {
        R_UNLESS(!IsLocked(tid), FsError_TargetLocked); // before anything is touched there
    }
    R_TRY(clean()); // what an interrupted install left behind
    if (job.update) {
        // the merged files of this game are made for the old files of the mod
        R_TRY(mods::merge::Invalidate(fs, title::GetContentsPath(job.game)));
        if (!job.keep_off) {
            R_TRY(SetEnabled(job.game, job.name, false)); // fails before anything is written: nothing changed
            job.switched_off = true;
        }
    }

    std::map<std::string, std::string> places; // source entry -> where it goes
    std::set<std::string> taken;
    std::set<u64> written;
    bool patches{};
    for (const auto& w : writes) {
#ifdef __SWITCH2__ // kaiHEN reads no cheats, and its patch folders belong to the loaders
        if (w.kind != Kind::Payload) {
            job.skipped++;
            continue;
        }
#endif
        std::string dest;
        if (w.kind == Kind::Payload) {
            dest = contents(w.tid, job.update ? own : std::string{STAGING}) + "/" + w.dest;
        } else if (w.kind == Kind::Patch) {
            dest = patch_home + "/" + w.dest; // "<buildid>.ips.off": the mod is off while it is written
        } else {
            dest = contents(job.game, "cheats/" + w.dest);
            if (fs.FileExists(dest)) { // the user's own cheats are not replaced
                job.skipped++;
                continue;
            }
        }
        // room for the longest folder name the files will sit under later (an update already writes under it).
        const std::size_t reserve = job.update && w.kind != Kind::Cheat ? 0 : MAX_NAME + DISABLED_PREFIX.size();
        if (dest.size() + reserve >= FS_MAX_PATH || !taken.insert(text::Lower(dest)).second) {
            job.skipped++;
            continue;
        }
        places.emplace(w.path, dest);
        if (w.kind == Kind::Payload) {
            written.insert(w.tid);
        }
        patches |= w.kind == Kind::Patch;
        (w.kind == Kind::Cheat ? job.cheats : job.files)++;
    }
    R_UNLESS(!written.empty() || patches, FsError_PathNotFound);

    if (const auto rc = CopyFiles(pbox, fs, job, places); R_FAILED(rc)) {
        clean();
        return rc; // an update that fails leaves the mod off: its files may be half old, half new
    }
    if (job.update) {
        // the mod is updated whatever happens now: failing to switch it on again is not a failed update
        job.left_off = job.keep_off;
        if (!job.keep_off) {
            job.left_off = R_FAILED(SetEnabled(job.game, job.name, true, &job.turned_off));
        }
        R_SUCCEED();
    }

    if (job.replace) {
        // the old mod is switched off first: renames only, so a failure here changes nothing.
        // Then a delete that stops halfway never leaves the game with half a mod.
        if (const auto rc = SetEnabled(job.game, job.name, false); R_FAILED(rc)) {
            clean();
            return rc;
        }
        job.stats = pbox->GetStats(); // Delete starts a new transfer counted in files
        pbox->SetShowGraph(false);
        R_TRY(Delete(job.game, job.name, pbox)); // the new copy stays in the staging folder
    }
    for (const auto tid : written) {
        R_TRY(fs.RenameDirectory(contents(tid, STAGING), contents(tid, FolderName(job.name, false))));
    }
    if (patches) {
        R_TRY(fs.RenameDirectory(patch_staging, PatchFolderPath(job.game, job.name)));
    }
    // the mod is installed whatever happens now: failing to switch it on is not a failed install.
    if (!job.keep_off) {
        job.left_off = R_FAILED(SetEnabled(job.game, job.name, true, &job.turned_off));
    }
    R_SUCCEED();
}

void Install(JobPtr job) {
    if (App::HasActiveTransfer() || App::GetProgressActive()) {
        App::Notify("Another transfer is in progress."_i18n);
        return;
    }
    auto box = std::make_unique<ui::ProgressBox>(0, "Installing"_i18n, job->name, [job](auto pbox) -> Result {
        const TimeStamp start;
        const auto rc = WriteMod(pbox, *job);
        job->wall_seconds = start.GetSecondsD();
        if (!job->stats.seconds) job->stats = pbox->GetStats();
        return rc;
    }, [job](Result rc) {
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "Install failed!"_i18n);
            if (job->switched_off) {
                App::Notify("The mod was turned off: it may be half updated."_i18n);
            }
            return;
        }
        auto message = "Mod installed"_i18n + ": " + job->name + "\n" + std::to_string(job->files) + " " + "files"_i18n;
        const auto speed = [](s64 bytes) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%.1f MiB/s", bytes / (1024.0 * 1024.0));
            return std::string{buf};
        };
        message += "\n" + "Time spent"_i18n + ": " + ui::ProgressBox::ShortDuration(job->wall_seconds);
        message += "\n" + "Average speed"_i18n + ": " + speed(job->stats.average);
        message += "\n" + "Max speed"_i18n + ": " + speed(job->stats.max);
        if (job->cheats) {
            message += "\n" + "Cheats added: "_i18n + std::to_string(job->cheats);
        }
        if (job->skipped) {
            message += "\n" + "Skipped: "_i18n + std::to_string(job->skipped);
        }
        for (const auto& other : job->turned_off) {
            message += "\n" + "Turned off: "_i18n + (other.empty() ? "Unnamed mod"_i18n : other);
        }
        message += "\n" + (job->left_off ? "The mod is off. Turn it on in the game's Mods tab."_i18n : "Applies at the next start of the game"_i18n);
        App::Push<ui::OptionBox>(message, "OK"_i18n);
    });
    App::PushTransfer(std::move(box));
}

// the mod of that name already in the target; the value says whether it is off.
auto Existing(const Job& job) -> std::optional<bool> {
#ifdef __SWITCH2__
    if (job.loader) {
        for (const auto& mod : LoadLoaderMods(job.game)) {
            if (mod.home == job.loader->home && Same(mod.name, job.name)) {
                return !mod.on;
            }
        }
        return std::nullopt;
    }
#endif
    for (const auto& mod : Load(job.game)) {
        if (Same(mod.name, job.name)) {
            return mod.state == State::Off;
        }
    }
    return std::nullopt;
}

// the names of the mods already in the game: a new name is chosen next to them
auto TakenNames(u64 game) -> std::vector<std::string> {
    std::vector<std::string> names;
    for (const auto& mod : Load(game)) {
        names.push_back(mod.name);
    }
    return names;
}

auto TargetLocked(const Job& job) -> bool {
#ifdef __SWITCH2__
    if (job.loader) {
        return IsLoaderLocked(*job.loader);
    }
#endif
    return IsLocked(job.game);
}

void AskName(JobPtr job, const std::string& again = {}) {
    if (TargetLocked(*job)) {
        App::Push<ui::OptionBox>(LockedText(), "OK"_i18n);
        return;
    }
    const bool several = job->variants.size() > 1 && !job->variant.root.empty();
    const auto suggested = !again.empty() ? again : DefaultModName(several ? text::Basename(job->variant.root) : SourceName(*job));
    std::string out;
    if (R_FAILED(swkbd::ShowText(out, "Mod name"_i18n.c_str(), suggested.c_str(), 1, MAX_NAME)) || out.empty()) {
        return;
    }
    job->name = SafeName(out);
    job->update = job->replace = job->keep_off = false; // a rename asks again: nothing of the first name stays
    if (const auto off = Existing(*job)) {
        job->keep_off = *off;
        bool can_update = true;
#ifdef __SWITCH2__
        can_update = !job->loader; // a game loader's folder is written whole
#endif
        if (can_update) {
            // Update: the new files go over the old ones, nothing is deleted. Replace: the old mod goes.
            // Rename: the new mod keeps its own folder under another name.
            auto list = std::make_unique<ui::PopupList>("A mod with this name is already installed."_i18n, ui::PopupList::Items{
                "Update: new files over the old ones, nothing is deleted"_i18n,
                "Replace: delete the old mod, then install"_i18n,
                "Rename: install under another name"_i18n,
                "Back"_i18n,
            }, [job, name = job->name](std::optional<s64> op) {
                if (!op || *op < 0 || *op > 2) {
                    return;
                }
                if (*op == 2) {
                    AskName(job, UniqueName(TakenNames(job->game), name));
                    return;
                }
                job->update = *op == 0;
                job->replace = *op == 1;
                Install(job);
            });
            list->SetMenuStyle(true);
            App::Push(std::move(list));
            return;
        }
        job->replace = true;
        App::Push<ui::OptionBox>("A mod with this name is already installed. Replace it?"_i18n,
            "Back"_i18n, "Replace"_i18n, 0, [job](auto op) {
                if (op && *op) {
                    Install(job);
                }
            });
        return;
    }
    Install(job);
}

void PickGame(JobPtr job, std::vector<u64> only) {
    title_folder::PickInstalled(std::move(only), [job](const std::string& hex) {
        job->game = text::ParseHex(hex);
        AskName(job);
    });
}

void ChooseGame(JobPtr job) {
    const auto named = Games(job->variant);
    std::vector<u64> here;
    for (const auto game : named) {
        if (std::ranges::find(job->installed, game) != job->installed.end()) {
            here.push_back(game);
        }
    }
    if (here.size() == 1) {
        job->game = here.front();
        AskName(job);
    } else if (!here.empty() || named.empty()) {
        PickGame(job, here);
    } else {
        App::Push<ui::OptionBox>("This mod is made for another title ID. Choose the game to install it for."_i18n,
            "Back"_i18n, "Choose a game"_i18n, 1, [job](auto op) {
                if (op && *op) {
                    PickGame(job, {});
                }
            });
    }
}

#ifdef __SWITCH2__
void UseLoader(JobPtr job, const std::string& launcher, u64 game) {
    job->game = game;
    for (const auto& home : LoaderHomes(game)) {
        if (launcher == LoaderName(home.loader)) {
            job->loader = home;
            AskName(job);
            return;
        }
    }
    App::Notify("No games found."_i18n);
}

// a loader's games are files on the card, not installed titles
void PickLoaderGame(JobPtr job, const std::string& launcher) {
    if (const auto named = Games(job->variant); named.size() == 1) {
        UseLoader(job, launcher, named.front());
        return;
    }
    auto games = std::make_shared<std::vector<std::pair<u64, std::string>>>();
    App::Push<ui::ProgressBox>(0, "Loading"_i18n, "", [games](auto) -> Result {
        *games = ui::menu::nup_games::Titles();
        R_SUCCEED();
    }, [job, games, launcher](Result) {
        if (games->empty()) {
            App::Push<ui::OptionBox>("No NUP games found"_i18n, "OK"_i18n);
            return;
        }
        ui::PopupList::Items rows;
        for (const auto& [id, name] : *games) {
            char hex[17];
            std::snprintf(hex, sizeof(hex), "%016lX", id);
            rows.push_back(name + "  [" + hex + "]");
        }
        auto list = std::make_unique<ui::PopupList>("Choose a game"_i18n, std::move(rows), [job, games, launcher](std::optional<s64> op) {
            if (op && *op >= 0 && *op < static_cast<s64>(games->size())) {
                UseLoader(job, launcher, (*games)[*op].first);
            }
        });
        list->SetMenuStyle(true);
        App::Push(std::move(list));
    });
}
#endif

// Switch 2 with a game loader on the card: kaiHEN (installed games) or one of the loaders.
void ChooseTarget(JobPtr job) {
#ifdef __SWITCH2__
    std::vector<std::string> loaders;
    for (const auto& home : LoaderHomes(0)) { // only which loaders there are
        if (const std::string name = LoaderName(home.loader); std::ranges::find(loaders, name) == loaders.end()) {
            loaders.push_back(name);
        }
    }
    if (!loaders.empty()) {
        ui::PopupList::Items rows{"kaiHEN: installed game"_i18n};
        for (const auto& name : loaders) {
            rows.push_back(name);
        }
        auto list = std::make_unique<ui::PopupList>("Where to install the mod?"_i18n, std::move(rows),
            [job, loaders](std::optional<s64> op) {
                if (!op || *op < 0 || *op > static_cast<s64>(loaders.size())) {
                    return;
                }
                if (*op == 0) {
                    ChooseGame(job);
                } else {
                    PickLoaderGame(job, loaders[*op - 1]);
                }
            });
        list->SetMenuStyle(true);
        App::Push(std::move(list));
        return;
    }
#endif
    ChooseGame(job);
}

void ChooseVariant(JobPtr job) {
    if (job->variants.empty()) {
        App::Push<ui::OptionBox>("No mod files found here."_i18n, "OK"_i18n);
        return;
    }
    if (job->variants.size() == 1) {
        job->variant = job->variants.front();
        ChooseTarget(job);
        return;
    }
    ui::PopupList::Items rows;
    for (const auto& v : job->variants) {
        rows.push_back(v.root.empty() ? SourceName(*job) : v.root);
    }
    auto list = std::make_unique<ui::PopupList>("This archive holds several mods. Choose one."_i18n, std::move(rows),
        [job](std::optional<s64> op) {
            if (op && *op >= 0 && *op < static_cast<s64>(job->variants.size())) {
                job->variant = job->variants[*op];
                ChooseTarget(job);
            }
        });
    list->SetMenuStyle(true);
    App::Push(std::move(list));
}

} // namespace

void StartInstall(const fs::FsPath& source, bool is_archive, const std::string& inner) {
    auto job = std::make_shared<Job>();
    job->source = source;
    job->archive = is_archive;
    job->inner = text::Normalize(inner);
    App::Push<ui::ProgressBox>(0, "Loading"_i18n, SourceName(*job), [job](auto pbox) -> Result {
        return Scan(pbox, *job);
    }, [job](Result rc) {
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "Install failed!"_i18n);
            return;
        }
        // A single variant and game can reach Install before this scan box clears GetProgressActive().
        evman::push(evman::FunctionalEventData{[job] { ChooseVariant(job); }}, false);
    });
}

} // namespace sphaira::mods
