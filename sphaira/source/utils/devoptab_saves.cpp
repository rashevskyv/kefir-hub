#include "utils/devoptab_saves.hpp"
#include "utils/devoptab_common.hpp"
#include "utils/save_tree_path.hpp"
#include "haze/haze_save_proxy_internal.hpp"
#include "haze_helper.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <map>
#include <memory>
#include <new>
#include <string>
#include <sys/stat.h>
#include <sys/syslimits.h>
#include <vector>

namespace sphaira::devoptab::saves {
namespace {

constexpr const char* NAME = "saves";

using SaveFs = std::shared_ptr<fs::FsNativeSave>;

// a save is mounted only while a file or folder inside it is open (HOS lets a
// save be mounted once, so a lingering mount would lock out the save menu).
struct MountRef {
    SaveFs fs;
    int refs;
};

Mutex g_mutex{}; // guards g_tree and g_mounts. never held while calling into haze.
haze::SaveTreeMap g_tree{};
std::map<std::string, MountRef> g_mounts{};

// member order matters: file / dir close before their fs.
struct FileHandle {
    std::string key;
    SaveFs fs;
    fs::File file;
    s64 pos;
    bool writable;
};

struct DirHandle {
    std::string key; // empty = virtual level (root or game).
    SaveFs fs;
    fs::Dir dir;
    std::vector<std::string> virt;
    size_t index;
};

int ToErrno(Result rc) {
    if (rc == FsError_PathNotFound) {
        return ENOENT;
    }
    if (rc == FsError_PathAlreadyExists) {
        return EEXIST;
    }
    return EIO;
}

auto OpenSave(const FsSaveDataInfo& info, bool read_only) -> SaveFs {
    FsSaveDataAttribute attr{};
    attr.application_id = info.application_id;
    attr.uid = info.uid;
    attr.system_save_data_id = info.system_save_data_id;
    attr.save_data_type = info.save_data_type;
    attr.save_data_rank = info.save_data_rank;
    attr.save_data_index = info.save_data_index;
    auto fs = std::make_shared<fs::FsNativeSave>((FsSaveDataType)info.save_data_type, (FsSaveDataSpaceId)info.save_data_space_id, &attr, read_only);
    return R_SUCCEEDED(fs->GetFsOpenResult()) ? fs : nullptr;
}

// finds the save of a depth >= 2 path and takes a reference to its mount.
int Acquire(const save_tree::Path& pp, std::string& key, SaveFs& out) {
    FsSaveDataInfo info{};
    {
        SCOPED_MUTEX(&g_mutex);
        const auto game = g_tree.find(pp.game);
        if (game == g_tree.end()) {
            return -ENOENT;
        }
        const auto type = game->second.find(pp.type);
        if (type == game->second.end()) {
            return -ENOENT;
        }
        // canonical key, so differently-cased requests share one mount.
        key = game->first + "/" + type->first;
        if (const auto it = g_mounts.find(key); it != g_mounts.end()) {
            it->second.refs++;
            out = it->second.fs;
            return 0;
        }
        info = type->second;
    }

    // writable first. the MTP drive may still cache this save: drop its cache
    // and retry. a save the Hub may not write opens read-only.
    auto fs = OpenSave(info, false);
    if (!fs) {
        haze::ReleaseMtpSaveMounts();
        fs = OpenSave(info, false);
    }
    if (!fs) {
        fs = OpenSave(info, true);
    }
    if (!fs) {
        log_write("[SAVES] cannot mount %s\n", key.c_str());
        return -EIO;
    }

    // ops on this device are serialised by its devoptab mutex, so nobody
    // mounted the same save in between.
    SCOPED_MUTEX(&g_mutex);
    g_mounts.emplace(key, MountRef{fs, 1});
    out = std::move(fs);
    return 0;
}

void Release(const std::string& key) {
    if (key.empty()) {
        return;
    }
    SCOPED_MUTEX(&g_mutex);
    if (const auto it = g_mounts.find(key); it != g_mounts.end() && --it->second.refs <= 0) {
        g_mounts.erase(it);
    }
}

// one change inside a save (depth 3), then a commit.
template <typename Op>
int Mutate(const char* path, Op&& op) {
    const auto pp = save_tree::Parse(path);
    if (pp.depth < 3) {
        return -EPERM; // the game and save-type folders cannot be changed.
    }
    std::string key;
    SaveFs fs;
    if (const auto e = Acquire(pp, key, fs)) {
        return e;
    }
    auto rc = op(*fs, fs::FsPath{pp.rest});
    if (R_SUCCEEDED(rc)) {
        rc = fs->Commit();
    }
    fs.reset();
    Release(key);
    return R_FAILED(rc) ? -ToErrno(rc) : 0;
}

void Rescan() {
    haze::SaveTreeMap tree;
    haze::ScanMtpSaves(tree);
    SCOPED_MUTEX(&g_mutex);
    g_tree = std::move(tree);
}

void FillStat(struct stat* st, bool is_dir, s64 size) {
    std::memset(st, 0, sizeof(*st));
    st->st_nlink = 1;
    st->st_mode = is_dir ? (S_IFDIR | 0777) : (S_IFREG | 0666);
    st->st_size = is_dir ? 0 : size;
}

struct Device final : common::MountDevice {
    using MountDevice::MountDevice;

    bool Mount() override {
        return true;
    }

    int devoptab_open(void* fd, const char* path, int flags, int) override {
        const auto pp = save_tree::Parse(path);
        if (pp.depth < 3) {
            return -EISDIR;
        }

        auto* h = new (fd) FileHandle{};
        if (const auto e = Acquire(pp, h->key, h->fs)) {
            h->~FileHandle();
            return e;
        }

        const fs::FsPath p{pp.rest};
        h->writable = (flags & O_ACCMODE) != O_RDONLY;
        Result rc{};
        if (flags & O_CREAT) {
            rc = h->fs->CreateFile(p, 0, 0);
            if (rc == FsError_PathAlreadyExists && !(flags & O_EXCL)) {
                rc = 0;
            } else if (R_SUCCEEDED(rc)) {
                rc = h->fs->Commit();
            }
        }
        if (R_SUCCEEDED(rc)) {
            const u32 mode = h->writable ? (FsOpenMode_Read | FsOpenMode_Write | FsOpenMode_Append) : FsOpenMode_Read;
            rc = h->fs->OpenFile(p, mode, &h->file);
        }
        if (R_SUCCEEDED(rc) && h->writable && (flags & O_TRUNC)) {
            rc = h->file.SetSize(0);
        }
        if (R_SUCCEEDED(rc) && (flags & O_APPEND)) {
            rc = h->file.GetSize(&h->pos);
        }

        if (R_FAILED(rc)) {
            const auto key = h->key;
            h->~FileHandle();
            Release(key);
            return -ToErrno(rc);
        }
        return 0;
    }

    int devoptab_close(void* fd) override {
        auto* h = static_cast<FileHandle*>(fd);
        Result rc{};
        if (h->writable) {
            // a save commits only with no write handle open: close first.
            h->file.Close();
            rc = h->fs->Commit();
            if (R_FAILED(rc)) {
                log_write("[SAVES] commit failed 0x%X\n", rc);
                App::Notify("A save file was not written"_i18n);
            }
        }
        const auto key = h->key;
        h->~FileHandle();
        Release(key);
        return R_FAILED(rc) ? -EIO : 0;
    }

    ssize_t devoptab_read(void* fd, char* ptr, size_t len) override {
        auto* h = static_cast<FileHandle*>(fd);
        u64 n{};
        if (R_FAILED(h->file.Read(h->pos, ptr, len, FsReadOption_None, &n))) {
            return -EIO;
        }
        h->pos += n;
        return n;
    }

    // runs per write call -- no logging in here.
    // ponytail: no commit until close, so a file larger than the save journal
    // fails mid-write (same limit as the MTP drive).
    ssize_t devoptab_write(void* fd, const char* ptr, size_t len) override {
        auto* h = static_cast<FileHandle*>(fd);
        if (R_FAILED(h->file.Write(h->pos, ptr, len, FsWriteOption_None))) {
            return -EIO;
        }
        h->pos += len;
        return len;
    }

    ssize_t devoptab_seek(void* fd, off_t pos, int dir) override {
        auto* h = static_cast<FileHandle*>(fd);
        s64 base{};
        if (dir == SEEK_CUR) {
            base = h->pos;
        } else if (dir == SEEK_END && R_FAILED(h->file.GetSize(&base))) {
            return -EIO;
        }
        if (base + pos < 0) {
            return -EINVAL;
        }
        return h->pos = base + pos;
    }

    int devoptab_fstat(void* fd, struct stat* st) override {
        s64 size{};
        if (R_FAILED(static_cast<FileHandle*>(fd)->file.GetSize(&size))) {
            return -EIO;
        }
        FillStat(st, false, size);
        return 0;
    }

    int devoptab_ftruncate(void* fd, off_t len) override {
        return R_FAILED(static_cast<FileHandle*>(fd)->file.SetSize(len)) ? -EIO : 0;
    }

    int devoptab_fsync(void*) override {
        return 0; // committed on close.
    }

    int devoptab_unlink(const char* path) override {
        return Mutate(path, [](fs::FsNative& fs, const fs::FsPath& p) { return fs.DeleteFile(p); });
    }

    int devoptab_mkdir(const char* path, int) override {
        return Mutate(path, [](fs::FsNative& fs, const fs::FsPath& p) { return fs.CreateDirectory(p); });
    }

    // recursive: the web server deletes a folder with one rmdir (FsStdio has
    // no recursive delete). FTP clients empty a folder first, so no change there.
    int devoptab_rmdir(const char* path) override {
        return Mutate(path, [](fs::FsNative& fs, const fs::FsPath& p) { return fs.DeleteDirectoryRecursively(p); });
    }

    // a rename stays inside one save.
    int devoptab_rename(const char* old_path, const char* new_path) override {
        const auto a = save_tree::Parse(old_path);
        const auto b = save_tree::Parse(new_path);
        if (b.depth < 3 || strcasecmp(a.game.c_str(), b.game.c_str()) || strcasecmp(a.type.c_str(), b.type.c_str())) {
            return -EXDEV;
        }
        const fs::FsPath dst{b.rest};
        return Mutate(old_path, [&dst](fs::FsNative& fs, const fs::FsPath& src) {
            FsDirEntryType type{};
            R_TRY(fs.GetEntryType(src, &type));
            return type == FsDirEntryType_Dir ? fs.RenameDirectory(src, dst) : fs.RenameFile(src, dst);
        });
    }

    int devoptab_lstat(const char* path, struct stat* st) override {
        const auto pp = save_tree::Parse(path);
        if (pp.depth < 3) {
            SCOPED_MUTEX(&g_mutex);
            if (pp.depth >= 1) {
                const auto game = g_tree.find(pp.game);
                if (game == g_tree.end() || (pp.depth == 2 && !game->second.contains(pp.type))) {
                    return -ENOENT;
                }
            }
            FillStat(st, true, 0);
            return 0;
        }

        std::string key;
        SaveFs fs;
        if (const auto e = Acquire(pp, key, fs)) {
            return e;
        }
        const fs::FsPath p{pp.rest};
        FsDirEntryType type{};
        s64 size{};
        auto rc = fs->GetEntryType(p, &type);
        if (R_SUCCEEDED(rc) && type == FsDirEntryType_File) {
            fs::File f;
            rc = fs->OpenFile(p, FsOpenMode_Read, &f);
            if (R_SUCCEEDED(rc)) {
                rc = f.GetSize(&size);
            }
        }
        fs.reset();
        Release(key);
        if (R_FAILED(rc)) {
            return -ToErrno(rc);
        }
        FillStat(st, type == FsDirEntryType_Dir, size);
        return 0;
    }

    int devoptab_diropen(void* fd, const char* path) override {
        const auto pp = save_tree::Parse(path);
        auto* d = new (fd) DirHandle{};

        if (pp.depth == 0) {
            Rescan(); // saves made since the last listing show up.
        }
        if (pp.depth < 2) {
            SCOPED_MUTEX(&g_mutex);
            if (pp.depth == 0) {
                for (const auto& [name, types] : g_tree) {
                    d->virt.emplace_back(name);
                }
            } else if (const auto game = g_tree.find(pp.game); game != g_tree.end()) {
                for (const auto& [name, info] : game->second) {
                    d->virt.emplace_back(name);
                }
            } else {
                d->~DirHandle();
                return -ENOENT;
            }
            return 0;
        }

        if (const auto e = Acquire(pp, d->key, d->fs)) {
            d->~DirHandle();
            return e;
        }
        if (const auto rc = d->fs->OpenDirectory(fs::FsPath{pp.rest}, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &d->dir); R_FAILED(rc)) {
            const auto key = d->key;
            d->~DirHandle();
            Release(key);
            return -ToErrno(rc);
        }
        return 0;
    }

    int devoptab_dirnext(void* fd, char* filename, struct stat* filestat) override {
        auto* d = static_cast<DirHandle*>(fd);
        if (d->key.empty()) {
            if (d->index >= d->virt.size()) {
                return -ENOENT;
            }
            std::snprintf(filename, NAME_MAX + 1, "%s", d->virt[d->index++].c_str());
            FillStat(filestat, true, 0);
            return 0;
        }

        FsDirectoryEntry e{};
        s64 n{};
        // a save that cannot be read is an error, not the end of the folder
        if (const auto rc = d->dir.Read(&n, 1, &e); R_FAILED(rc)) {
            return -ToErrno(rc);
        }
        if (n <= 0) {
            return -ENOENT;
        }
        std::snprintf(filename, NAME_MAX + 1, "%s", e.name);
        FillStat(filestat, e.type == FsDirEntryType_Dir, e.file_size);
        return 0;
    }

    int devoptab_dirclose(void* fd) override {
        auto* d = static_cast<DirHandle*>(fd);
        const auto key = d->key;
        d->~DirHandle();
        Release(key);
        return 0;
    }
};

} // namespace

bool Mount() {
    if (common::IsNetworkDeviceMounted(NAME)) {
        return true;
    }
    Rescan();

    common::MountConfig config{};
    config.name = "Saves";
    config.url = NAME;
    config.fs_hidden = true;
    config.dump_hidden = true;
    config.extra.emplace("keep", "1"); // survives UmountAllNeworkDevices (file browser exit).
    return common::MountNetworkDevice2(std::make_unique<Device>(config), config, sizeof(FileHandle), sizeof(DirHandle), NAME, NAME);
}

bool IsBusy() {
    SCOPED_MUTEX(&g_mutex);
    return !g_mounts.empty();
}

} // namespace sphaira::devoptab::saves
