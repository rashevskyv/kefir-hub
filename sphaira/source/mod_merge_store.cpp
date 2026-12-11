#include "mod_merge_store.hpp"

#include "mod_store.hpp"
#include "defines.hpp"
#include "log.hpp"
#include "title_info.hpp"

#ifndef __SWITCH2__
#include "mod_merge.hpp"
#include "mod_merge_sarc.hpp"
#include "mod_merge_zstd.hpp"
#include "app.hpp"
#include "repack/romfs_image.hpp"
#include "ui/progress_box.hpp"
#include "yati/nx/keys.hpp"

#include <zstd.h>

#include <algorithm>
#include <map>
#endif

namespace sphaira::mods::merge {
namespace {

auto Sub(const fs::FsPath& root, std::string_view name) -> fs::FsPath {
    return fs::AppendPath(root, fs::FsPath{std::string{name}.c_str()});
}

auto MergedFolder(const fs::FsPath& title_folder, bool enabled = true) -> fs::FsPath {
    return Sub(title_folder, FolderName(MERGED_NAME, enabled));
}

Result WriteManifestFile(fs::Fs& fs, const fs::FsPath& folder, const Manifest& manifest) {
    const auto text = WriteManifest(manifest);
    return fs.write_entire_file(Sub(folder, MANIFEST), {text.begin(), text.end()});
}

// takes the merged files of a folder of ours away and marks it out of date (made for no mods).
// One rename hides every file from the loader (it reads only a folder named romfs): a delete
// can stop halfway on a file the game holds, and a bigger archive left without its size table
// can stop the game. When the rename is refused nothing has changed, the manifest included.
Result Empty(fs::Fs& fs, const fs::FsPath& folder) {
    const auto old = Sub(folder, "romfs_old");
    if (const auto romfs = Sub(folder, "romfs"); fs.DirExists(romfs)) {
        if (fs.DirExists(old)) {
            R_TRY(fs.DeleteDirectoryRecursively(old));
        }
        R_TRY(fs.RenameDirectory(romfs, old));
    }
    R_TRY(WriteManifestFile(fs, folder, {}));
    if (fs.DirExists(old)) {
        R_TRY(fs.DeleteDirectoryRecursively(old));
    }
    R_SUCCEED();
}

#ifndef __SWITCH2__

// deletes enabled_!merged or disabled_!merged when it is ours.
Result Remove(fs::Fs& fs, const fs::FsPath& title_folder, bool enabled) {
    if (!IsOurs(fs, title_folder, enabled)) {
        R_SUCCEED();
    }
    const auto folder = MergedFolder(title_folder, enabled);
    R_TRY(Empty(fs, folder));
    return fs.DeleteDirectoryRecursively(folder);
}

// makes enabled_!merged or disabled_!merged with its manifest: without one the folder would
// look like a mod of the user's, so it does not stay when the manifest cannot be written.
Result CreateOurs(fs::Fs& fs, const fs::FsPath& folder) {
    R_TRY(fs.CreateDirectory(folder)); // fails when a mod of the user's has the name
    const auto rc = WriteManifestFile(fs, folder, {});
    if (R_FAILED(rc)) {
        fs.DeleteDirectory(folder);
    }
    return rc;
}

// ponytail: every copy of a file is whole in memory, about (2 x copies + 5) times its
// uncompressed size at the peak, and a failed allocation ends Kefir Hub. An applet (the Album)
// has little memory, so only small archives are merged there; start Kefir Hub over a game
// for the big ones. Stream the entries if a real archive does not fit.
auto MaxRaw(size_t copies) -> u64 {
    return (App::IsApplication() ? 768ull : 64ull) * 1024 * 1024 / (2 * copies + 5);
}

// the version of the installed game with its update: the files it gives are the base of a merge.
auto GameVersion(u64 app_id) -> u32 {
    title::MetaEntries metas;
    u32 out = 0;
    if (R_SUCCEEDED(title::GetMetaEntries(app_id, metas, title::ContentFlag_Application | title::ContentFlag_Patch))) {
        for (const auto& m : metas) {
            out = std::max<u32>(out, m.version);
        }
    }
    return out;
}

// every file below `dir`, as paths from it.
Result Walk(ui::ProgressBox* pbox, fs::Fs& fs, const fs::FsPath& dir, const std::string& rel, std::vector<File>& out, int depth = 0) {
    R_TRY(pbox->ShouldExitResult());
    R_UNLESS(depth <= 64, FsError_TooLongPath); // deeper than the loader reads
    std::vector<FsDirectoryEntry> entries;
    {
        fs::Dir d;
        R_TRY(fs.OpenDirectory(dir, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &d));
        R_TRY(d.ReadAll(entries));
    }
    for (const auto& e : entries) {
        const auto path = rel.empty() ? std::string{e.name} : rel + "/" + e.name;
        if (e.type == FsDirEntryType_Dir) {
            R_TRY(Walk(pbox, fs, Sub(dir, e.name), path, out, depth + 1));
        } else {
            out.push_back({path, static_cast<u64>(e.file_size)});
        }
    }
    R_SUCCEED();
}

// the mods that are on together and the files several of them hold.
struct Scan {
    fs::FsPath title_folder;
    std::vector<std::string> roots; // first wins; "" is the romfs at the top of the title folder
    std::vector<std::vector<File>> files;
    std::vector<Shared> shared;

    auto RootPath(u32 root) const -> fs::FsPath {
        const auto& name = roots[root];
        return Sub(name.empty() ? title_folder : Sub(title_folder, FolderName(name, true)), "romfs");
    }
    // none of them is read before the merged folder.
    auto Mergeable(const std::vector<u32>& held) const -> bool {
        return std::none_of(held.begin(), held.end(), [&](u32 r) { return Outranks(roots[r]); });
    }
};

Result ScanMods(ui::ProgressBox* pbox, fs::Fs& fs, u64 app_id, Scan& out) {
    out.title_folder = title::GetContentsPath(app_id);
    out.roots = StackedRoots(app_id);
    // the loader reads 31 folders and the merged one is the first of them: with 31 mods on
    // (allowed before v0.14.589) it would push the last mod out. No file is looked at then.
    if (out.roots.size() < 2 || std::ranges::count_if(out.roots, [](auto& r) { return !r.empty(); }) > static_cast<s64>(MAX_STACKED)) {
        R_SUCCEED();
    }
    out.files.resize(out.roots.size());
    for (u32 i = 0; i < out.roots.size(); i++) {
        pbox->NewTransfer(out.roots[i].empty() ? "romfs" : out.roots[i]);
        R_TRY(Walk(pbox, fs, out.RootPath(i), {}, out.files[i]));
    }
    out.shared = FindShared(out.files);
    R_SUCCEED();
}

// the first bytes say whether the file is an archive the merge knows.
auto IsArchive(fs::Fs& fs, const fs::FsPath& path) -> bool {
    fs::File f;
    u8 head[16]{};
    u64 got{};
    return R_SUCCEEDED(fs.OpenFile(path, FsOpenMode_Read, &f)) && R_SUCCEEDED(f.Read(0, head, sizeof(head), FsReadOption_None, &got)) &&
        LooksMergeable(View{head, static_cast<size_t>(got)});
}

// an archive Run will try. Size tables are not counted here: they follow the archives.
auto IsCandidate(fs::Fs& fs, const Scan& scan, const Shared& s) -> bool {
    return scan.Mergeable(s.roots) && !IsSizeTablePath(s.path) && s.bytes <= MaxRaw(s.roots.size()) && IsArchive(fs, Sub(scan.RootPath(s.roots[0]), s.path));
}

auto Unzstd(const std::vector<Bytes>& dicts, u64 max_raw, View in) -> std::optional<Bytes> {
    const auto size = ZSTD_getFrameContentSize(in.data(), in.size());
    if (size == ZSTD_CONTENTSIZE_ERROR || size == ZSTD_CONTENTSIZE_UNKNOWN || size > max_raw ||
        ZSTD_findFrameCompressedSize(in.data(), in.size()) != in.size()) { // one frame, nothing after it
        return std::nullopt;
    }
    const Bytes* dict = nullptr;
    if (const auto id = ZSTD_getDictID_fromFrame(in.data(), in.size())) {
        for (const auto& d : dicts) {
            if (ZSTD_getDictID_fromDict(d.data(), d.size()) == id) {
                dict = &d;
            }
        }
        if (!dict) {
            return std::nullopt; // made with a dictionary this game does not have
        }
    }
    auto* ctx = ZSTD_createDCtx();
    if (!ctx) {
        return std::nullopt;
    }
    Bytes out(size);
    const auto got = ZSTD_decompress_usingDict(ctx, out.data(), out.size(), in.data(), in.size(),
        dict ? dict->data() : nullptr, dict ? dict->size() : 0);
    ZSTD_freeDCtx(ctx);
    return ZSTD_isError(got) || got != size ? std::nullopt : std::optional{std::move(out)};
}

// the game's own files, read from its NCAs: no mod is in them.
struct Game {
    bool tried{};
    bool ok{};
    repack::ProgramRomfs romfs;
    std::vector<repack::RomfsFile> files; // sorted by path
    std::vector<Bytes> dicts;             // zstd dictionaries the game ships (Tears of the Kingdom)

    auto Open(u64 app_id, u64 max_raw) -> bool {
        if (tried) {
            return ok;
        }
        tried = true;
        keys::Keys keys;
        Result rc = keys::parse_keys(keys, true);
        if (R_SUCCEEDED(rc)) {
            rc = repack::OpenInstalledRomfs(keys, app_id, romfs, files);
        }
        log_write("[mod merge] game romfs of %016lX: 0x%X, %zu files\n", app_id, rc, files.size());
        if (R_FAILED(rc)) {
            return false;
        }
        std::ranges::sort(files, {}, &repack::RomfsFile::path);
        ok = true;

        Bytes pack;
        if (Read("Pack/ZsDic.pack.zs", max_raw, pack) && !pack.empty()) {
            if (const auto raw = Unzstd({}, max_raw, pack)) {
                if (const auto entries = ListSarc(*raw)) {
                    for (const auto& e : *entries) {
                        dicts.emplace_back(e.data.begin(), e.data.end());
                    }
                }
            }
            log_write("[mod merge] %zu zstd dictionaries\n", dicts.size());
        }
        return true;
    }

    // out stays empty when the game has no such file. False: it has one that cannot be read whole.
    auto Read(const std::string& path, u64 max_raw, Bytes& out) -> bool {
        out.clear();
        const auto it = std::ranges::lower_bound(files, path, {}, &repack::RomfsFile::path);
        if (it == files.end() || it->path != path) {
            return true;
        }
        if (it->size > max_raw) {
            return false;
        }
        out.resize(it->size);
        return R_SUCCEEDED(romfs.storage->Read2(out.data(), romfs.offset + it->offset, it->size));
    }
};

Result WriteMerged(fs::Fs& fs, const fs::FsPath& staging, const std::string& path, const Bytes& data) {
    const auto to = Sub(Sub(staging, "romfs"), path);
    R_TRY(fs.CreateDirectoryRecursivelyWithPath(to));
    return fs.write_entire_file(to, data);
}

#endif // !__SWITCH2__

} // namespace

auto IsOurs(fs::Fs& fs, const fs::FsPath& title_folder, bool enabled) -> bool {
    return fs.FileExists(Sub(MergedFolder(title_folder, enabled), MANIFEST));
}

Result Invalidate(fs::Fs& fs, const fs::FsPath& title_folder) {
    // first the step the game can refuse: then nothing has changed, the stopped mark included.
    if (IsOurs(fs, title_folder, true)) {
        R_TRY(Empty(fs, MergedFolder(title_folder)));
    }
    // a merge that was stopped. The manifest is written into it first: without one it is not ours.
    if (const auto staging = Sub(title_folder, MERGING); fs.FileExists(Sub(staging, MANIFEST))) {
        R_TRY(fs.DeleteDirectoryRecursively(staging));
    } else if (fs.DirExists(staging)) {
        fs.DeleteDirectory(staging); // an empty one is a merge that stopped before its manifest; else it stays
    }
    R_SUCCEED();
}

#ifndef __SWITCH2__

auto Refresh(u64 app_id, bool any_mods) -> Status {
    fs::FsNativeSd fs;
    const auto title_folder = title::GetContentsPath(app_id);
    const bool on = IsOurs(fs, title_folder, true);
    if (!on && !IsOurs(fs, title_folder, false)) {
        return {};
    }
    // this runs at every reload of the list: the card is written only when files are left.
    const auto empty = [&] {
        return !on || (!fs.DirExists(Sub(MergedFolder(title_folder), "romfs")) && !fs.DirExists(Sub(MergedFolder(title_folder), "romfs_old")));
    };
    const auto roots = StackedRoots(app_id);
    if (roots.size() < 2) { // nothing to merge, no row
        if (any_mods) { // while a mod is left the answer stays
            if (!empty()) {
                Invalidate(fs, title_folder);
            }
        } else if (R_SUCCEEDED(Invalidate(fs, title_folder))) { // the work folder of a stopped merge goes too
            Remove(fs, title_folder, true);
            Remove(fs, title_folder, false);
        }
        return {};
    }
    if (!on) {
        return {Kind::Off, {}, false};
    }
    std::vector<u8> text;
    fs.read_entire_file(Sub(MergedFolder(title_folder), MANIFEST), text);
    auto manifest = ParseManifest({reinterpret_cast<const char*>(text.data()), text.size()});
    // romfs_old: Empty hid the files and stopped before it wrote the manifest.
    if (!manifest || IsStale(*manifest, roots, GameVersion(app_id)) || fs.DirExists(Sub(MergedFolder(title_folder), "romfs_old"))) {
        // Run leaves its work folder only when it did not end. It stays until the user changes
        // the mods or starts a merge: the flag must not go after one look.
        const bool stopped = fs.FileExists(Sub(Sub(title_folder, MERGING), MANIFEST));
        if (!empty()) {
            Empty(fs, MergedFolder(title_folder));
        }
        return {Kind::Pending, {}, stopped};
    }
    return {Kind::On, std::move(*manifest), false};
}

Result SetOff(u64 app_id) {
    fs::FsNativeSd fs;
    const auto title_folder = title::GetContentsPath(app_id);
    const bool off = IsOurs(fs, title_folder, false);
    R_UNLESS(off || !fs.DirExists(MergedFolder(title_folder, false)), FsError_PathAlreadyExists); // a mod of the user's has the name: nothing changes
    R_TRY(Invalidate(fs, title_folder));
    R_TRY(Remove(fs, title_folder, true));
    if (!off) {
        R_TRY(CreateOurs(fs, MergedFolder(title_folder, false)));
    }
    R_SUCCEED();
}

Result Check(ui::ProgressBox* pbox, u64 app_id, u32& out) {
    out = 0;
    fs::FsNativeSd fs;
    Scan scan;
    R_TRY(ScanMods(pbox, fs, app_id, scan));
    for (const auto& s : scan.shared) {
        R_TRY(pbox->ShouldExitResult());
        out += IsCandidate(fs, scan, s);
    }
    R_SUCCEED();
}

Result Run(ui::ProgressBox* pbox, u64 app_id, Manifest& out, bool& no_game) {
    out = {};
    no_game = false;
    fs::FsNativeSd fs;
    const auto title_folder = title::GetContentsPath(app_id);
    R_TRY(Invalidate(fs, title_folder));
    // the marks first, before the slow look through the mods: the user's yes is kept from here
    // on, and a merge that stops anywhere below leaves the work folder, so it is known as stopped.
    const auto folder = MergedFolder(title_folder);
    const auto staging = Sub(title_folder, MERGING);
    R_UNLESS(!fs.DirExists(staging), FsError_PathAlreadyExists); // not ours (Invalidate removed ours): nothing changes
    if (!IsOurs(fs, title_folder, true)) {
        R_TRY(CreateOurs(fs, folder));
    }
    R_TRY(fs.CreateDirectory(staging));
    R_TRY(WriteManifestFile(fs, staging, {}));
    R_TRY(Remove(fs, title_folder, false)); // the user switched it on again

    Scan scan;
    R_TRY(ScanMods(pbox, fs, app_id, scan));
    if (scan.roots.size() < 2) {
        fs.DeleteDirectoryRecursively(staging);
        R_SUCCEED(); // nothing to merge: Refresh settles what is left
    }
    out.roots = scan.roots;
    out.game = GameVersion(app_id);
    for (const auto& s : scan.shared) {
        out.files.push_back({s.path, s.roots, false});
    }
    const auto entry = [&](const std::string& path) -> Entry* {
        const auto it = std::ranges::find(out.files, path, &Entry::path);
        return it == out.files.end() ? nullptr : &*it;
    };

    u64 max_raw = 0; // of the file in work: it depends on how many copies there are
    Game game;
    const Codec codec{
        [&](View in) { return Unzstd(game.dicts, max_raw, in); },
        [](View raw, View) { return std::optional{StoredZstd(raw)}; },
    };
    // base + every copy, read whole. False: one of them cannot be.
    const auto load = [&](const std::string& path, const std::vector<u32>& roots, Bytes& base, std::vector<Bytes>& copies) {
        if (!game.Read(path, max_raw, base)) {
            return false;
        }
        copies.resize(roots.size());
        for (size_t i = 0; i < roots.size(); i++) {
            if (R_FAILED(fs.read_entire_file(Sub(scan.RootPath(roots[i]), path), copies[i]))) {
                return false;
            }
        }
        return true;
    };

    // archives first: the size tables then learn which of them grew.
    std::vector<Grown> grown;
    for (size_t i = 0; i < scan.shared.size(); i++) {
        const auto& s = scan.shared[i];
        R_TRY(pbox->ShouldExitResult());
        pbox->NewTransfer(s.path).UpdateTransfer(i, scan.shared.size());
        if (!IsCandidate(fs, scan, s)) {
            continue;
        }
        if (!game.Open(app_id, MaxRaw(1))) {
            no_game = true;
            break;
        }
        max_raw = MaxRaw(s.roots.size());
        Bytes base;
        std::vector<Bytes> copies;
        if (!load(s.path, s.roots, base, copies)) {
            continue;
        }
        const std::vector<View> views(copies.begin(), copies.end());
        const auto merged = MergeFile(base, views, codec, {static_cast<size_t>(max_raw), 3});
        log_write("[mod merge] %s: outcome %u, %u clashes, raw %u -> %u, %zu inner\n", s.path.c_str(), static_cast<unsigned>(merged.outcome), merged.clashes, merged.old_raw, merged.raw_size, merged.inner.size());
        if (merged.outcome == Outcome::Merged) {
            R_TRY(WriteMerged(fs, staging, s.path, merged.data));
            grown.push_back({s.path, merged.old_raw, merged.raw_size, merged.base_raw});
            grown.insert(grown.end(), merged.inner.begin(), merged.inner.end()); // archives inside it that were merged too
        }
        out.files[i].merged = merged.outcome != Outcome::Unsupported; // PriorityWins: the first mod's file already is the answer
    }

    // size tables: the ones several mods hold, and, when an archive grew, every one the game reads.
    std::map<std::string, std::vector<u32>> tables;
    for (u32 root = 0; root < scan.files.size(); root++) {
        for (const auto& f : scan.files[root]) {
            if (IsSizeTablePath(f.path)) {
                tables[f.path].push_back(root);
            }
        }
    }
    if (!grown.empty()) {
        for (const auto& f : game.files) {
            if (IsSizeTablePath(f.path)) {
                tables[f.path];
            }
        }
    }
    bool table_failed = false;
    for (const auto& [path, roots] : tables) {
        R_TRY(pbox->ShouldExitResult());
        if (roots.size() < 2 && grown.empty()) {
            continue;
        }
        if (!scan.Mergeable(roots)) {
            // a romfs read before the merged folder has the table: it cannot learn about a bigger archive.
            table_failed |= !grown.empty();
            continue;
        }
        if (!game.Open(app_id, MaxRaw(1))) {
            no_game = true;
            break;
        }
        pbox->NewTransfer(path);
        max_raw = MaxRaw(std::max<size_t>(roots.size(), 1));
        Bytes base;
        std::vector<Bytes> copies;
        Merged merged{Outcome::Unsupported};
        if (load(path, roots, base, copies)) {
            const std::vector<View> views(copies.begin(), copies.end());
            merged = MergeSizeTable(base, views, grown, codec, {static_cast<size_t>(max_raw), 3});
        }
        log_write("[mod merge] size table %s: outcome %u, %zu merged archives\n", path.c_str(), static_cast<unsigned>(merged.outcome), grown.size());
        if (merged.outcome == Outcome::Merged) {
            R_TRY(WriteMerged(fs, staging, path, merged.data));
        }
        if (auto* e = entry(path)) {
            e->merged = merged.outcome != Outcome::Unsupported;
        }
        table_failed |= merged.outcome == Outcome::Unsupported && !grown.empty();
    }

    // a bigger archive with a size table that does not know it can crash the game: all or nothing.
    if (table_failed) {
        log_write("[mod merge] a size table could not be updated: nothing is merged\n");
        if (const auto romfs = Sub(staging, "romfs"); fs.DirExists(romfs)) {
            R_TRY(fs.DeleteDirectoryRecursively(romfs));
        }
        for (auto& f : out.files) {
            f.merged = false;
        }
    }
    // one rename gives the loader every merged file at once. The manifest follows: if it is
    // not written, the folder is out of date and the next Refresh empties it.
    if (const auto romfs = Sub(staging, "romfs"); fs.DirExists(romfs)) {
        R_TRY(fs.RenameDirectory(romfs, Sub(folder, "romfs")));
    }
    R_TRY(WriteManifestFile(fs, folder, out));
    fs.DeleteDirectoryRecursively(staging);
    R_SUCCEED();
}

#endif // !__SWITCH2__

} // namespace sphaira::mods::merge
