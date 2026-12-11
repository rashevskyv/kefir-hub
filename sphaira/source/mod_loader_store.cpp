#include "mod_loader_store.hpp"

#include "mod_staged.hpp"
#include "nup_launch.hpp"
#include "defines.hpp"
#include "log.hpp"

#include <algorithm>
#include <cstdio>

namespace sphaira::mods {
namespace {

// mods/ switched off: the loaders take it whenever nothing else is chosen, so it moves aside.
constexpr const char* PARKED = "/mods.off";

auto List(fs::Fs& fs, const std::string& path) -> std::vector<FsDirectoryEntry> {
    std::vector<FsDirectoryEntry> out;
    fs::Dir dir;
    if (R_SUCCEEDED(fs.OpenDirectory(fs::FsPath{path}, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &dir))) {
        dir.ReadAll(out);
    }
    return out;
}

auto IsBreRun(Loader l) -> bool {
    return l == Loader::BreRun || l == Loader::BreRunPacks;
}

// the mod is the mods/ folder itself, in a loader that also knows other sets
auto IsWholeFolder(const LoaderMod& m) -> bool {
    return !HasPacks(m.loader) && m.name.empty();
}

auto ReadSelection(fs::Fs& fs, const LoaderMod& m) -> std::string {
    const auto path = m.home + "/" + SelectionFile(m.loader);
    std::vector<u8> data;
    if (R_FAILED(fs.read_entire_file(fs::FsPath{path}, data)) && IsBreRun(m.loader)) {
        fs.read_entire_file(fs::FsPath{path + ".previous"}, data); // BreRun falls back to it
    }
    return {data.begin(), data.end()};
}

Result WriteSelection(fs::Fs& fs, const LoaderMod& m, const std::string& text) {
    const fs::FsPath path{m.home + "/" + SelectionFile(m.loader)};
    const fs::FsPath tmp{std::string{path.s} + ".hubtmp"};
    fs.CreateDirectoryRecursivelyWithPath(path);
    fs.DeleteFile(tmp);
    R_TRY(fs.write_entire_file(tmp, {text.begin(), text.end()}));
    fs.DeleteFile(path);
    return fs.RenameFile(tmp, path);
}

auto Names(fs::Fs& fs, const LoaderMod& home) -> std::vector<std::string> {
    std::vector<std::string> out;
    if (HasPacks(home.loader)) {
        bool loose{};
        for (const auto& e : List(fs, home.home + "/mods")) {
            if (e.name[0] == '.') {
                continue;
            }
            if (e.type == FsDirEntryType_Dir && !Same(e.name, "romfs") && !Same(e.name, "exefs")) {
                if (!List(fs, home.home + "/mods/" + e.name).empty()) {
                    out.emplace_back(e.name);
                }
            } else {
                loose = true;
            }
        }
        if (loose && home.loader == Loader::NLauncherSw1) {
            out.emplace_back(".");
        }
        return out;
    }
    if (!List(fs, home.home + "/mods").empty() || !List(fs, home.home + PARKED).empty()) {
        out.emplace_back();
    }
    for (const auto& e : List(fs, home.home + "/modsets")) {
        if (e.type == FsDirEntryType_Dir && e.name[0] != '.') {
            out.emplace_back(e.name);
        }
    }
    return out;
}

} // namespace

// a journal says which game's files a loader has out: its folders are left alone until they are
// back. BreRun names the game in different lines (home, slot, romfs_source), so any mention counts.
auto IsLoaderLocked(const LoaderMod& mod) -> bool {
    fs::FsNativeSd sd;
    if (IsBreRun(mod.loader) && (sd.FileExists(LOADER_RETURNING) || sd.DirExists(LOADER_RETURNING))) {
        return true;
    }
    // the title id from the folder's name: <id>, nup-<id> or nsz-<id>-layeredfs
    const auto key = nup_launch::FolderKey(mod.home);
    auto id = key.substr(key.rfind('/') + 1);
    if (id.starts_with("nup-") || id.starts_with("nsz-")) {
        id.erase(0, 4);
    }
    id.resize(std::min<size_t>(id.size(), 16));
    for (const auto* journal : LOADER_JOURNALS) {
        std::vector<u8> data;
        if (R_SUCCEEDED(sd.read_entire_file(journal, data)) &&
            nup_launch::FolderKey({reinterpret_cast<const char*>(data.data()), data.size()}).find(id) != std::string::npos) {
            return true;
        }
    }
    return false;
}

auto LoaderHomes(u64 tid) -> std::vector<LoaderMod> {
    fs::FsNativeSd sd;
    const bool switch1 = (tid >> 56) == 0x01;
    char upper[17], lower[17];
    std::snprintf(upper, sizeof(upper), "%016lX", tid);
    std::snprintf(lower, sizeof(lower), "%016lx", tid);

    std::vector<LoaderMod> out;
    for (const std::string nro : nup_launch::BRERUN_PATHS) {
        const auto root = nro.substr(0, nro.find_last_of('/'));
        // BreRun keeps its data beside the NRO that runs; /switch/nx2-brerun may hold only games
        if (!sd.FileExists(fs::FsPath{nro})) {
            continue;
        }
        // 0.9.5 moved to contents/<ID>. Use the layout that is there and never create the other.
        const auto packs = root + "/contents/" + upper;
        const auto sets = root + (switch1 ? std::string{"/nsz-"} + upper + "-layeredfs" : std::string{"/nup-"} + upper);
        bool old_layout = sd.DirExists(sets);
        if (!old_layout && !sd.DirExists(packs) && !sd.DirExists(root + "/contents")) {
            old_layout = std::ranges::any_of(List(sd, root), [](const auto& e) {
                const std::string_view name{e.name};
                return e.type == FsDirEntryType_Dir && (name.starts_with("nup-") || name.starts_with("nsz-"));
            });
        }
        if (old_layout && !sd.DirExists(packs)) {
            out.push_back({Loader::BreRun, sets});
        } else {
            out.push_back({Loader::BreRunPacks, packs});
        }
    }
    if (sd.DirExists("/switch/n-launcher")) {
        out.push_back({switch1 ? Loader::NLauncherSw1 : Loader::NLauncher, std::string{"/switch/n-launcher/"} + lower});
    }
    // /nx2-flow alone is not NX2 Flow: all three loaders keep their journal there
    const auto flow = std::string{"/nx2-flow/"} + lower;
    if (sd.FileExists("/nx2-flow/menu.cfg") || sd.DirExists(flow)) {
        out.push_back({Loader::Flow, flow});
    }
    return out;
}

auto LoadLoaderMods(u64 tid) -> std::vector<LoaderMod> {
    fs::FsNativeSd sd;
    std::vector<LoaderMod> out;
    for (const auto& home : LoaderHomes(tid)) {
        const auto selection = ReadSelection(sd, home);
        for (auto& name : Names(sd, home)) {
            auto mod = home;
            mod.name = std::move(name);
            mod.on = LoaderModOn(mod.loader, selection, mod.name);
            if (IsWholeFolder(mod)) {
                mod.on = mod.on && !List(sd, mod.home + "/mods").empty();
            }
            out.push_back(std::move(mod));
        }
    }
    return out;
}

auto LoaderModLabel(const LoaderMod& mod) -> std::string {
    return mod.name.empty() || mod.name == "." ? "mods" : mod.name;
}

auto LoaderModPath(const LoaderMod& mod) -> std::string {
    fs::FsNativeSd sd;
    if (IsWholeFolder(mod) && List(sd, mod.home + "/mods").empty() && sd.DirExists(mod.home + PARKED)) {
        return mod.home + PARKED;
    }
    return mod.home + "/" + SetFolder(mod.loader, mod.name);
}

Result SetLoaderMod(const LoaderMod& mod, bool enable) {
    R_UNLESS(!IsLoaderLocked(mod), FsError_TargetLocked);
    fs::FsNativeSd sd;
    const fs::FsPath mods{mod.home + "/mods"};
    const fs::FsPath parked{mod.home + PARKED};
    if (IsWholeFolder(mod) && enable && sd.DirExists(parked)) {
        sd.DeleteDirectory(mods); // goes only when empty; else the rename fails and nothing is lost
        R_TRY(sd.RenameDirectory(parked, mods));
    }
    log_write("[MODS] %s \"%s\" -> %d in %s\n", LoaderName(mod.loader), mod.name.c_str(), enable, mod.home.c_str());
    if (const auto text = SelectLoaderMod(mod.loader, ReadSelection(sd, mod), Names(sd, mod), mod.name, enable)) {
        return WriteSelection(sd, mod, *text);
    }
    return sd.RenameDirectory(mods, parked);
}

Result DeleteLoaderMod(const LoaderMod& mod) {
    R_UNLESS(!IsLoaderLocked(mod), FsError_TargetLocked);
    fs::FsNativeSd sd;
    R_UNLESS(mod.name != ".", FsError_TargetLocked); // that is all of mods/, the other mods too
    // out of the selection first: BreRun does not start a game whose chosen mod is missing
    if (mod.on && !IsWholeFolder(mod)) {
        R_TRY(SetLoaderMod(mod, false));
    }
    const auto path = LoaderModPath(mod);
    log_write("[MODS] delete %s\n", path.c_str());
    return sd.DeleteDirectoryRecursively(fs::FsPath{path});
}

} // namespace sphaira::mods
