#ifndef __SWITCH2__
#include "launch32.hpp"
#include "launch32_plan.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "log.hpp"
#include "nro.hpp"
#include "owo_internal.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <strings.h>

namespace sphaira::launch32 {
namespace {

// Set only after publication. userAppExit runs after the C++ destructors.
std::atomic<u64> pending_id{};

struct Paths {
    fs::FsPath dir, exefs, cfg, tmp;

    explicit Paths(u64 id) {
        std::snprintf(dir.s, sizeof(dir.s), "/atmosphere/contents/%016lx", id);
        exefs = fs::AppendPath(dir, "exefs.nsp");
        std::snprintf(cfg.s, sizeof(cfg.s), "/switch/hbl32/next/%016lx.cfg", id);
        std::snprintf(tmp.s, sizeof(tmp.s), "/switch/hbl32/next/%016lx.nsp", id);
    }
};

// A fixed title ID alone does not tell us what will start after hbl32 exits.
bool ReturnsToHub() {
    if (!App::IsHbmenu()) return false;
    if (R_FAILED(romfsMountFromCurrentProcess("hub32"))) return false;
    ON_SCOPE_EXIT(romfsUnmount("hub32"));
    auto* file = std::fopen("hub32:/nextNroPath", "rb");
    if (!file) return false;
    ON_SCOPE_EXIT(std::fclose(file));
    char buf[FS_MAX_PATH]{};
    const auto len = std::fread(buf, 1, sizeof(buf), file);
    if (!len || len == sizeof(buf) || std::ferror(file)) return false;
    std::string_view path{buf, len};
    path = path.substr(0, path.find_first_of(std::string_view{"\r\n\0", 3}));
    path = Unquote(path);
    if (path.size() >= 5 && !strncasecmp(path.data(), "sdmc:", 5)) path.remove_prefix(5);
    return !strcasecmp(std::string{path}.c_str(), App::GetExePath().s);
}

auto BuildOverride(u64 id, Layout layout, std::vector<u8>& out) -> Result {
    FileEntries entries;
    NpdmPatch patch{};
    patch.tid = id;
    if (WantsFourCores(layout)) patch.core_mode = CpuCoreMode::Four;
    R_TRY(build_hbl32_exefs(entries, patch, layout));
    out = build_pfs0(entries);
    R_SUCCEED();
}

auto CheckMods(fs::FsNativeSd& sd, const Paths& paths) -> Result {
    FsDirEntryType type{};
    const auto rc = sd.GetEntryType(paths.exefs, &type);
    R_UNLESS(R_FAILED(rc), Result_Nro32OverrideExists);
    if (rc != FsError_PathNotFound) return rc;

    const auto loose = fs::AppendPath(paths.dir, "exefs");
    const auto status = sd.GetEntryType(loose, &type);
    if (status != FsError_PathNotFound) {
        R_TRY(status);
        R_UNLESS(type == FsDirEntryType_Dir, Result_Nro32OverrideExists);
        s64 files{}, dirs{};
        R_TRY(sd.DirGetEntryCount(loose, &files, &dirs));
        R_UNLESS(!files && !dirs, Result_Nro32OverrideExists);
    }
    R_SUCCEED();
}

// Exclusive create: never truncate a previous launch or a concurrent writer's file.
auto WriteNew(fs::FsNativeSd& sd, const fs::FsPath& path, std::span<const u8> data, bool& created) -> Result {
    R_TRY(fsFsCreateFile(&sd.m_fs, path, data.size(), 0));
    created = true;
    fs::File file;
    R_TRY(sd.OpenFile(path, FsOpenMode_Write, &file));
    return file.Write(0, data.data(), data.size(), FsWriteOption_Flush);
}

bool Remove(fs::FsNativeSd& sd, const fs::FsPath& path) {
    const auto rc = sd.DeleteFile(path);
    return R_SUCCEEDED(rc) || rc == FsError_PathNotFound;
}

// Until rename the temporary file proves that any existing exefs.nsp is unrelated.
// After rename keep the cfg until the override is gone, so hbl32 can still run.
void Discard(fs::FsNativeSd& sd, const Paths& paths, bool have_cfg) {
    if (!have_cfg || Remove(sd, paths.cfg)) Remove(sd, paths.tmp);
}

void Unpublish(fs::FsNativeSd& sd, const Paths& paths) {
    if (!Remove(sd, paths.exefs)) return;
    Remove(sd, paths.cfg);
    sd.DeleteDirectory(paths.dir); // only succeeds when empty
}

auto Publish(fs::FsNativeSd& sd, const Paths& paths, const std::vector<u8>& nsp, const std::string& cfg) -> Result {
    R_TRY(CheckMods(sd, paths));
    R_TRY(sd.CreateDirectoryRecursively("/switch/hbl32/next"));
    FsDirEntryType type{};
    const auto cfg_status = sd.GetEntryType(paths.cfg, &type);
    if (R_SUCCEEDED(cfg_status)) return FsError_PathAlreadyExists;
    if (cfg_status != FsError_PathNotFound) return cfg_status;
    bool tmp_created{}, cfg_created{}, new_dir{};
    ON_SCOPE_EXIT(if (tmp_created) {
        Discard(sd, paths, cfg_created);
        if (new_dir) sd.DeleteDirectory(paths.dir);
    });
    R_TRY(WriteNew(sd, paths.tmp, nsp, tmp_created));
    R_TRY(WriteNew(sd, paths.cfg, {reinterpret_cast<const u8*>(cfg.data()), cfg.size()}, cfg_created));
    R_TRY(sd.CreateDirectoryRecursively("/atmosphere/contents"));
    const auto mkdir_rc = fsFsCreateDirectory(&sd.m_fs, paths.dir);
    if (R_FAILED(mkdir_rc) && mkdir_rc != FsError_PathAlreadyExists) return mkdir_rc;
    new_dir = R_SUCCEEDED(mkdir_rc);
    R_TRY(sd.Commit());
    R_TRY(CheckMods(sd, paths));

    // Fs::RenameFile combines rename and commit. We must know which one failed.
    const auto rc = fsFsRenameFile(&sd.m_fs, paths.tmp, paths.exefs);
    if (R_FAILED(rc)) return rc == FsError_PathAlreadyExists ? Result_Nro32OverrideExists : rc;
    tmp_created = false;
    const auto commit = sd.Commit();
    if (R_FAILED(commit)) Unpublish(sd, paths);
    return commit;
}

auto ReadBounded(fs::FsNativeSd& sd, const fs::FsPath& path, size_t limit, std::vector<u8>& buf) -> Result {
    fs::File file;
    R_TRY(sd.OpenFile(path, FsOpenMode_Read, &file));
    s64 size{};
    R_TRY(file.GetSize(&size));
    R_UNLESS(size > 0 && static_cast<u64>(size) <= limit, Result_NroBadSize);
    buf.resize(size);
    u64 read{};
    R_TRY(file.Read(0, buf.data(), buf.size(), FsReadOption_None, &read));
    R_UNLESS(read == buf.size(), Result_NroBadSize);
    R_SUCCEED();
}

// The NRO of an interrupted start may be gone, and its layout with it: compare with the override of each layout.
bool IsOurs(fs::FsNativeSd& sd, u64 id, const fs::FsPath& path, auto&& same) {
    return std::ranges::any_of(LAYOUTS, [&](Layout layout) {
        std::vector<u8> expected, buf;
        return R_SUCCEEDED(BuildOverride(id, layout, expected)) &&
            R_SUCCEEDED(ReadBounded(sd, path, expected.size(), buf)) && same(buf, expected);
    });
}

} // namespace

auto ReadLayout(const fs::FsPath& path) -> Layout {
    fs::FsNativeSd sd;
    fs::File file;
    struct { NroStart start; NroHeader header; } nro{};
    u8 mod0[MOD0_HEADER_SIZE + MOD0_RECORDS * MOD0_RECORD_SIZE]{};
    u64 read{};
    if (R_FAILED(sd.OpenFile(path, FsOpenMode_Read, &file)) ||
        R_FAILED(file.Read(0, &nro, sizeof(nro), FsReadOption_None, &read)) || read != sizeof(nro) ||
        nro.header.magic != NROHEADER_MAGIC || !IsArm32(nro.start.unused) ||
        R_FAILED(file.Read(nro.start.mod_offset, mod0, sizeof(mod0), FsReadOption_None, &read))) {
        return Layout::None;
    }
    return ParseLayout({mod0, static_cast<size_t>(read)});
}

auto Prepare(const std::string& path, const std::string& argv) -> Result {
    u64 id{};
    R_TRY(svcGetInfo(&id, InfoType_ProgramId, CUR_PROCESS_HANDLE, 0));
    const auto src = Classify(App::IsApplication(), id);
    R_UNLESS(src == Source::Game || (src == Source::Hub && ReturnsToHub()), Result_Nro32NeedsForwarder);
    const auto cfg = MakeConfig(src, path, argv, FS_MAX_PATH);
    R_UNLESS(!cfg.empty(), Result_OwoBadArgs);
    const auto layout = ReadLayout(nro_normalise_path(path));
    std::vector<u8> nsp;
    R_TRY(BuildOverride(id, layout, nsp));
    fs::FsNativeSd sd;
    R_TRY(Publish(sd, Paths{id}, nsp, cfg));
    pending_id = id;
    log_write("[hbl32] prepared one start over %016lx as %s\n", id, NpdmName(layout));
    R_SUCCEED();
}

void Cleanup() {
    u64 id{};
    if (R_FAILED(svcGetInfo(&id, InfoType_ProgramId, CUR_PROCESS_HANDLE, 0))) return;
    const auto src = Classify(App::IsApplication(), id);
    if (src == Source::Unsupported) return;

    const Paths paths{id};
    fs::FsNativeSd sd;
    FsDirEntryType type{};
    const auto tmp = sd.GetEntryType(paths.tmp, &type);
    if (R_FAILED(tmp) && tmp != FsError_PathNotFound) return;
    std::vector<u8> buf;
    const auto cfg_rc = ReadBounded(sd, paths.cfg, FS_MAX_PATH + 2048 + 16, buf);
    const bool valid_cfg = R_SUCCEEDED(cfg_rc) &&
        MatchesConfig(src, {reinterpret_cast<const char*>(buf.data()), buf.size()}, FS_MAX_PATH);
    if (R_SUCCEEDED(tmp)) {
        // A rename has not taken place. Never touch the title directory in this case.
        if (type != FsDirEntryType_File) return;
        if (R_FAILED(cfg_rc) && cfg_rc != FsError_PathNotFound) return;
        const bool partial_cfg = R_SUCCEEDED(cfg_rc) && buf.back() == 0;
        if (!IsOurs(sd, id, paths.tmp, [](const auto& a, const auto& b) { return IsStagedCopy(a, b); })) return;
        Discard(sd, paths, valid_cfg || partial_cfg);
        return;
    }
    if (!valid_cfg) return;

    // A mod might have replaced our override since the interrupted launch.
    if (sd.GetEntryType(paths.exefs, &type) == FsError_PathNotFound ||
        IsOurs(sd, id, paths.exefs, [](const auto& a, const auto& b) { return a == b; })) {
        log_write("[hbl32] removing interrupted launch over %016lx\n", id);
        Unpublish(sd, paths);
    }
}

void Finish() {
    const auto id = pending_id.exchange(0);
    if (!id) return;
    const auto rc = appletRequestLaunchApplication(0, nullptr);
    if (R_FAILED(rc)) {
        log_write_error("[hbl32] restart failed for %016lx: 0x%X", id, rc);
        fs::FsNativeSd sd;
        Unpublish(sd, Paths{id});
        return;
    }
    // Ask for the restart while locked. Let HOS end this process after unlock.
    appletUnlockExit();
    svcSleepThread(5'000'000'000ULL);
    svcExitProcess();
}

} // namespace sphaira::launch32
#endif
