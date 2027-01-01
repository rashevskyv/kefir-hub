#ifdef __SWITCH2__

#include "sw2_dump.hpp"
#include "sw2_dump_internal.hpp"
#include "nup_cache.hpp"
#include "npdm_memory.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "title_info.hpp"
#include "ui/progress_box.hpp"

#include <algorithm>
#include <cstring>
#include <memory>

// Access order follows KaiDump's docs (spec only, no code taken):
// ExeFS through fsp-ldr OpenCodeFileSystem (kaiHEN gives the Hub that session).
// RomFS: OpenFileSystemWithId / WithPatch give InvalidArgument (2002-6001) on Switch 2, so the base
// is the raw data storage of its Program NCA (fsp-srv 206) and a DLC the storage by data id, read
// through their own RomFS tables. MissingExternalKey (2002-1004) gets an es license first,
// only for a copy the user asked for; the license is given back when the copy ends.
// ponytail: no update RomFS (a patch needs its base merged by fs, which only the running game gets;
// KaiDump has the same limit), no program index map (program 0 only), no DLC update. Each is logged.

namespace sphaira::sw2dump {
namespace {

constexpr u64 BufSize = 1 << 20;
constexpr auto FsType_Rom = static_cast<FsFileSystemType>(1);

std::string Hex16(u64 v) {
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016lX", v);
    return buf;
}

// the SD card on Switch 2 only takes ASCII names.
std::string AsciiTitle(const std::string& name, u64 app_id) {
    char buf[221]{};
    std::snprintf(buf, sizeof(buf), "%s", name.c_str());
    title::utilsReplaceIllegalCharacters(buf, true);
    std::string s = buf;
    while (!s.empty() && (s.back() == ' ' || s.back() == '.' || s.back() == '_')) {
        s.pop_back();
    }
    return (s.empty() ? std::string{"Title"} : s) + " [" + Hex16(app_id) + "]";
}

// the content of the given type: for a Program, the one whose id_offset is the platform's.
Result FindContent(const NsApplicationContentMetaStatus& st, u8 type, NcmContentInfo& out) {
    auto& db = title::GetNcmDb(st.storageID);
    NcmContentMetaKey key{};
    key.id = st.application_id;
    key.version = st.version;
    key.type = st.meta_type;
    key.install_type = NcmContentInstallType_Full;

    NcmContentInfo infos[32];
    s32 count{};
    R_TRY(ncmContentMetaDatabaseListContentInfo(&db, &count, infos, 32, &key, 0));

    u8 platform = 0;
    const bool has_platform = type == NcmContentType_Program
        && R_SUCCEEDED(ncmContentMetaDatabaseGetPlatform(&db, &platform, &key));
    const NcmContentInfo* first = nullptr;
    for (s32 i = 0; i < count; i++) {
        if (infos[i].content_type != type) {
            continue;
        }
        if (!first) {
            first = &infos[i];
        }
        if (has_platform && infos[i].id_offset == platform) {
            first = &infos[i];
            break;
        }
    }
    if (!first) {
        R_THROW(FsError_NotImplemented);
    }
    out = *first;
    R_SUCCEED();
}

Result ContentPath(const NsApplicationContentMetaStatus& st, const NcmContentInfo& info, char (&path)[FS_MAX_PATH]) {
    std::memset(path, 0, sizeof(path));
    return ncmContentStorageGetPath(&title::GetNcmCs(st.storageID), path, sizeof(path), &info.content_id);
}

// RegisteredLocationResolver, raw: libnx has no owner-aware register call.
struct RegLr {
    LrRegisteredLocationResolver lr{};
    bool open{};
    ~RegLr() { if (open) serviceClose(&lr.s); }
};

Result RegResolve(Service* s, u64 id, char (&out)[FS_MAX_PATH]) {
    u8 attrs[16]{};
    return serviceDispatchInOut(s, 0, id, attrs,
        .buffer_attrs = { SfBufferAttr_HipcPointer | SfBufferAttr_Out | SfBufferAttr_FixedSize },
        .buffers = { { out, FS_MAX_PATH } });
}

Result RegRegister(Service* s, u64 id, u64 owner, u8 attr, const char (&path)[FS_MAX_PATH]) {
    const struct { u64 id; u64 owner; u8 attrs[16]; } in{id, owner, {attr}};
    return serviceDispatchIn(s, 1, in,
        .buffer_attrs = { SfBufferAttr_HipcPointer | SfBufferAttr_In | SfBufferAttr_FixedSize },
        .buffers = { { path, FS_MAX_PATH } });
}

Result RegUnregister(Service* s, u64 id) {
    return serviceDispatchIn(s, 2, id);
}

// runs open; on a MissingExternalKey asks es for the license (when the part may) and runs it again.
template <typename F>
Result OpenWithLicense(Part& p, const NcmContentInfo& info, u64 app_id, F open);

// ExeFS: fsp-ldr opens the Program the registered location points at.
// An update is registered there for the open and the old entry is put back after.
Result OpenExefs(Part& p, const NsApplicationContentMetaStatus* base) {
    // the hash collector and the MTP drive may both open one: the resolver entry is shared.
    static Mutex mutex{};
    SCOPED_MUTEX(&mutex);
    NcmContentInfo info;
    R_TRY(FindContent(p.status, NcmContentType_Program, info));
    char path[FS_MAX_PATH];
    R_TRY(ContentPath(p.status, info, path));
    const auto attr = static_cast<FsContentAttributes>(info.attr & 0x0F);

    u64 runtime_id = 0;
    const Result pid_rc = ncmContentStorageGetProgramId(&title::GetNcmCs(p.status.storageID), &runtime_id, &info.content_id, attr);
    const u64 app_id = base ? base->application_id : p.status.application_id;
    if (R_FAILED(pid_rc) || !runtime_id) {
        runtime_id = app_id;
    }
    log_write("[sw2dump] exefs %016lX runtime %016lX (0x%X) path %s\n", p.status.application_id, runtime_id, pid_rc, path);

    RegLr reg;
    char old_path[FS_MAX_PATH]{};
    bool had_old = false, registered = false;
    const bool need_reg = base || runtime_id != app_id;
    const Result lr_rc = need_reg ? lrInitialize() : 0;
    ON_SCOPE_EXIT(if (need_reg && R_SUCCEEDED(lr_rc)) lrExit());
    if (need_reg) {
        Result rc = R_SUCCEEDED(lr_rc) ? lrOpenRegisteredLocationResolver(&reg.lr) : lr_rc;
        reg.open = R_SUCCEEDED(rc);
        if (reg.open) {
            const Result old_rc = RegResolve(&reg.lr.s, runtime_id, old_path);
            had_old = R_SUCCEEDED(old_rc);
            rc = RegRegister(&reg.lr.s, runtime_id, app_id, info.attr & 0x0F, path);
            registered = R_SUCCEEDED(rc);
            log_write("[sw2dump] reg lr old 0x%X register 0x%X\n", old_rc, rc);
        } else {
            log_write("[sw2dump] reg lr open 0x%X\n", rc);
        }
    }
    ON_SCOPE_EXIT(
        if (registered) {
            const Result rc = had_old ? RegRegister(&reg.lr.s, runtime_id, app_id, 0, old_path) : RegUnregister(&reg.lr.s, runtime_id);
            log_write("[sw2dump] reg lr restore 0x%X\n", rc);
        }
    );

    FsCodeInfo code_info{};
    const auto storage = static_cast<NcmStorageId>(base ? base->storageID : p.status.storageID);
    const Result rc = OpenWithLicense(p, info, app_id, [&]() {
        return fsldrOpenCodeFileSystem(&code_info, runtime_id, storage, "", attr, &p.exefs);
    });
    log_write("[sw2dump] exefs open 0x%X\n", rc);
    R_TRY(rc);
    p.has_exefs = true;
    R_SUCCEED();
}

bool MissingKey(Result rc) {
    return (rc & 0x3FFFFF) == 0x7D802; // 2002-1004 MissingExternalKey
}

// es 503 refuses until an export rights context selected the title (0x1491 / 0x691).
bool NeedsContext(Result rc) {
    const u32 v = rc & 0x3FFFFF;
    return v == 0x1491 || v == 0x691;
}

// es export rights context (2001): select the title, request all accounts, evaluate, then activate.
Result PrepareContext(Service& es, Service& ctx, u64 title_id) {
    R_TRY(serviceDispatch(&es, 2001, .out_num_objects = 1, .out_objects = &ctx));
    u8 tid[8];
    for (int i = 0; i < 8; i++) tid[i] = static_cast<u8>(title_id >> (8 * i));
    R_TRY(serviceDispatch(&ctx, 2,
        .buffer_attrs = { SfBufferAttr_HipcMapAlias | SfBufferAttr_In },
        .buffers = { { tid, sizeof(tid) } }));
    const u8 all_accounts = 1;
    u64 no_account = 0;
    R_TRY(serviceDispatchIn(&ctx, 17, all_accounts,
        .buffer_attrs = { SfBufferAttr_HipcMapAlias | SfBufferAttr_In, SfBufferAttr_HipcMapAlias | SfBufferAttr_In },
        .buffers = { { tid, sizeof(tid) }, { &no_account, sizeof(no_account) } }));
    return serviceDispatch(&ctx, 3);
}

Result LicensePrepare(Service& es, const FsRightsId& rights, u32 generation) {
    return serviceDispatch(&es, 503,
        .buffer_attrs = { SfBufferAttr_HipcMapAlias | SfBufferAttr_In, SfBufferAttr_HipcMapAlias | SfBufferAttr_In },
        .buffers = { { &rights, sizeof(rights) }, { &generation, sizeof(generation) } });
}

// es makes the content's title key known to fs, so the storage opens after a MissingExternalKey.
// The context stays open as long as the part: closing it drops the license again.
Result PrepareLicense(Part& p, const NcmContentInfo& info, u64 app_id) {
    static Mutex mutex{};
    SCOPED_MUTEX(&mutex);
    const auto& st = p.status;

    NcmRightsId rights{};
    R_TRY(ncmContentStorageGetRightsIdFromContentId(&title::GetNcmCs(st.storageID), &rights, &info.content_id,
        static_cast<FsContentAttributes>(info.attr & 0x0F)));
    Service es{};
    R_TRY(smGetService(&es, "es"));
    ON_SCOPE_EXIT(serviceClose(&es));
    Result rc = LicensePrepare(es, rights.rights_id, rights.key_generation);
    log_write("[sw2dump] license %016lX prepare 0x%X\n", st.application_id, rc);
    if (!NeedsContext(rc)) {
        return rc;
    }
    // the title in the rights id first (a digital base), then the game itself (its update, its DLC)
    u64 rights_title = 0;
    for (int i = 0; i < 8; i++) rights_title = (rights_title << 8) | rights.rights_id.c[i];
    for (const u64 tid : {rights_title, app_id}) {
        Service ctx{};
        rc = PrepareContext(es, ctx, tid);
        if (R_SUCCEEDED(rc)) {
            rc = LicensePrepare(es, rights.rights_id, rights.key_generation);
            if (R_SUCCEEDED(rc)) {
                rc = serviceDispatch(&ctx, 102);
            }
        }
        log_write("[sw2dump] license %016lX context %016lX 0x%X\n", st.application_id, tid, rc);
        if (R_SUCCEEDED(rc)) {
            p.license = ctx;
            return rc;
        }
        serviceClose(&ctx);
        if (tid == app_id) break;
    }
    return rc;
}

template <typename F>
Result OpenWithLicense(Part& p, const NcmContentInfo& info, u64 app_id, F open) {
    Result rc = open();
    if (MissingKey(rc) && p.ask_license) {
        p.ask_license = false; // the ExeFS and the RomFS of a part have the same key: one question
        const Result lrc = PrepareLicense(p, info, app_id);
        rc = open();
        log_write("[sw2dump] %016lX after license 0x%X: open 0x%X\n", p.status.application_id, lrc, rc);
    }
    return rc;
}

// reads the RomFS tables of the storage into p.rom; false when it holds no RomFS
// (a base whose data is all in its update reads as zeros).
Result LoadRomStorage(Part& p) {
    auto& rom = p.rom;
    u8 head[romfs::HeaderSize];
    R_TRY(fsStorageRead(&rom.storage, 0, head, sizeof(head)));
    R_UNLESS(romfs::ParseHeader(head, rom.header), FsError_NotImplemented);
    std::vector<u8> dirs(rom.header.dir_meta_size), files(rom.header.file_meta_size);
    R_TRY(fsStorageRead(&rom.storage, rom.header.dir_meta_off, dirs.data(), dirs.size()));
    R_TRY(fsStorageRead(&rom.storage, rom.header.file_meta_off, files.data(), files.size()));
    R_UNLESS(romfs::Parse(dirs, files, p.romfs_tree, rom.files), FsError_NotImplemented);
    R_SUCCEED();
}

Result OpenRomfs(Part& p, u64 app_id) {
    const auto& st = p.status;
    if (st.meta_type == NcmContentMetaType_Patch) {
        // the base RomFS with this update applied: refused on Switch 2 (see the top of the file),
        // but not for the game the Hub runs in the place of.
        const Result rc = fsOpenFileSystemWithPatch(&p.romfs, st.application_id & ~u64{0x800}, FsType_Rom);
        log_write("[sw2dump] romfs %016lX update open 0x%X\n", st.application_id, rc);
        if (R_SUCCEEDED(rc)) {
            p.has_romfs = true;
            R_SUCCEED();
        }
        R_TRY(OpenRunningStorage(p.rom.storage, st.application_id));
    } else {
        const bool dlc = st.meta_type == NcmContentMetaType_AddOnContent;
        NcmContentInfo info;
        R_TRY(FindContent(st, dlc ? NcmContentType_Data : NcmContentType_Program, info));
        char path[FS_MAX_PATH];
        R_TRY(ContentPath(st, info, path));
        const Result rc = OpenWithLicense(p, info, app_id, [&]() {
            return dlc ? fsOpenDataStorageByDataId(&p.rom.storage, st.application_id, static_cast<NcmStorageId>(st.storageID))
                       : title::OpenDataStorageByPath(&p.rom.storage, path, info.attr & 0x0F, FsType_Rom);
        });
        log_write("[sw2dump] romfs %016lX type %u storage 0x%X\n", st.application_id, st.meta_type, rc);
        R_TRY(rc);
    }
    if (const Result lrc = LoadRomStorage(p); R_FAILED(lrc)) {
        log_write("[sw2dump] romfs %016lX tables 0x%X\n", st.application_id, lrc);
        fsStorageClose(&p.rom.storage);
        p.romfs_tree.children.clear();
        p.rom.files.clear();
        return lrc;
    }
    p.has_romfs = p.rom_storage = true;
    R_SUCCEED();
}

bool ValidName(const char* n) {
    return n[0] && std::strcmp(n, ".") && std::strcmp(n, "..") && !std::strchr(n, '/') && !std::strchr(n, '\\');
}

// readdir order is kept: the NUP indices follow it.
Result Scan(FsFileSystem* fs, const std::string& path, nup::Node& dir, s64& total) {
    FsDir d;
    R_TRY(fsFsOpenDirectory(fs, path.c_str(), FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &d));
    ON_SCOPE_EXIT(fsDirClose(&d));
    std::vector<FsDirectoryEntry> buf(64);
    for (;;) {
        s64 n{};
        R_TRY(fsDirRead(&d, &n, buf.size(), buf.data()));
        if (!n) {
            break;
        }
        for (s64 i = 0; i < n; i++) {
            if (!ValidName(buf[i].name)) {
                continue;
            }
            nup::Node node{buf[i].name, buf[i].type == FsDirEntryType_Dir};
            if (!node.dir) {
                node.size = buf[i].file_size;
                total += node.size;
            }
            dir.children.emplace_back(std::move(node));
        }
    }
    for (auto& c : dir.children) {
        if (c.dir) {
            R_TRY(Scan(fs, path + c.name + "/", c, total));
        }
    }
    R_SUCCEED();
}

} // namespace

Result RomRead(RomStorage& rom, const std::string& path, u64 off, void* buf, u64 size) {
    const auto it = rom.files.find(path);
    R_UNLESS(it != rom.files.end(), FsError_PathNotFound);
    R_UNLESS(off + size <= it->second.size, FsError_NotImplemented);
    return fsStorageRead(&rom.storage, rom.header.data_off + it->second.offset + off, buf, size);
}

Result CopyData(Source src, const std::string& path, nup::Node& file, FsFile* out, s64 out_off, std::vector<u8>& buf, Progress& pr) {
    FsFile in{};
    if (!src.rom) {
        R_TRY(fsFsOpenFile(src.fs, path.c_str(), FsOpenMode_Read, &in));
    }
    ON_SCOPE_EXIT(if (!src.rom) fsFileClose(&in));
    Sha256Context sha;
    sha256ContextCreate(&sha);
    for (s64 off = 0; off < static_cast<s64>(file.size);) {
        if (pr.pbox && pr.pbox->ShouldExit()) {
            R_THROW(Result_TransferCancelled);
        }
        u64 read = std::min<u64>(buf.size(), file.size - off);
        if (src.rom) {
            R_TRY(RomRead(*src.rom, path, off, buf.data(), read));
        } else {
            R_TRY(fsFileRead(&in, off, buf.data(), read, FsReadOption_None, &read));
        }
        if (!read) {
            R_THROW(FsError_NotImplemented);
        }
        sha256ContextUpdate(&sha, buf.data(), read);
        if (out) {
            R_TRY(fsFileWrite(out, out_off + off, buf.data(), read, FsWriteOption_None));
        }
        off += read;
        pr.done += read;
        if (pr.pbox) {
            pr.pbox->UpdateTransfer(pr.done, pr.total);
        }
    }
    sha256ContextGetHash(&sha, file.sha.data());
    R_SUCCEED();
}

FsFileSystem* Sd() {
    return fsdevGetDeviceFileSystem("sdmc:");
}

// extracted: one file per file. Names the SD card refuses are counted, not fatal.
Result Extract(Source fs, const std::string& src, const std::string& dst, nup::Node& dir, std::vector<u8>& buf, Progress& pr, u32& refused) {
    fs::CreateDirectoryRecursively(Sd(), fs::FsPath{dst});
    for (auto& c : dir.children) {
        const auto out_path = dst + "/" + c.name;
        if (c.dir) {
            R_TRY(Extract(fs, src + c.name + "/", out_path, c, buf, pr, refused));
            continue;
        }
        pr.pbox->NewTransfer(c.name);
        fsFsDeleteFile(Sd(), out_path.c_str());
        if (R_FAILED(fsFsCreateFile(Sd(), out_path.c_str(), c.size, 0))) {
            log_write("[sw2dump] cannot create %s\n", out_path.c_str());
            refused++;
            pr.done += c.size;
            continue;
        }
        FsFile out;
        R_TRY(fsFsOpenFile(Sd(), out_path.c_str(), FsOpenMode_Write, &out));
        ON_SCOPE_EXIT(fsFileClose(&out));
        R_TRY(CopyData(fs, src + c.name, c, &out, 0, buf, pr));
    }
    R_SUCCEED();
}

Result WriteZeros(FsFile* out, s64 from, s64 to) {
    static const u8 zeros[16]{};
    for (s64 off = from; off < to; off += 16) {
        R_TRY(fsFileWrite(out, off, zeros, std::min<s64>(16, to - off), FsWriteOption_None));
    }
    R_SUCCEED();
}

nup::Hash Sha(const void* data, size_t size) {
    nup::Hash h;
    sha256CalculateHash(h.data(), data, size);
    return h;
}

Result WriteNup(std::vector<std::unique_ptr<Part>>& parts, const std::string& out_path, std::vector<u8>& buf, Progress& pr) {
    std::vector<nup::Package> pkgs;
    for (auto& p : parts) {
        pkgs.emplace_back(ToPackage(*p));
    }
    const auto layout = nup::Plan(pkgs);

    fsFsDeleteFile(Sd(), out_path.c_str());
    R_TRY(fsFsCreateFile(Sd(), out_path.c_str(), layout.file_size, 0));
    FsFile out;
    R_TRY(fsFsOpenFile(Sd(), out_path.c_str(), FsOpenMode_Write, &out));
    ON_SCOPE_EXIT(fsFileClose(&out));

    // files in index order (the same pre-order walk as Plan), so the offsets only grow.
    std::vector<Src> files;
    for (size_t i = 0; i < pkgs.size(); i++) {
        for (auto& top : pkgs[i].root.children) {
            Walk(top, top.name == "exefs" ? parts[i]->Exefs() : parts[i]->Romfs(), "/", files);
        }
    }

    s64 cur = layout.blob_offset;
    for (auto& f : files) {
        if (!f.node->size) {
            static const u8 empty{};
            sha256CalculateHash(f.node->sha.data(), &empty, 0);
            continue;
        }
        pr.pbox->NewTransfer(f.node->name);
        R_TRY(WriteZeros(&out, cur, f.node->offset));
        R_TRY(CopyData(f.src, f.path, *f.node, &out, f.node->offset, buf, pr));
        cur = f.node->offset + f.node->size;
    }

    const auto toc = nup::BuildToc(pkgs, layout);
    const auto header = nup::BuildHeader(pkgs, layout, toc, Sha);
    R_TRY(fsFileWrite(&out, 0, header.data(), header.size(), FsWriteOption_None));
    R_TRY(fsFileWrite(&out, nup::HeaderSize, toc.data(), toc.size(), FsWriteOption_None));
    R_TRY(WriteZeros(&out, nup::HeaderSize + toc.size(), layout.blob_offset));
    R_TRY(fsFileFlush(&out));
    // every file is hashed now: the MTP Games drive can serve this game without reading it first.
    for (size_t i = 0; i < pkgs.size(); i++) {
        SaveCache(parts[i]->status, pkgs[i].root);
    }
    R_SUCCEED();
}

nup::Package ToPackage(const Part& p) {
    nup::Package pkg;
    pkg.title_id = p.status.application_id;
    pkg.version = p.status.version;
    pkg.kind = p.kind;
    if (p.has_exefs) pkg.root.children.push_back(p.exefs_tree);
    if (p.has_romfs) pkg.root.children.push_back(p.romfs_tree);
    return pkg;
}

void Walk(nup::Node& dir, Source src, const std::string& path, std::vector<Src>& out) {
    for (auto& c : dir.children) {
        if (c.dir) {
            Walk(c, src, path + c.name + "/", out);
        } else {
            out.push_back({&c, src, path + c.name});
        }
    }
}

Result OpenParts(u64 app_id, const std::vector<u64>& ids, bool scan, bool license, std::vector<std::unique_ptr<Part>>& parts, Progress& pr) {
    title::MetaEntries metas;
    R_TRY(title::GetMetaEntries(app_id, metas, title::ContentFlag_All));

    const NsApplicationContentMetaStatus* base = nullptr;
    for (const auto& m : metas) {
        if (m.meta_type == NcmContentMetaType_Application) base = &m;
    }

    for (const auto& m : metas) {
        if (!ids.empty() && std::ranges::find(ids, m.application_id) == ids.end()) {
            continue;
        }
        auto p = std::make_unique<Part>();
        p->status = m;
        p->ask_license = license;
        switch (m.meta_type) {
            case NcmContentMetaType_Application: p->kind = nup::Kind_Base; p->folder = "base"; break;
            case NcmContentMetaType_Patch: p->kind = nup::Kind_Update; p->folder = "game"; break;
            case NcmContentMetaType_AddOnContent: p->kind = nup::Kind_Addon; p->folder = "dlc/" + Hex16(m.application_id) + "/0"; break;
            default:
                log_write("[sw2dump] %016lX type %u not supported yet, skipped\n", m.application_id, m.meta_type);
                continue;
        }
        if (pr.pbox) {
            pr.pbox->NewTransfer("Reading "_i18n + p->folder);
        }
        if (m.meta_type != NcmContentMetaType_AddOnContent) {
            const Result rc = OpenExefs(*p, m.meta_type == NcmContentMetaType_Patch ? base : nullptr);
            if (R_SUCCEEDED(rc) && scan) {
                R_TRY(Scan(&p->exefs, "/", p->exefs_tree, pr.total));
            }
        }
        if (R_SUCCEEDED(OpenRomfs(*p, app_id)) && scan) {
            if (p->rom_storage) {
                for (const auto& [path, f] : p->rom.files) pr.total += f.size; // the tables gave the tree
            } else {
                R_TRY(Scan(&p->romfs, "/", p->romfs_tree, pr.total));
            }
        }
        if (!p->has_exefs && !p->has_romfs) {
            log_write("[sw2dump] %016lX nothing readable, skipped\n", m.application_id);
            continue;
        }
        parts.emplace_back(std::move(p));
    }
    if (parts.empty()) {
        R_THROW(FsError_NotImplemented);
    }
    R_SUCCEED();
}

Result DumpJob(const Job& job, Format format, ui::ProgressBox* pbox, u32& refused) {
    std::vector<std::unique_ptr<Part>> parts;
    Progress pr{pbox};
    R_TRY(OpenParts(job.app_id, job.ids, true, true, parts, pr));

    std::vector<u8> buf(BufSize);
    const auto title = AsciiTitle(job.name, job.app_id);
    fs::CreateDirectoryRecursively(Sd(), fs::FsPath{"/dumps"});
    if (format == Format::Nup) {
        return WriteNup(parts, "/dumps/" + title + ".nup", buf, pr);
    }
    for (auto& p : parts) {
        const auto root = "/dumps/" + title + "/" + p->folder;
        if (p->has_exefs) R_TRY(Extract(p->Exefs(), "/", root + "/exefs", p->exefs_tree, buf, pr, refused));
        if (p->has_romfs) R_TRY(Extract(p->Romfs(), "/", root + "/romfs", p->romfs_tree, buf, pr, refused));
    }
    R_SUCCEED();
}

void Dump(std::vector<Job> jobs, Format format) {
    const bool kaihen = hosversionIsKaiHEN();
    const Result ldr_rc = fsldrInitialize();
    log_write("[sw2dump] kaiHEN %d fsldr 0x%X\n", kaihen, ldr_rc);
    if (R_FAILED(ldr_rc)) {
        App::PushErrorBox(ldr_rc, "Dump needs kaiHEN (fsp-ldr is not available)."_i18n);
        return;
    }

    auto refused = std::make_shared<u32>(0);
    App::Push<ui::ProgressBox>(0, "Dumping"_i18n, "", [jobs, format, refused](auto pbox) -> Result {
        for (const auto& job : jobs) {
            pbox->SetTitle(job.name);
            R_TRY(DumpJob(job, format, pbox, *refused));
        }
        R_SUCCEED();
    }, [refused](Result rc){
        fsldrExit();
        App::PushErrorBox(rc, "Dump failed!"_i18n);
        if (R_SUCCEEDED(rc)) {
            if (*refused) {
                App::Notify(std::to_string(*refused) + " " + "files skipped: the SD card refused their names"_i18n);
            } else {
                App::Notify("Dump successful!"_i18n);
            }
        }
    });
}

auto Memory(u64 app_id) -> npdm::Memory {
    title::MetaEntries metas;
    if (R_FAILED(title::GetMetaEntries(app_id, metas, title::ContentFlag_All))) {
        return {};
    }
    // the update's ExeFS is what runs, so its header wins over the base game's
    const NsApplicationContentMetaStatus* base = nullptr;
    const NsApplicationContentMetaStatus* patch = nullptr;
    for (const auto& m : metas) {
        if (m.meta_type == NcmContentMetaType_Application) base = &m;
        if (m.meta_type == NcmContentMetaType_Patch && (!patch || m.version > patch->version)) patch = &m;
    }
    const auto* use = patch ? patch : base;
    if (!use) {
        return {};
    }
    const Result ldr_rc = fsldrInitialize();
    if (R_FAILED(ldr_rc)) {
        return {};
    }
    ON_SCOPE_EXIT(fsldrExit());

    Part p;
    p.status = *use;
    uint8_t head[32]{};
    u64 read{};
    FsFile file;
    if (R_FAILED(OpenExefs(p, patch ? base : nullptr)) ||
        R_FAILED(fsFsOpenFile(&p.exefs, "/main.npdm", FsOpenMode_Read, &file))) {
        return {};
    }
    ON_SCOPE_EXIT(fsFileClose(&file));
    if (R_FAILED(fsFileRead(&file, 0, head, sizeof(head), FsReadOption_None, &read))) {
        return {};
    }
    return npdm::ParseMemory({head, static_cast<size_t>(read)});
}

auto MemoryText(u64 app_id) -> std::string {
    return npdm::Describe(Memory(app_id));
}

} // namespace sphaira::sw2dump

#endif // __SWITCH2__
