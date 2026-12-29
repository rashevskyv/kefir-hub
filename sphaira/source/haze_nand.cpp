// the NAND partitions as read-only files over MTP, to make a backup of them.
#include "haze/haze_internal.hpp"
#include "nand_read.hpp"

#include <algorithm>
#include <array>

namespace sphaira::haze {
namespace {

struct Partition {
    const char* name;
    FsBisPartitionId id;
    s64 size{};
};

// ftpsrv has the same list in its "bis:" device (vfs_nx_storage.c).
constexpr Partition PARTITIONS[]{
    { "BootPartition1Root.bin", FsBisPartitionId_BootPartition1Root },
    { "BootPartition2Root.bin", FsBisPartitionId_BootPartition2Root },
    { "UserDataRoot.bin", FsBisPartitionId_UserDataRoot },
    { "BootConfigAndPackage2Part1.bin", FsBisPartitionId_BootConfigAndPackage2Part1 },
    { "BootConfigAndPackage2Part2.bin", FsBisPartitionId_BootConfigAndPackage2Part2 },
    { "BootConfigAndPackage2Part3.bin", FsBisPartitionId_BootConfigAndPackage2Part3 },
    { "BootConfigAndPackage2Part4.bin", FsBisPartitionId_BootConfigAndPackage2Part4 },
    { "BootConfigAndPackage2Part5.bin", FsBisPartitionId_BootConfigAndPackage2Part5 },
    { "BootConfigAndPackage2Part6.bin", FsBisPartitionId_BootConfigAndPackage2Part6 },
#ifdef __SWITCH2__
    // on Switch 1, reading all of it ends in a fatal error with Atmosphere.
    { "CalibrationBinary.bin", FsBisPartitionId_CalibrationBinary },
#endif
    { "CalibrationFile.bin", FsBisPartitionId_CalibrationFile },
    { "SafeMode.bin", FsBisPartitionId_SafeMode },
    { "User.bin", FsBisPartitionId_User },
    { "System.bin", FsBisPartitionId_System },
    { "SystemProperEncryption.bin", FsBisPartitionId_SystemProperEncryption },
    { "SystemProperPartition.bin", FsBisPartitionId_SystemProperPartition },
    { "SignedSystemPartitionOnSafeMode.bin", FsBisPartitionId_SignedSystemPartitionOnSafeMode },
    { "DeviceTreeBlob.bin", FsBisPartitionId_DeviceTreeBlob },
    { "System0.bin", FsBisPartitionId_System0 },
};

struct OpenPartition {
    FsStorage storage;
    s64 size;
};

auto GetOpen(const FsFile* file) -> OpenPartition* {
    OpenPartition* f;
    std::memcpy(&f, &file->s, sizeof(f));
    return f;
}

// no FsProxyVfs: its write calls succeed. here every one of them fails.
struct FsNandProxy final : FsProxyBase {
    FsNandProxy(const char* name, const char* display_name) : FsProxyBase{name, display_name} {
        for (auto p : PARTITIONS) {
            FsStorage storage;
            auto rc = fsOpenBisStorage(&storage, p.id);
            if (R_SUCCEEDED(rc)) {
                rc = fsStorageGetSize(&storage, &p.size);
                fsStorageClose(&storage);
            }
            if (R_FAILED(rc)) {
                log_write("[MTP] NAND: %s is not available: 0x%X\n", p.name, rc);
                continue;
            }
            m_partitions.emplace_back(p);
        }
    }

    // the other partitions are parts of UserDataRoot.
    Result GetTotalSpace(const char* path, s64* out) override {
        *out = 0;
        for (const auto& p : m_partitions) {
            if (p.id == FsBisPartitionId_BootPartition1Root || p.id == FsBisPartitionId_BootPartition2Root || p.id == FsBisPartitionId_UserDataRoot) {
                *out += p.size;
            }
        }
        R_SUCCEED();
    }
    Result GetFreeSpace(const char* path, s64* out) override {
        *out = 0;
        R_SUCCEED();
    }

    Result GetEntryType(const char* path, FsDirEntryType* out_entry_type) override {
        if (IsRoot(path)) {
            *out_entry_type = FsDirEntryType_Dir;
            R_SUCCEED();
        }
        R_UNLESS(Find(path), FsError_PathNotFound);
        *out_entry_type = FsDirEntryType_File;
        R_SUCCEED();
    }

    Result OpenFile(const char* path, u32 mode, FsFile* out_file) override {
        R_UNLESS(!(mode & (FsOpenMode_Write | FsOpenMode_Append)), FsError_NotImplemented);
        const auto p = Find(path);
        R_UNLESS(p, FsError_PathNotFound);

        FsStorage storage;
        R_TRY(fsOpenBisStorage(&storage, p->id));
        auto f = new OpenPartition{storage, p->size};
        std::memcpy(&out_file->s, &f, sizeof(f));
        R_SUCCEED();
    }
    Result GetFileSize(FsFile* file, s64* out_size) override {
        *out_size = GetOpen(file)->size;
        R_SUCCEED();
    }
    Result ReadFile(FsFile* file, s64 off, void* buf, u64 read_size, u32 option, u64* out_bytes_read) override {
        auto f = GetOpen(file);
        s64 done{};
        const Result rc = ReadNand(off, buf, read_size, f->size, m_block.data(), &done, [f](s64 offset, void* dst, s64 size) {
            return fsStorageRead(&f->storage, offset, dst, size);
        });
        *out_bytes_read = done;
        return rc;
    }
    void CloseFile(FsFile* file) override {
        if (auto f = GetOpen(file)) {
            fsStorageClose(&f->storage);
            delete f;
        }
        std::memset(file, 0, sizeof(*file));
    }

    Result OpenDirectory(const char* path, u32 mode, FsDir* out_dir) override {
        R_UNLESS(IsRoot(path), FsError_PathNotFound);
        std::memset(out_dir, 0, sizeof(*out_dir));
        R_SUCCEED();
    }
    Result ReadDirectory(FsDir* d, s64* out_total_entries, size_t max_entries, FsDirectoryEntry* buf) override {
        const auto count = std::min<size_t>(max_entries, m_partitions.size() - d->s.object_id);
        for (size_t i = 0; i < count; i++) {
            const auto& p = m_partitions[d->s.object_id + i];
            buf[i] = MakeVirtualFileEntry(p.name, p.size);
        }
        d->s.object_id += count;
        *out_total_entries = count;
        R_SUCCEED();
    }
    Result GetDirectoryEntryCount(FsDir* d, s64* out_count) override {
        *out_count = m_partitions.size();
        R_SUCCEED();
    }
    void CloseDirectory(FsDir* d) override {
        std::memset(d, 0, sizeof(*d));
    }

    bool MultiThreadTransfer(s64 size, bool read) override {
        return !App::IsFileBaseEmummc();
    }

    // read only.
    Result CreateFile(const char* path, s64 size, u32 option) override { R_THROW(FsError_NotImplemented); }
    Result DeleteFile(const char* path) override { R_THROW(FsError_NotImplemented); }
    Result RenameFile(const char* old_path, const char* new_path) override { R_THROW(FsError_NotImplemented); }
    Result SetFileSize(FsFile* file, s64 size) override { R_THROW(FsError_NotImplemented); }
    Result WriteFile(FsFile* file, s64 off, const void* buf, u64 write_size, u32 option) override { R_THROW(FsError_NotImplemented); }
    Result CreateDirectory(const char* path) override { R_THROW(FsError_NotImplemented); }
    Result DeleteDirectoryRecursively(const char* path) override { R_THROW(FsError_NotImplemented); }
    Result RenameDirectory(const char* old_path, const char* new_path) override { R_THROW(FsError_NotImplemented); }

private:
    auto IsRoot(const char* path) const -> bool {
        const auto fixed = FixPath(path);
        return !fixed.s[std::strspn(fixed.s, "/")];
    }

    auto Find(const char* path) const -> const Partition* {
        const auto fixed = FixPath(path);
        const auto name = GetFileName(fixed.s);
        if (!name || !IsRootPath(fixed.s)) {
            return nullptr;
        }
        const auto it = std::ranges::find_if(m_partitions, [name](const auto& p) {
            return !strcasecmp(p.name, name);
        });
        return it == m_partitions.end() ? nullptr : &*it;
    }

    std::vector<Partition> m_partitions{};
    // libhaze reads one file from one thread at a time.
    std::array<u8, NAND_BLOCK_SIZE> m_block{};
};

auto ShowNandOption() -> option::OptionBool& {
    static option::OptionBool opt{"config", "mtp_show_nand", false};
    return opt;
}

} // namespace

std::shared_ptr<::haze::FileSystemProxyImpl> MakeFsNandProxy(const char* name, const char* display_name) {
    return std::make_shared<FsNandProxy>(name, display_name);
}

bool GetShowNand() {
    return ShowNandOption().Get();
}

void SetShowNand(bool enable) {
    if (GetShowNand() != enable) {
        ShowNandOption().Set(enable);
        if (App::GetMtpEnable()) {
            App::SetMtpEnable(false);
            App::SetMtpEnable(true);
        }
    }
}

} // namespace sphaira::haze
