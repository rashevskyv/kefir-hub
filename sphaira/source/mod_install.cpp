// "Install as mod" (docs/dev/MODS-DESIGN.md, section 6): look into the source, ask which
// variant, game and name, write into a staging folder, then rename it into a mod. A source
// that turns out broken leaves the installed mods as they were.
#include "mod_install.hpp"

#include "mod_install_plan.hpp"
#include "mod_store.hpp"
#include "archive_extract.hpp"
#include "title_folder.hpp"
#include "title_info.hpp"
#include "app.hpp"
#include "defines.hpp"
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
    bool keep_off{}; // the mod being replaced was off: so is its replacement
    bool left_off{}; // installed, but it could not be switched on

    size_t files{}, cheats{}, skipped{};
    std::vector<std::string> turned_off;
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

// writes the chosen variant and turns it into a mod.
Result WriteMod(ui::ProgressBox* pbox, Job& job) {
    fs::FsNativeSd fs;
    const auto writes = Resolve(job.variant, job.game);
    const auto contents = [](u64 tid, std::string_view sub) {
        return std::string{title::GetContentsPath(tid).s} + "/" + std::string{sub};
    };
    const std::string patch_staging = PatchFolderPath(job.game, STAGING).s;

    std::set<u64> titles;
    for (const auto& w : writes) {
        if (w.kind == Kind::Payload) {
            titles.insert(w.tid);
        }
    }
    const auto clean = [&] {
        for (const auto tid : titles) {
            fs.DeleteDirectoryRecursively(contents(tid, STAGING));
        }
        fs.DeleteDirectoryRecursively(patch_staging);
    };
    for (const auto tid : titles) {
        R_UNLESS(!IsLocked(tid), FsError_TargetLocked); // before anything is touched there
    }
    clean(); // what an interrupted install left behind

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
            dest = contents(w.tid, STAGING) + "/" + w.dest;
        } else if (w.kind == Kind::Patch) {
            dest = patch_staging + "/" + w.dest;
        } else {
            dest = contents(job.game, "cheats/" + w.dest);
            if (fs.FileExists(dest)) { // the user's own cheats are not replaced
                job.skipped++;
                continue;
            }
        }
        // room for the longest folder name the files will sit under later.
        if (dest.size() + MAX_NAME + DISABLED_PREFIX.size() >= FS_MAX_PATH || !taken.insert(text::Lower(dest)).second) {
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

    const auto copy = [&]() -> Result {
        if (job.archive) {
            return archive::ExtractMapped(pbox, &fs, job.source, [&places](std::string_view entry) -> std::optional<std::string> {
                const auto it = places.find(std::string{entry});
                return it == places.end() ? std::nullopt : std::optional{it->second};
            });
        }
        const auto parent = text::Parent(job.source.s);
        for (const auto& [from, to] : places) {
            R_TRY(pbox->ShouldExitResult());
            pbox->NewTransfer(text::Basename(from));
            R_TRY(fs.CreateDirectoryRecursivelyWithPath(to));
            R_TRY(pbox->CopyFile(&fs, &fs, parent + "/" + from, to));
        }
        R_SUCCEED();
    };
    if (const auto rc = copy(); R_FAILED(rc)) {
        clean();
        return rc;
    }

    if (job.replace) {
        // the old mod is switched off first: renames only, so a failure here changes nothing.
        // Then a delete that stops halfway never leaves the game with half a mod.
        if (const auto rc = SetEnabled(job.game, job.name, false); R_FAILED(rc)) {
            clean();
            return rc;
        }
        R_TRY(Delete(job.game, job.name)); // the new copy stays in the staging folder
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
    App::Push<ui::ProgressBox>(0, "Installing"_i18n, job->name, [job](auto pbox) -> Result {
        return WriteMod(pbox, *job);
    }, [job](Result rc) {
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "Install failed!"_i18n);
            return;
        }
        auto message = "Mod installed"_i18n + ": " + job->name + "\n" + std::to_string(job->files) + " " + "files"_i18n;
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
}

void AskName(JobPtr job) {
    if (IsLocked(job->game)) {
        App::Push<ui::OptionBox>(LockedText(), "OK"_i18n);
        return;
    }
    const bool several = job->variants.size() > 1 && !job->variant.root.empty();
    const auto suggested = DefaultModName(several ? text::Basename(job->variant.root) : SourceName(*job));
    std::string out;
    if (R_FAILED(swkbd::ShowText(out, "Mod name"_i18n.c_str(), suggested.c_str(), 1, MAX_NAME)) || out.empty()) {
        return;
    }
    job->name = SafeName(out);
    for (const auto& mod : Load(job->game)) {
        if (Same(mod.name, job->name)) {
            job->replace = true;
            job->keep_off = mod.state == State::Off;
            App::Push<ui::OptionBox>("A mod with this name is already installed. Replace it?"_i18n,
                "Back"_i18n, "Replace"_i18n, 0, [job](auto op) {
                    if (op && *op) {
                        Install(job);
                    }
                });
            return;
        }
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

void ChooseVariant(JobPtr job) {
    if (job->variants.empty()) {
        App::Push<ui::OptionBox>("No mod files found here."_i18n, "OK"_i18n);
        return;
    }
    if (job->variants.size() == 1) {
        job->variant = job->variants.front();
        ChooseGame(job);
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
                ChooseGame(job);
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
            App::PushErrorBox(rc, "Failed"_i18n);
            return;
        }
        ChooseVariant(job);
    });
}

} // namespace sphaira::mods
