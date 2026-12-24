// Card work of OpenPak: hosts block, patch files, exosphere.ini and system_settings.ini. Rules: openpak_plan.hpp.
#include "openpak_apply.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "hats_version.hpp"
#include "log.hpp"
#include "openpak_certs.hpp"
#include "openpak_patches.hpp"
#include "option.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <mutex>
#include <optional>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace sphaira::openpak {

namespace {

using namespace ui::menu::settings::detail;

constexpr const char* HOSTS_EMU = "/atmosphere/hosts/emummc.txt";
constexpr const char* HOSTS_SYS = "/atmosphere/hosts/sysmmc.txt";
constexpr const char* HOSTS_DEFAULT = "/atmosphere/hosts/default.txt"; // dns_mitm reads it when the other is absent
constexpr const char* SETTINGS_INI = "/atmosphere/config/system_settings.ini";
constexpr const char* EXOSPHERE_INI = "/exosphere.ini";
constexpr const char* SEMISTOCK_BACKUP = "/config/semistock/emummc.ini.bkp";
constexpr const char* PATCH_ROOTS[] = {"atmosphere/exefs_patches/", "atmosphere/nro_patches/"};
constexpr const char* ROMFS_SD = "romfs:/openpak/sd/"; // the Hub's own copy of the patch files
constexpr u64 SSL_PROGRAM_ID = 0x0100000000000024;

option::OptionBool g_emu{"openpak", "emu_enabled", false};
option::OptionBool g_sys{"openpak", "sysnand_enabled", false};
option::OptionString g_patches_tag{"openpak", "patches_tag", ""}; // tag of the patch files on the card
std::atomic<bool> g_restart_needed{false};
std::atomic<int> g_ssl_state{-1}; // SslState, read once per run: the firmware does not change while the Hub runs
std::mutex g_mutex;               // Reconcile runs at start, from the settings page and after a refresh

auto ReadHosts(const char* path) -> std::optional<std::string> {
    if (!fs::FileExists(path)) {
        return std::nullopt;
    }
    return ReadTextFile(path);
}

// temp file + rename, so a crash cannot leave a half written hosts file
auto WriteText(const char* path, const std::string& text) -> Result {
    R_TRY(EnsureParentDirectory(path));
    const auto tmp = std::string{path} + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) {
        R_THROW(fsdevGetLastResult());
    }
    const bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
    std::fclose(f);
    R_UNLESS(ok, MAKERESULT(Module_Libnx, LibnxError_IoError));
    std::remove(path); // FAT: rename does not replace
    R_UNLESS(!std::rename(tmp.c_str(), path), MAKERESULT(Module_Libnx, LibnxError_IoError));
    R_SUCCEED();
}

// An ini key as `value` text; writes only when it differs.
auto EnsureIni(const char* path, const char* section, const char* key, const char* value, bool& changed) -> Result {
    if (IniValueEquals(path, section, key, value)) {
        R_SUCCEED();
    }
    R_TRY(SetIniValue(path, section, key, value));
    changed = true;
    R_SUCCEED();
}

// What dns_mitm would read now for this MMC, as the base of our block.
auto HostsBase(const char* path) -> std::string {
    if (const auto own = ReadHosts(path)) {
        return *own;
    }
    // a new emummc.txt / sysmmc.txt replaces default.txt, so the user's lines there come along
    return Revert(ReadHosts(HOSTS_DEFAULT).value_or(""));
}

auto StateOf(const char* path, const Network& net) -> FileState {
    const auto text = ReadHosts(path).value_or("");
    if (!HasBlock(text)) {
        return FileState::Off;
    }
    return !net.rules.empty() && Apply(text, net.rules, net.server, KefirReady()) == text ? FileState::Current : FileState::Stale;
}

auto WriteBlock(const char* path, const Network& net) -> Result {
    const auto out = Apply(HostsBase(path), net.rules, net.server, KefirReady());
    R_UNLESS(!out.empty(), MAKERESULT(Module_Libnx, LibnxError_BadInput)); // too big for Atmosphere
    return WriteText(path, out);
}

auto RemoveBlock(const char* path) -> Result {
    const auto rest = Revert(ReadHosts(path).value_or(""));
    // a file that only repeats default.txt is the one WriteBlock made: take it away
    if (IsBlank(rest) || rest == Revert(ReadHosts(HOSTS_DEFAULT).value_or(""))) {
        return DeletePath(path);
    }
    return WriteText(path, rest);
}

auto ListDir(const char* path) -> std::vector<std::string> {
    std::vector<std::string> names;
    if (auto* d = opendir(path)) {
        while (const auto* e = readdir(d)) {
            const std::string name = e->d_name;
            if (name != "." && name != "..") {
                names.push_back(name);
            }
        }
        closedir(d);
    }
    return names;
}

// openpak_* folders on the card under one patch root.
auto OurFolders(const char* root) -> std::vector<std::string> {
    std::vector<std::string> out;
    for (auto& name : ListDir(("/" + std::string{root}).c_str())) {
        if (name.rfind(kPatchPrefix, 0) == 0) {
            out.push_back(std::move(name));
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

auto IsInPatchRoot(std::string_view path) -> bool {
    for (const auto* root : PATCH_ROOTS) {
        if (path.rfind(root, 0) == 0) {
            return true;
        }
    }
    return false;
}

auto FileSizeIs(const std::string& path, unsigned size) -> bool {
    struct stat st{};
    return stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode) && static_cast<unsigned>(st.st_size) == size;
}

auto PatchesPresent() -> bool {
    for (const auto* root : PATCH_ROOTS) {
        if (!OurFolders(root).empty()) {
            return true;
        }
    }
    for (const auto& f : kPatchFiles) { // the browser CA bundles, also the ones Semi-stock brought back
        if (!IsInPatchRoot(f.path) && FileSizeIs("/" + std::string{f.path}, f.size)) {
            return true;
        }
    }
    return !g_patches_tag.Get().empty();
}

// The files of this Hub, nothing more in the openpak_* folders, written for this tag.
auto PatchesCurrent() -> bool {
    if (g_patches_tag.Get() != kPinnedTag) {
        return false;
    }
    for (const auto* root : PATCH_ROOTS) {
        if (OurFolders(root) != ShippedFolders(root)) {
            return false;
        }
    }
    for (const auto& f : kPatchFiles) {
        if (!FileSizeIs("/" + std::string{f.path}, f.size)) {
            return false;
        }
    }
    return true;
}

auto RemovePatches() -> Result {
    // the CA bundle paths are shared with other tools: ours by the tag, or by the size of the file
    const bool wrote_bundles = !g_patches_tag.Get().empty();
    for (const auto* root : PATCH_ROOTS) {
        for (const auto& name : OurFolders(root)) {
            R_TRY(DeletePath("/" + std::string{root} + name));
        }
    }
    std::vector<std::string> dirs;
    for (const auto& f : kPatchFiles) {
        if (IsInPatchRoot(f.path)) {
            continue;
        }
        const auto path = "/" + std::string{f.path};
        if (!wrote_bundles && !FileSizeIs(path, f.size)) {
            continue;
        }
        R_TRY(DeletePath(path));
        for (auto d = ParentPath(path); d.size() > std::strlen("/atmosphere/contents/"); d = ParentPath(d)) {
            dirs.push_back(d);
        }
    }
    // the browser cert folders, deepest first; rmdir keeps a folder that still holds a file of someone else
    std::sort(dirs.begin(), dirs.end(), [](const auto& a, const auto& b) { return a.size() > b.size(); });
    for (const auto& d : dirs) {
        rmdir(d.c_str());
    }
    g_patches_tag.Set("");
    R_SUCCEED();
}

auto InstallPatches() -> Result {
    // the Hub mounts its romfs only around a read; without this every copy failed (a stale fsdev error: PathNotFound)
    const bool romfs = R_SUCCEEDED(romfsInit());
    ON_SCOPE_EXIT(if (romfs) { romfsExit(); });
    R_TRY(RemovePatches()); // also drops openpak_* folders that a newer release no longer has
    for (const auto& f : kPatchFiles) {
        R_TRY(CopyFileSimple(ROMFS_SD + std::string{f.path}, "/" + std::string{f.path}));
    }
    g_patches_tag.Set(kPinnedTag);
    log_write("[openpak] patch files of %s written (%zu)\n", kPinnedTag, std::size(kPatchFiles));
    R_SUCCEED();
}

auto ReadBytes(const std::string& path) -> Bytes {
    const auto text = ReadTextFile(path);
    return {text.begin(), text.end()};
}

// The OpenPak CA from the Hub's own copy of the browser bundle.
auto ReadCa() -> Bytes {
    const bool romfs = R_SUCCEEDED(romfsInit());
    ON_SCOPE_EXIT(if (romfs) { romfsExit(); });
    for (const auto& f : kPatchFiles) {
        if (!IsInPatchRoot(f.path)) {
            return PemToDer(ReadTextFile(ROMFS_SD + std::string{f.path})).value_or(Bytes{});
        }
    }
    return {};
}

auto FirmwareStamp() -> std::string {
    return std::to_string(hosversionGet());
}

auto ReadCertState() -> CertState {
    if (!fs::FileExists(kCertStoreFile)) {
        return CertState::Absent;
    }
    if (!StoreHasCa(ReadBytes(kCertStoreFile), ReadCa())) {
        return CertState::Foreign;
    }
    return ReadTextFile(kCertStampFile) == FirmwareStamp() ? CertState::Current : CertState::Stale;
}

auto RemoveCertStore() -> Result {
    R_TRY(DeletePath(kCertStoreFile));
    DeletePath(kCertStampFile);
    // ams_mitm keeps its romfs_metadata.bin open while the store is live: it may stay, the next build replaces it
    DeletePath("/atmosphere/contents/0100000000000800/romfs_metadata.bin");
    rmdir("/atmosphere/contents/0100000000000800/romfs");
    rmdir("/atmosphere/contents/0100000000000800");
    R_SUCCEED();
}

// False when nothing was written: the games that need the store do not connect yet, the rest works.
auto WriteCertStore() -> bool {
    // Atmosphere shows the card file here too, and one removed on this boot can no longer be read: then there is no
    // original to start from, and the next start of the console brings it back.
    if (const auto rc = romfsMountFromDataArchive(0x0100000000000800, NcmStorageId_BuiltInSystem, "certstore"); R_FAILED(rc)) {
        log_write("[openpak] system certificate store not mounted: 0x%X\n", rc);
        return false;
    }
    const auto source = ReadBytes("certstore:/ssl_TrustedCerts.bdf");
    romfsUnmount("certstore");
    const auto ca = ReadCa();
    const auto store = BuildStore(source, ca);
    if (store.empty()) {
        log_write("[openpak] system certificate store not usable (%zu bytes); after a restart it is tried again\n", source.size());
        return false;
    }
    // ssl reads this file at boot: a damaged one must never get the live name
    const auto next = std::string{kCertStampFile} + ".new";
    if (R_FAILED(WriteText(next.c_str(), {store.begin(), store.end()})) || ReadBytes(next) != store ||
        R_FAILED(WriteText(kCertStampFile, FirmwareStamp())) || R_FAILED(MovePath(next, kCertStoreFile))) {
        log_write("[openpak] certificate store not written\n");
        DeletePath(next);
        return false;
    }
    log_write("[openpak] certificate store written (%zu bytes)\n", store.size());
    return true;
}

enum class SslState { Unknown, Patched, NotPatched };

// Build IDs of the modules of the running ssl process (pm:dmnt + ldr:dmnt). Empty when either call fails.
auto SslModules() -> std::vector<BuildId> {
    std::vector<BuildId> out;
    if (R_FAILED(pmdmntInitialize())) {
        return out;
    }
    u64 pid{};
    const auto rc = pmdmntGetProcessId(&pid, SSL_PROGRAM_ID);
    pmdmntExit();
    if (R_FAILED(rc) || R_FAILED(ldrDmntInitialize())) {
        return out;
    }
    ON_SCOPE_EXIT(ldrDmntExit());
    LoaderModuleInfo mods[8]{};
    s32 count{};
    if (R_SUCCEEDED(ldrDmntGetProcessModuleInfo(pid, mods, std::size(mods), &count))) {
        for (s32 i = 0; i < count; i++) {
            BuildId id;
            std::memcpy(id.data(), mods[i].build_id, id.size());
            out.push_back(id);
        }
    }
    return out;
}

auto ReadSslState() -> SslState {
    const auto mods = SslModules();
    if (mods.empty()) {
        log_write("[openpak] ssl build id not readable; the firmware check is skipped\n");
        return SslState::Unknown;
    }
    const bool ok = SslPatched(mods);
    log_write("[openpak] ssl %s: %s\n", BuildIdHex(mods.front()).c_str(), ok ? "patch found" : "no patch in this Hub");
    return ok ? SslState::Patched : SslState::NotPatched;
}

} // namespace

auto EmuEnabled() -> bool { return kEnabled && g_emu.Get(); }
void SetEmuEnabled(bool enabled) { g_emu.Set(enabled); }
auto SysEnabled() -> bool { return kEnabled && g_sys.Get(); }
void SetSysEnabled(bool enabled) { g_sys.Set(enabled); }

auto RestartNeeded() -> bool { return g_restart_needed.load(); }

auto KefirReady() -> bool { return KefirReady(hats::getKefirVersion()); }

auto OpenPakCa() -> std::vector<u8> { return ReadCa(); }

auto CertStoreState() -> CertState { return ReadCertState(); }

auto CurrentMode() -> Mode {
    if (App::IsEmummc()) {
        return Mode::EmuMMC;
    }
    return fs::FileExists(SEMISTOCK_BACKUP) ? Mode::SemiStock : Mode::Other;
}

auto FirmwareOk() -> bool {
    if (FirmwareTooOld(hosversionGet())) {
        return false;
    }
    auto state = g_ssl_state.load();
    if (state < 0) {
        state = static_cast<int>(ReadSslState());
        g_ssl_state = state;
    }
    return static_cast<SslState>(state) != SslState::NotPatched;
}

auto SslBuildIdText() -> std::string {
    const auto mods = SslModules();
    return mods.empty() ? std::string{} : BuildIdHex(mods.front());
}

auto Active() -> bool {
    if (!kEnabled || !FirmwareOk()) {
        return false;
    }
    switch (CurrentMode()) {
        case Mode::EmuMMC: return EmuEnabled();
        case Mode::SemiStock: return SysEnabled();
        case Mode::Other: break;
    }
    return false;
}

auto Reconcile(bool& changed) -> Result {
    // never touched in the Hub: leave the card alone, OpenPak Switch Patcher may have set it up
    if (!kEnabled || (!g_emu.IsStored() && !g_sys.IsStored())) {
        R_SUCCEED();
    }
    std::scoped_lock lock{g_mutex};
    const auto net = LoadNetwork();

    Inputs in;
    in.mode = CurrentMode();
    in.firmware_ok = FirmwareOk();
    in.have_rules = !net.rules.empty();
    if (in.mode == Mode::EmuMMC && SysEnabled()) {
        SetSysEnabled(false); // the sysNAND option exists in Semi-stock only
    }
    in.emu_enabled = EmuEnabled();
    in.sys_enabled = SysEnabled();
    in.emu_file = StateOf(HOSTS_EMU, net);
    in.sys_file = StateOf(HOSTS_SYS, net);
    in.patches_present = PatchesPresent();
    in.patches_current = in.patches_present && PatchesCurrent();
    in.kefir_ready = KefirReady();
    in.certs = ReadCertState();

    for (const auto step : MakePlan(in)) {
        switch (step) {
            case Step::WriteEmuHosts: R_TRY(WriteBlock(HOSTS_EMU, net)); changed = true; break;
            case Step::WriteSysHosts: R_TRY(WriteBlock(HOSTS_SYS, net)); changed = true; break;
            case Step::RemoveEmuHosts: R_TRY(RemoveBlock(HOSTS_EMU)); changed = true; break;
            case Step::RemoveSysHosts: R_TRY(RemoveBlock(HOSTS_SYS)); changed = true; break;
            case Step::BlankProdinfoEmu0: R_TRY(EnsureIni(EXOSPHERE_INI, "exosphere", "blank_prodinfo_emummc", "0", changed)); break;
            case Step::BlankProdinfoEmu1: R_TRY(EnsureIni(EXOSPHERE_INI, "exosphere", "blank_prodinfo_emummc", "1", changed)); break;
            case Step::BlankProdinfoSys0: R_TRY(EnsureIni(EXOSPHERE_INI, "exosphere", "blank_prodinfo_sysmmc", "0", changed)); break;
            case Step::DnsMitmOn: R_TRY(EnsureIni(SETTINGS_INI, "atmosphere", "enable_dns_mitm", "u8!0x1", changed)); break;
            case Step::InstallPatches: R_TRY(InstallPatches()); changed = true; break;
            case Step::RemovePatches: R_TRY(RemovePatches()); changed = true; break;
            case Step::WriteCertStore: changed |= WriteCertStore(); break;
            case Step::RemoveCertStore: R_TRY(RemoveCertStore()); changed = true; break;
        }
    }
    if (changed) {
        g_restart_needed = true;
        fsdevCommitDevice("sdmc");
        log_write("[openpak] card updated; restart needed (mode %d, firmware ok %d)\n", static_cast<int>(in.mode), in.firmware_ok);
    }
    R_SUCCEED();
}

} // namespace sphaira::openpak
