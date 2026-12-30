#include "mod_share.hpp"

#include "games_transfer_plan.hpp"
#include "mod_store.hpp"
#ifdef __SWITCH2__
#include "mod_loader_store.hpp"
#include "mod_loaders.hpp"
#endif
#include "fs.hpp"

#include <algorithm>

namespace sphaira::mods {
namespace {

// every file below `path`; `rel` is the wire name of `path` itself.
void Walk(fs::Fs& fs, const std::string& path, const std::string& rel, std::vector<ShareFile>& out) {
    std::vector<FsDirectoryEntry> entries;
    {
        fs::Dir dir;
        if (R_FAILED(fs.OpenDirectory(fs::FsPath{path}, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &dir))) {
            return;
        }
        dir.ReadAll(entries);
    }
    for (const auto& e : entries) {
        const auto child = path + "/" + e.name;
        const auto child_rel = rel + "/" + e.name;
        if (e.type == FsDirEntryType_Dir) {
            Walk(fs, child, child_rel, out);
        } else {
            out.push_back({child, child_rel, e.file_size});
        }
    }
}

} // namespace

auto ListShared(u64 app_id) -> std::vector<ShareMod> {
    std::vector<ShareMod> out;
    for (const auto& mod : Load(app_id)) {
        if (!mod.generated) {
            out.push_back({mod.name, mod.state == State::On});
        }
    }
#ifdef __SWITCH2__
    for (const auto& mod : LoadLoaderMods(app_id)) {
        const auto name = LoaderModLabel(mod);
        const auto same = [&name](const ShareMod& m) { return Same(m.name, name); };
        if (std::ranges::none_of(out, same)) {
            out.push_back({name, mod.on});
        }
    }
#endif
    return out;
}

auto SharedFiles(u64 app_id, const std::string& name) -> std::vector<ShareFile> {
    fs::FsNativeSd fs;
    std::vector<ShareFile> out;
    for (const auto& root : Roots(app_id, name)) {
        const std::string path{root.path.s};
        if (!root.tid) { // a patch file
            s64 size{};
            fs::File file;
            if (R_SUCCEEDED(fs.OpenFile(root.path, FsOpenMode_Read, &file)) && R_SUCCEEDED(file.GetSize(&size))) {
                out.push_back({path, root.rel, size});
            }
        } else if (root.folder) {
            auto base = games_transfer::PayloadRel(root.tid, "");
            base.pop_back(); // Walk adds the "/"
            Walk(fs, path, base, out);
        } else if (fs.DirExists(root.path)) {
            Walk(fs, path, games_transfer::PayloadRel(root.tid, root.rel), out);
        } else { // a part that is a file: romfs.bin, exefs.nsp
            s64 size{};
            fs::File file;
            if (R_SUCCEEDED(fs.OpenFile(root.path, FsOpenMode_Read, &file)) && R_SUCCEEDED(file.GetSize(&size))) {
                out.push_back({path, games_transfer::PayloadRel(root.tid, root.rel), size});
            }
        }
    }
#ifdef __SWITCH2__
    if (out.empty()) { // a loader's mod: the RomFS only
        for (const auto& mod : LoadLoaderMods(app_id)) {
            if (Same(LoaderModLabel(mod), name)) {
                const auto home = LoaderModPath(mod);
                if (HasPacks(mod.loader)) {
                    Walk(fs, home + "/romfs", games_transfer::PayloadRel(app_id, "romfs"), out);
                } else {
                    Walk(fs, home, games_transfer::PayloadRel(app_id, "romfs"), out);
                }
                break;
            }
        }
    }
#endif
    return out;
}

} // namespace sphaira::mods
