// Back up an installed update to the card, delete it, and put it back later.
// The steps follow VersionForge content.c (MIT, github.com/MaxLiebe/VersionForge).
// Layout: <ROOT>/<app id>/v<version>/ holds meta.bin (ncm meta record), one <content id>.nca per
// content, and info.bin (Header + NcmContentInfo[]), which is written last: no info.bin, no backup.
#include "title_internal.hpp"

#include "i18n.hpp"
#include "ui/progress_box.hpp"
#include "yati/nx/nca.hpp"
#include "yati/nx/ncm.hpp"
#include "yati/nx/ns.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace sphaira::title {
namespace {

constexpr const char* ROOT = "/config/kefir/update_backup";
constexpr u32 MAGIC = 0x314B4255; // "UBK1"
constexpr u64 CHUNK = 1024 * 1024;

struct Header {
    u32 magic;
    u32 count;
    NcmContentMetaKey key;
    u8 storage_id;
    u8 pad[7];
};

auto BackupDir(u64 app_id, u32 version) -> fs::FsPath {
    fs::FsPath path;
    std::snprintf(path, sizeof(path), "%s/%016lX/v%u", ROOT, app_id, version);
    return path;
}

auto NcaPath(const fs::FsPath& dir, const NcmContentId& id) -> fs::FsPath {
    fs::FsPath path;
    int n = std::snprintf(path, sizeof(path), "%s/", dir.s);
    for (const auto byte : id.c) {
        n += std::snprintf(path.s + n, sizeof(path) - n, "%02x", byte);
    }
    std::snprintf(path.s + n, sizeof(path) - n, ".nca");
    return path;
}

auto NcaSize(NcmContentStorage* cs, const NcmContentInfo& info) -> u64 {
    return ncm::GetContentSize(cs, info);
}

Result WriteWhole(fs::FsNativeSd& fs, const fs::FsPath& path, const void* data, u64 size) {
    R_TRY(fs.CreateFile(path, size, 0));
    fs::File f;
    R_TRY(fs.OpenFile(path, FsOpenMode_Write, &f));
    return f.Write(0, data, size, FsWriteOption_Flush);
}

Result ReadWhole(fs::FsNativeSd& fs, const fs::FsPath& path, std::vector<u8>& out) {
    fs::File f;
    R_TRY(fs.OpenFile(path, FsOpenMode_Read, &f));
    s64 size{};
    R_TRY(f.GetSize(&size));
    R_UNLESS(size >= 0 && size < 16 * 1024 * 1024, Result_GameEmptyMetaEntries);
    out.resize(size);
    u64 read{};
    R_TRY(f.Read(0, out.data(), size, FsReadOption_None, &read));
    R_UNLESS(read == static_cast<u64>(size), Result_GameEmptyMetaEntries);
    R_SUCCEED();
}

} // namespace

bool IsHostGame(u64 app_id) {
    u64 program_id{};
    return R_SUCCEEDED(svcGetInfo(&program_id, InfoType_ProgramId, CUR_PROCESS_HANDLE, 0))
        && (program_id & ~0xFFFULL) == (app_id & ~0xFFFULL);
}

std::vector<u32> ListUpdateBackups(u64 app_id) {
    std::vector<u32> out;
    fs::FsNativeSd fs;
    fs::FsPath root;
    std::snprintf(root, sizeof(root), "%s/%016lX", ROOT, app_id);
    fs::Dir dir;
    std::vector<FsDirectoryEntry> entries;
    if (R_FAILED(fs.OpenDirectory(root, FsDirOpenMode_ReadDirs, &dir)) || R_FAILED(dir.ReadAll(entries))) {
        return out;
    }
    for (const auto& entry : entries) {
        u32 version{};
        if (std::sscanf(entry.name, "v%u", &version) != 1) {
            continue;
        }
        fs::FsPath info;
        std::snprintf(info, sizeof(info), "%s/info.bin", BackupDir(app_id, version).s);
        if (fs.FileExists(info)) {
            out.push_back(version);
        }
    }
    std::ranges::sort(out);
    return out;
}

Result BackupUpdate(const NsApplicationContentMetaStatus& status, ui::ProgressBox* pbox) {
    R_UNLESS(status.meta_type == NcmContentMetaType_Patch, Result_GameEmptyMetaEntries);

    NcmSession session{};
    R_TRY(session.Open(status.storageID));
    NcmContentMetaKey key{};
    std::vector<NcmContentInfo> infos;
    R_TRY(GetComponentContents(session.db, status, key, infos));

    u64 total{};
    for (const auto& info : infos) {
        total += NcaSize(&session.cs, info);
    }
    s64 sd_free{};
    fs::GetStorageSpaces(nullptr, nullptr, &sd_free, nullptr);
    R_UNLESS(sd_free <= 0 || static_cast<u64>(sd_free) > total + 16 * CHUNK, Result_GameMoveNotEnoughSpace);

    fs::FsNativeSd fs;
    const auto dir = BackupDir(ncm::GetAppId(key), key.version);
    fs.DeleteDirectoryRecursively(dir); // an older or half-written copy of the same version
    R_TRY(fs.CreateDirectoryRecursively(dir));

    bool complete{};
    ON_SCOPE_EXIT(if (!complete) fs.DeleteDirectoryRecursively(dir));

    std::vector<u8> buf(CHUNK);
    for (const auto& info : infos) {
        const auto size = NcaSize(&session.cs, info);
        const auto path = NcaPath(dir, info.content_id);
        R_TRY(fs.CreateFile(path, size, size > 0xFFFF0000ULL ? FsCreateOption_BigFile : 0));
        fs::File f;
        R_TRY(fs.OpenFile(path, FsOpenMode_Write, &f));
        pbox->NewTransfer(ncm::GetContentTypeStr(info.content_type));
        for (u64 off = 0; off < size;) {
            R_TRY(pbox->ShouldExitResult());
            const auto part = std::min(CHUNK, size - off);
            R_TRY(ncmContentStorageReadContentIdFile(&session.cs, buf.data(), part, &info.content_id, off));
            R_TRY(f.Write(off, buf.data(), part, FsWriteOption_None));
            off += part;
            pbox->UpdateTransfer(off, size);
        }
    }

    u64 meta_size{};
    R_TRY(ncmContentMetaDatabaseGetSize(&session.db, &meta_size, &key));
    std::vector<u8> meta(meta_size);
    R_TRY(ncmContentMetaDatabaseGet(&session.db, &key, &meta_size, meta.data(), meta.size()));
    fs::FsPath path;
    std::snprintf(path, sizeof(path), "%s/meta.bin", dir.s);
    R_TRY(WriteWhole(fs, path, meta.data(), meta.size()));

    Header header{MAGIC, static_cast<u32>(infos.size()), key, status.storageID, {}};
    std::vector<u8> index(sizeof(header) + infos.size() * sizeof(NcmContentInfo));
    std::memcpy(index.data(), &header, sizeof(header));
    std::memcpy(index.data() + sizeof(header), infos.data(), infos.size() * sizeof(NcmContentInfo));
    std::snprintf(path, sizeof(path), "%s/info.bin", dir.s);
    R_TRY(WriteWhole(fs, path, index.data(), index.size()));

    complete = true;
    log_write("[update backup] %016lX v%u: %zu ncas, %lu bytes\n", key.id, key.version, infos.size(), total);
    R_SUCCEED();
}

Result RestoreUpdate(u64 app_id, u32 version, ui::ProgressBox* pbox) {
    fs::FsNativeSd fs;
    const auto dir = BackupDir(app_id, version);
    fs::FsPath path;

    std::vector<u8> index;
    std::snprintf(path, sizeof(path), "%s/info.bin", dir.s);
    R_TRY(ReadWhole(fs, path, index));
    Header header{};
    R_UNLESS(index.size() >= sizeof(header), Result_GameEmptyMetaEntries);
    std::memcpy(&header, index.data(), sizeof(header));
    R_UNLESS(header.magic == MAGIC && header.key.type == NcmContentMetaType_Patch && header.key.id == (app_id | 0x800),
        Result_GameEmptyMetaEntries);
    R_UNLESS(index.size() == sizeof(header) + header.count * sizeof(NcmContentInfo), Result_GameEmptyMetaEntries);
    R_UNLESS(header.storage_id == NcmStorageId_BuiltInUser || header.storage_id == NcmStorageId_SdCard, Result_GameEmptyMetaEntries);
    std::vector<NcmContentInfo> infos(header.count);
    std::memcpy(infos.data(), index.data() + sizeof(header), header.count * sizeof(NcmContentInfo));

    std::vector<u8> meta;
    std::snprintf(path, sizeof(path), "%s/meta.bin", dir.s);
    R_TRY(ReadWhole(fs, path, meta));

    NcmSession session{};
    R_TRY(session.Open(header.storage_id));

    // every file is checked before the first write
    u64 total{};
    for (const auto& info : infos) {
        fs::File f;
        R_TRY(fs.OpenFile(NcaPath(dir, info.content_id), FsOpenMode_Read, &f));
        s64 size{};
        R_TRY(f.GetSize(&size));
        // an old forwarder's meta can record a wrong size: the file is what was read from the storage.
        R_UNLESS(info.content_type == NcmContentType_Meta || static_cast<u64>(size) == NcaSize(&session.cs, info), Result_GameEmptyMetaEntries);
        total += size;
    }
    s64 free_space{};
    R_TRY(ncmContentStorageGetFreeSpaceSize(&session.cs, &free_space));
    R_UNLESS(static_cast<u64>(free_space) > total, Result_GameMoveNotEnoughSpace);

    MoveRollback rollback{&session.cs, &session.db};
    std::vector<u8> buf(CHUNK);
    for (const auto& info : infos) {
        bool has{};
        R_TRY(ncmContentStorageHas(&session.cs, &has, &info.content_id));
        if (has) {
            continue;
        }
        fs::File f;
        R_TRY(fs.OpenFile(NcaPath(dir, info.content_id), FsOpenMode_Read, &f));
        s64 file_size{};
        R_TRY(f.GetSize(&file_size));
        const auto size = static_cast<u64>(file_size);

        NcmPlaceHolderId placeholder{};
        R_TRY(ncmContentStorageGeneratePlaceHolderId(&session.cs, &placeholder));
        R_TRY(ncmContentStorageCreatePlaceHolder(&session.cs, &info.content_id, &placeholder, size));
        rollback.placeholders.push_back(placeholder);

        pbox->NewTransfer(ncm::GetContentTypeStr(info.content_type));
        for (u64 off = 0; off < size;) {
            R_TRY(pbox->ShouldExitResult());
            const auto part = std::min(CHUNK, size - off);
            u64 read{};
            R_TRY(f.Read(off, buf.data(), part, FsReadOption_None, &read));
            R_UNLESS(read == part, Result_GameEmptyMetaEntries);
            R_TRY(ncmContentStorageWritePlaceHolder(&session.cs, &placeholder, off, buf.data(), part));
            off += part;
            pbox->UpdateTransfer(off, size);
        }
        R_TRY(ncmContentStorageRegister(&session.cs, &info.content_id, &placeholder));
        rollback.registered.push_back(info.content_id);
    }

    R_TRY(ncmContentMetaDatabaseSet(&session.db, &header.key, meta.data(), meta.size()));
    R_TRY(ncmContentMetaDatabaseCommit(&session.db));
    rollback.meta_key = header.key;
    rollback.has_meta = true;

    R_TRY(RepointApplicationRecord(app_id, header.key, static_cast<NcmStorageId>(header.storage_id)));
    rollback.Commit();

    if (ns::AppManager am; am) {
        ns::InvalidateApplicationControlCache(am.get(), app_id);
    }
    log_write("[update backup] %016lX v%u restored\n", header.key.id, header.key.version);
    R_SUCCEED();
}

} // namespace sphaira::title
