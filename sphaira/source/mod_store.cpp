#include "mod_store.hpp"
#include "forced_language.hpp"

#include "games_transfer_plan.hpp"
#include "mod_build_info.hpp"
#include "mod_install_plan.hpp"
#include "mod_merge_store.hpp"
#include "mod_staged.hpp"
#include "mod_translation.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "title_info.hpp"
#include "ui/menus/filebrowser_delete_tree.hpp"
#include "ui/progress_box.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace sphaira::mods {
namespace {

struct TitleFolder {
    fs::FsPath path;
    Title title;
};

struct PatchFolder {
    fs::FsPath path;
    std::string name;
    std::vector<std::string> files;
};

struct Card {
    std::vector<TitleFolder> titles; // the game's first
    std::vector<PatchFolder> patches;
};

auto List(fs::Fs& fs, const fs::FsPath& path) -> std::vector<FsDirectoryEntry> {
    std::vector<FsDirectoryEntry> out;
    fs::Dir dir;
    if (R_SUCCEEDED(fs.OpenDirectory(path, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &dir))) {
        dir.ReadAll(out);
    }
    return out;
}

auto IsPartEntry(const FsDirectoryEntry& e) -> bool {
    return mods::IsPartEntry(e.name, e.type == FsDirEntryType_Dir);
}

// a translation's passport, when `e` is one. The file with the new name wins over one with the old name.
void TakePassport(fs::Fs& fs, const fs::FsPath& dir, const FsDirectoryEntry& e, Passport& out, std::string* file = nullptr) {
    const auto name = TranslationFileName(e.name);
    if (name.empty() || e.type != FsDirEntryType_File || e.file_size > static_cast<s64>(MAX_TRANSLATION_FILE) ||
        (out && name != TRANSLATION_FILE)) {
        return;
    }
    std::vector<u8> data;
    if (R_SUCCEEDED(fs.read_entire_file(fs::AppendPath(dir, e.name), data))) {
        if (auto read = ReadPassport({reinterpret_cast<const char*>(data.data()), data.size()})) {
            out = std::move(read);
            if (file) *file = e.name;
        }
    }
}

auto ReadFolder(fs::Fs& fs, const fs::FsPath& root, bool stack) -> Title {
    Title out;
    out.stack = stack;
    for (const auto& e : List(fs, root)) {
        TakePassport(fs, root, e, out.top_passport, &out.top_passport_file);
        if (IsPartEntry(e)) {
            out.top.emplace_back(e.name);
        } else if (e.type == FsDirEntryType_Dir) {
            if (auto folder = ParseFolderName(e.name)) {
                if (Same(folder->name, merge::MERGED_NAME) && merge::IsOurs(fs, root, folder->enabled)) {
                    continue; // made by Kefir Hub from the mods: not a mod
                }
                for (const auto& inner : List(fs, fs::AppendPath(root, e.name))) {
                    if (IsPartEntry(inner)) {
                        folder->parts.emplace_back(inner.name);
                    } else {
                        TakePassport(fs, fs::AppendPath(root, e.name), inner, folder->passport);
                    }
                }
                out.folders.push_back(std::move(*folder));
            }
        }
    }
    return out;
}

// "<id> <name>" -> name, for this game's patch folders; empty for any other folder.
auto PatchModName(u64 app_id, const char* dir) -> std::string {
    char prefix[18];
    std::snprintf(prefix, sizeof(prefix), "%016lX ", app_id);
    return strncasecmp(dir, prefix, 17) ? std::string{} : std::string{dir + 17};
}

auto Scan(fs::Fs& fs, u64 app_id) -> Card {
    Card card;
    const auto game_path = title::GetContentsPath(app_id);
    card.titles.push_back({game_path, ReadFolder(fs, game_path, CanStack())});

    const auto contents = release::detail::Parent(game_path.s);
    for (const auto& e : List(fs, contents)) {
        if (e.type != FsDirEntryType_Dir || !release::detail::IsHex16(e.name)) {
            continue;
        }
        const auto id = release::detail::ParseHex(e.name);
        if (id != app_id && GameOf(id) == app_id) {
            const auto path = fs::AppendPath(contents, e.name);
            card.titles.push_back({path, ReadFolder(fs, path, false)}); // ponytail: one mod per DLC folder, the layout every loader reads
        }
    }

#ifndef __SWITCH2__ // mod patches are Atmosphère's; kaiHEN's patch folders belong to the loaders
    for (const auto& e : List(fs, PATCHES_ROOT)) {
        if (e.type != FsDirEntryType_Dir) {
            continue;
        }
        PatchFolder patch{fs::AppendPath(PATCHES_ROOT, e.name), PatchModName(app_id, e.name), {}};
        if (patch.name.empty() || Same(patch.name, STAGING)) {
            continue;
        }
        for (const auto& file : List(fs, patch.path)) {
            if (file.type == FsDirEntryType_File) {
                patch.files.emplace_back(file.name);
            }
        }
        if (PatchState(patch.files)) {
            card.patches.push_back(std::move(patch));
        }
    }
#endif
    return card;
}

#ifdef __SWITCH2__
auto Names(fs::Fs& fs, const fs::FsPath& path) -> std::vector<std::string> {
    std::vector<std::string> out;
    for (const auto& e : List(fs, path)) {
        out.emplace_back(e.name);
    }
    return out;
}
#endif

auto Locked(fs::Fs& fs, const fs::FsPath& folder, u64 id) -> bool {
#ifdef __SWITCH2__
    if (fs.FileExists(LOADER_RETURNING) || fs.DirExists(LOADER_RETURNING)) {
        return true;
    }
    for (const auto* journal : LOADER_JOURNALS) {
        if (!fs.FileExists(journal)) {
            continue;
        }
        std::vector<u8> data;
        if (R_FAILED(fs.read_entire_file(journal, data))) {
            return true;
        }
        const auto named = JournalFolder({reinterpret_cast<const char*>(data.data()), data.size()});
        if (!named || *named == id) {
            return true;
        }
    }
    return LooksStaged(Names(fs, folder), Names(fs, fs::AppendPath(folder, "exefs")));
#else
    return false;
#endif
}

// the game's folder or one of its DLC's is a loader's.
auto Locked(fs::Fs& fs, const Card& card) -> bool {
    return std::any_of(card.titles.begin(), card.titles.end(), [&fs](const TitleFolder& t) {
        const auto name = release::detail::Basename(t.path.s);
        return Locked(fs, t.path, release::detail::ParseHex(name));
    });
}

// stops at the first error: every step is one rename, so what is done stays consistent
// and the mod shows as interrupted.
Result Run(fs::Fs& fs, const fs::FsPath& root, const std::vector<Step>& steps) {
    for (const auto& step : steps) {
        const auto to = fs::AppendPath(root, step.to);
        if (step.make_dir) {
            R_TRY(fs.CreateDirectory(to));
            continue;
        }
        const auto from = fs::AppendPath(root, step.from);
        // "locked" for a moment: the scan of the translations can have a file of the mod open
        R_TRY(fs_diag::RetryLocked([&] { return fs.DirExists(from) ? fs.RenameDirectory(from, to) : fs.RenameFile(from, to); }));
    }
    R_SUCCEED();
}

using Work = std::vector<std::pair<fs::FsPath, std::vector<Step>>>;

Result RunAll(fs::Fs& fs, const Work& work) {
    for (const auto& [root, steps] : work) {
        R_TRY(Run(fs, root, steps));
    }
    R_SUCCEED();
}

auto Mods(const Card& card) -> std::vector<Mod> {
    struct Found {
        Mod mod;
        std::vector<State> states;
    };
    std::vector<Found> found;
    const auto add = [&found](const std::string& name, State state) -> Mod& {
        auto it = std::find_if(found.begin(), found.end(), [&](auto& f) { return Same(f.mod.name, name); });
        if (it == found.end()) {
            it = found.insert(found.end(), Found{{name}, {}});
        }
        it->states.push_back(state);
        return it->mod;
    };
    for (const auto& t : card.titles) {
        for (const auto& m : ReadTitle(t.title)) {
            auto& mod = add(m.name, m.state);
            mod.stacks = m.stacks && (mod.stacks || !mod.layered); // in every folder it has
            mod.layered = true;
            if (!mod.passport) { // the game's folder is first and wins
                mod.passport = m.passport;
            }
        }
    }
    for (const auto& p : card.patches) {
        add(p.name, *PatchState(p.files)).patch = true;
    }

    std::vector<Mod> out;
    for (auto& f : found) {
        f.mod.state = Combine(f.states);
        out.push_back(std::move(f.mod));
    }
    std::sort(out.begin(), out.end(), [](const Mod& a, const Mod& b) {
        if (a.name.empty() != b.name.empty()) {
            return b.name.empty();
        }
        return release::detail::Lower(a.name) < release::detail::Lower(b.name);
    });
    return out;
}

// the unnamed mod gets one name in every folder it is in, before it can be switched off.
Result NameUnnamed(fs::Fs& fs, const Card& card, std::string& out) {
    std::vector<std::string> taken;
    std::string title = "Mod";
    for (const auto& m : Mods(card)) {
        taken.push_back(m.name);
        if (m.name.empty() && !m.passport.name.empty()) {
            title = m.passport.name;
        }
    }
    out = UniqueName(taken, title);
    for (const auto& t : card.titles) {
        if (HasUnnamed(t.title)) {
            const auto plan = PlanRename(t.title, "", out);
            R_UNLESS(plan, FsError_PathAlreadyExists);
            R_TRY(Run(fs, t.path, *plan));
        }
    }
    R_SUCCEED();
}

auto FilesFor(fs::Fs& fs, const fs::FsPath& path, const ModuleId& id) -> std::vector<std::string> {
    std::vector<std::string> out;
    for (const auto& e : List(fs, path)) {
        if (e.type == FsDirEntryType_File && IsPatchFor(e.name, id)) {
            out.emplace_back(e.name);
        }
    }
    return out;
}

} // namespace

auto HasLoosePatchFolders() -> bool {
    fs::FsNativeSd fs;
    const auto entries = List(fs, PATCHES_ROOT);
    return std::any_of(entries.begin(), entries.end(), [](const FsDirectoryEntry& e) {
        return e.type == FsDirEntryType_Dir && IsLoosePatchFolder(e.name);
    });
}

auto LoadLoosePatches(const ModuleId& id) -> std::vector<Mod> {
    std::vector<Mod> out;
    if (id == ModuleId{}) {
        return out; // the build id could not be read
    }
    fs::FsNativeSd fs;
    for (const auto& e : List(fs, PATCHES_ROOT)) {
        if (e.type != FsDirEntryType_Dir || !IsLoosePatchFolder(e.name)) {
            continue;
        }
        if (const auto state = PatchState(FilesFor(fs, fs::AppendPath(PATCHES_ROOT, e.name), id))) {
            out.push_back({.name = e.name, .state = *state, .patch = true, .loose = true});
        }
    }
    std::sort(out.begin(), out.end(), [](const Mod& a, const Mod& b) {
        return release::detail::Lower(a.name) < release::detail::Lower(b.name);
    });
    return out;
}

Result SetLoosePatchEnabled(const std::string& folder, const ModuleId& id, bool enable) {
    fs::FsNativeSd fs;
    const auto path = fs::AppendPath(PATCHES_ROOT, folder);
    const auto plan = PlanPatches(FilesFor(fs, path, id), enable);
    R_UNLESS(plan, FsError_PathAlreadyExists);
    return Run(fs, path, *plan);
}

auto PatchFolderPath(u64 app_id, std::string_view name) -> fs::FsPath {
    fs::FsPath path;
    std::snprintf(path, sizeof(path), "%s/%016lX %.*s", PATCHES_ROOT, app_id, static_cast<int>(name.size()), name.data());
    return path;
}

auto IsLocked(u64 app_id) -> bool {
#ifdef __SWITCH2__
    fs::FsNativeSd fs;
    return Locked(fs, Scan(fs, app_id)); // the game's folder or a DLC's
#else
    return false;
#endif
}

auto LockedText() -> std::string {
    return "A game loader is using this game's mods folder. Open the loader so it puts the files back."_i18n;
}

auto CanStack() -> bool {
#ifdef __SWITCH2__
    return false;
#else
    // the values Kefir started with: its fs.mitm reads the same ones, and they change only
    // with a reboot.
    static const bool can = [] {
        if (R_FAILED(setsysInitialize())) {
            return false;
        }
        const auto on = [](const char* key) {
            u8 value{};
            u64 size{};
            return R_SUCCEEDED(setsysGetSettingsItemValue("atmosphere", key, &value, sizeof(value), &size)) && size == 1 && value == 1;
        };
        const bool out = on(LOW_MEMORY_KEY) && on(STACK_KEY);
        setsysExit();
        return out;
    }();
    return can;
#endif
}

auto Load(u64 app_id) -> std::vector<Mod> {
    fs::FsNativeSd fs;
    const auto card = Scan(fs, app_id);
    return Locked(fs, card) ? std::vector<Mod>{} : Mods(card);
}

auto StackedRoots(u64 app_id) -> std::vector<std::string> {
    fs::FsNativeSd fs;
    const auto card = Scan(fs, app_id);
    return Locked(fs, card) ? std::vector<std::string>{} : merge::Roots(card.titles[0].title);
}

auto Roots(u64 app_id, const std::string& name) -> std::vector<ModRoot> {
    fs::FsNativeSd fs;
    const auto card = Scan(fs, app_id);
    std::vector<ModRoot> out;
    if (Locked(fs, card)) {
        return out;
    }
    for (const auto& t : card.titles) {
        if (!(name.empty() ? HasUnnamed(t.title) : Occupies(t.title, name))) {
            continue;
        }
        const auto targets = DeleteTargets(t.title, name); // the mod's folders and its parts at the top
        if (!targets) {
            continue;
        }
        const auto tid = release::detail::ParseHex(release::detail::Basename(t.path.s));
        for (const auto& target : *targets) {
            const bool folder = ParseFolderName(target).has_value();
            out.push_back({fs::AppendPath(t.path, target), folder ? std::string{} : target, tid, folder});
        }
    }
    for (const auto& p : card.patches) {
        if (Same(p.name, name)) {
            const auto dir = release::detail::Basename(p.path.s);
            for (const auto& file : p.files) {
                out.push_back({fs::AppendPath(p.path, file.c_str()), games_transfer::PatchRel(dir, file), 0, false});
            }
        }
    }
    return out;
}

auto CountCheatFiles(u64 app_id) -> size_t {
    fs::FsNativeSd fs;
    const auto files = List(fs, fs::AppendPath(title::GetContentsPath(app_id), "cheats"));
    return std::count_if(files.begin(), files.end(), [](const FsDirectoryEntry& e) {
        const auto len = std::strlen(e.name);
        return e.type == FsDirEntryType_File && len > 4 && !strcasecmp(e.name + len - 4, ".txt") && strcasecmp(e.name, "toggles.txt");
    });
}

auto WouldTurnOff(u64 app_id, const std::string& name) -> std::vector<std::string> {
    fs::FsNativeSd fs;
    std::vector<std::string> out;
    for (const auto& t : Scan(fs, app_id).titles) {
        if (Occupies(t.title, name)) {
            for (const auto& other : Displaced(t.title, name)) {
                if (std::none_of(out.begin(), out.end(), [&](auto& o) { return Same(o, other); })) {
                    out.push_back(other);
                }
            }
        }
    }
    return out;
}

Result SetEnabled(u64 app_id, const std::string& name, bool enable, std::vector<std::string>* turned_off) {
    fs::FsNativeSd fs;
    auto card = Scan(fs, app_id);
    R_UNLESS(!Locked(fs, card), FsError_TargetLocked);
    R_TRY(merge::Invalidate(fs, card.titles[0].path)); // made for the mods that were on until now
    if (name.empty()) {
        if (enable) {
            R_SUCCEED(); // it is on by definition
        }
        std::string fresh;
        R_TRY(NameUnnamed(fs, card, fresh));
        return SetEnabled(app_id, fresh, false, turned_off);
    }

    if (enable) {
        std::vector<std::string> others;
        for (const auto& t : card.titles) {
            if (!Occupies(t.title, name)) {
                continue;
            }
            const auto here = ReadTitle(t.title);
            // a mod that cannot be switched on must not switch the others off.
            R_UNLESS(std::count_if(here.begin(), here.end(), [&](auto& m) { return Same(m.name, name); }) == 1 &&
                std::none_of(here.begin(), here.end(), [&](auto& m) { return Same(m.name, name) && m.state == State::Blocked; }),
                FsError_PathAlreadyExists);
            for (const auto& other : Displaced(t.title, name)) {
                if (std::none_of(others.begin(), others.end(), [&](auto& o) { return Same(o, other); })) {
                    others.push_back(other);
                }
            }
        }
        for (const auto& other : others) {
            R_TRY(SetEnabled(app_id, other, false));
            if (turned_off) {
                turned_off->push_back(other);
            }
        }
        card = Scan(fs, app_id);
    }

    // every plan is made before the first rename, so a mod that cannot be switched is left whole.
    Work work;
    for (const auto& t : card.titles) {
        if (Occupies(t.title, name)) {
            const auto plan = enable ? PlanEnable(t.title, name) : PlanDisable(t.title, name);
            R_UNLESS(plan, FsError_PathAlreadyExists);
            work.emplace_back(t.path, *plan);
        }
    }
    for (const auto& p : card.patches) {
        if (Same(p.name, name)) {
            const auto plan = PlanPatches(p.files, enable);
            R_UNLESS(plan, FsError_PathAlreadyExists);
            work.emplace_back(p.path, *plan);
        }
    }
    R_TRY(RunAll(fs, work));
    if (enable) { // a translation names the language of the game it replaces
        for (const auto& m : Load(app_id)) {
            if (Same(m.name, name) && forced_language::IndexOf(m.passport.language) >= 0) {
                forced_language::Set(app_id, m.passport.language);
            }
        }
    }
    R_SUCCEED();
}

Result Rename(u64 app_id, const std::string& name, const std::string& new_name) {
    fs::FsNativeSd fs;
    const auto card = Scan(fs, app_id);
    R_UNLESS(!Locked(fs, card), FsError_TargetLocked);
    const auto to = SafeName(new_name);
    if (Same(name, to)) {
        R_SUCCEED();
    }
    R_TRY(merge::Invalidate(fs, card.titles[0].path)); // a new name is a new place in the loader's order
    for (const auto& m : Mods(card)) {
        R_UNLESS(!Same(m.name, to), FsError_PathAlreadyExists);
    }
    // also a patch folder with no patches in it: it would stop the rename halfway.
    R_UNLESS(!fs.DirExists(PatchFolderPath(app_id, to)), FsError_PathAlreadyExists);

    Work work;
    for (const auto& t : card.titles) {
        if (name.empty() ? HasUnnamed(t.title) : Occupies(t.title, name)) {
            const auto plan = PlanRename(t.title, name, to);
            R_UNLESS(plan, FsError_PathAlreadyExists);
            work.emplace_back(t.path, *plan);
        }
    }
    R_TRY(RunAll(fs, work));
    for (const auto& p : card.patches) {
        if (Same(p.name, name)) {
            R_TRY(fs.RenameDirectory(p.path, PatchFolderPath(app_id, to)));
        }
    }
    R_SUCCEED();
}

Result RemoveTrees(ui::ProgressBox* pbox, fs::Fs& fs, const std::vector<fs::FsPath>& paths) {
    if (!pbox) {
        for (const auto& path : paths) {
            R_TRY(fs.DirExists(path) ? fs.DeleteDirectoryRecursively(path) : fs.DeleteFile(path));
        }
        R_SUCCEED();
    }
    namespace tree = ui::menu::filebrowser::delete_tree;
    s64 total{}, done{};
    for (const auto& path : paths) {
        total++;
        if (fs.DirExists(path)) {
            R_TRY(tree::Count(pbox, &fs, path, total));
        }
    }
    pbox->NewTransfer("Deleting..."_i18n).SetHideSpeed(true); // the bar counts files, not bytes
    pbox->UpdateTransfer(0, total);
    fs::FsPath failed; // the caller's error box names the mod, not the file
    for (const auto& path : paths) {
        if (fs.DirExists(path)) {
            R_TRY(tree::Delete(pbox, &fs, path, done, total, failed));
        } else {
            R_TRY(pbox->ShouldExitResult());
            R_TRY(fs.DeleteFile(path));
            pbox->UpdateTransfer(++done, total);
        }
    }
    R_SUCCEED();
}

Result Delete(u64 app_id, const std::string& name, ui::ProgressBox* pbox) {
    fs::FsNativeSd fs;
    const auto card = Scan(fs, app_id);
    R_UNLESS(!Locked(fs, card), FsError_TargetLocked);
    R_TRY(merge::Invalidate(fs, card.titles[0].path));
    std::vector<fs::FsPath> paths;
    for (const auto& t : card.titles) {
        if (name.empty() ? HasUnnamed(t.title) : Occupies(t.title, name)) {
            const auto targets = DeleteTargets(t.title, name);
            R_UNLESS(targets, FsError_PathAlreadyExists);
            for (const auto& target : *targets) {
                paths.push_back(fs::AppendPath(t.path, target));
            }
        }
    }
    for (const auto& p : card.patches) {
        if (Same(p.name, name)) {
            paths.push_back(p.path);
        }
    }
    return RemoveTrees(pbox, fs, paths);
}

Result DeletePatchFolders(u64 app_id) {
#ifdef __SWITCH2__ // no mod of Kefir Hub has a patch folder on kaiHEN
    R_SUCCEED();
#endif
    fs::FsNativeSd fs;
    for (const auto& e : List(fs, PATCHES_ROOT)) {
        if (e.type == FsDirEntryType_Dir && !PatchModName(app_id, e.name).empty()) {
            R_TRY(fs.DeleteDirectoryRecursively(fs::AppendPath(PATCHES_ROOT, e.name)));
        }
    }
    R_SUCCEED();
}

} // namespace sphaira::mods
