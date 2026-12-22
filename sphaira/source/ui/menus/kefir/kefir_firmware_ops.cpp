#include "ui/menus/kefir/kefir_firmware.hpp"
#include "app.hpp"
#include "ui/progress_box.hpp"
#include "utils/utils.hpp"
#include "i18n.hpp"
#include "log.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <malloc.h>
#include <string>
#include <string_view>
#include <vector>
#include <switch.h>

namespace sphaira::ui::menu::kefir {
namespace detail {

constexpr const char* FIRMWARE_DEST = "/firmware";
constexpr const char* FIRMWARE_ZIP = "/config/kefir-updater/firmware.zip";

namespace {

auto ReadRomfsTe(const char* romfs_path, std::string& out, Result* err = nullptr) -> bool {
    const auto read = [&]() {
        std::vector<u8> bytes;
        if (R_FAILED(fs::read_entire_file(romfs_path, bytes)) || bytes.empty() || bytes.size() > 1024 * 1024) {
            return false;
        }
        out.assign(reinterpret_cast<const char*>(bytes.data()), bytes.size());
        return true;
    };

    if (read()) {
        return true;
    }
    const Result rc = romfsInit();
    if (R_FAILED(rc)) {
        if (err) {
            *err = rc;
        }
        return false;
    }
    ON_SCOPE_EXIT(romfsExit());
    if (!read()) {
        if (err) {
            *err = FsError_PathNotFound;
        }
        return false;
    }
    return true;
}

constexpr const char* FIRMWARE_CLEANUP_PATHS[]{
    // Custom Themes (qlaunch, user page, settings/controllers, uLoader sysmodule)
    "/atmosphere/contents/0100000000001000",
    "/atmosphere/contents/0100000000001013",
    "/atmosphere/contents/0100000000001007",
    "/atmosphere/contents/00FF007468656D65",
    // OpenPak certificate store: a copy of the store of the old firmware. The Hub writes a new one after the update.
    "/atmosphere/contents/0100000000000800/romfs/ssl_TrustedCerts.bdf",
    // System Translations
    "/atmosphere/contents/0100000000000803",
    "/atmosphere/contents/010000000000080B",
    "/atmosphere/contents/010000000000080C",
    "/atmosphere/contents/0100000000000811",
    "/atmosphere/contents/0100000000001001",
    "/atmosphere/contents/0100000000001002",
    "/atmosphere/contents/0100000000001003",
    "/atmosphere/contents/0100000000001004",
    "/atmosphere/contents/0100000000001005",
    "/atmosphere/contents/0100000000001006",
    "/atmosphere/contents/0100000000001008",
    "/atmosphere/contents/0100000000001009",
    "/atmosphere/contents/010000000000100D",
    "/atmosphere/contents/0100000000001012",
    "/atmosphere/contents/0100000000001015",
};

auto IsDowngradeStartupScript(fs::FsNativeSd& sd, const char* path = "/startup.te") -> bool {
    if (!sd.FileExists(path)) {
        return false;
    }
    std::vector<u8> bytes;
    if (R_FAILED(sd.read_entire_file(path, bytes)) || bytes.empty()) {
        return false;
    }
    std::string_view content(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    return content.find("downgrade_fix.te") != std::string_view::npos ||
           content.find("8000000000000073") != std::string_view::npos;
}

} // namespace

auto CleanThemesAndTranslations(fs::FsNativeSd& sd) -> bool {
    bool ok = true;
    for (const auto* path : FIRMWARE_CLEANUP_PATHS) {
        const fs::FsPath p{path};
        if (sd.DirExists(p)) {
            (void)sd.DeleteDirectoryRecursively(p);
        }
        if (sd.FileExists(p)) {
            (void)sd.DeleteFile(p);
        }
        if (sd.DirExists(p) || sd.FileExists(p)) {
            log_write("CleanThemesAndTranslations: path remains: %s\n", path);
            ok = false;
        }
    }
    return ok;
}

auto CleanThemesAndTranslations() -> bool {
    fs::FsNativeSd sd;
    if (R_FAILED(sd.GetFsOpenResult())) {
        return false;
    }
    const bool ok = CleanThemesAndTranslations(sd);
    fsdevCommitDevice("sdmc");
    if (R_FAILED(sd.Commit())) {
        return false;
    }
    return ok;
}

auto IsDowngradeFixAvailable() -> bool {
    return true;
}

auto StageDowngradeFix(bool is_emummc, DowngradeFixResult* out, bool arm_startup) -> bool {
    if (out) {
        *out = {};
        out->attempted = true;
    }

    std::string script;
    Result romfs_err = 0;
    if (!ReadRomfsTe("romfs:/tegra/downgrade_fix.te", script, &romfs_err)) {
        if (R_FAILED(romfs_err) && romfs_err != FsError_PathNotFound) {
            log_write("StageDowngradeFix: romfsInit failed (0x%x)\n", romfs_err);
        } else {
            log_write("StageDowngradeFix: failed to read romfs:/tegra/downgrade_fix.te\n");
        }
        if (out) {
            out->rc = R_FAILED(romfs_err) ? romfs_err : static_cast<Result>(FsError_PathNotFound);
        }
        return false;
    }

    const std::string target = is_emummc ? "emu" : "sys";

    fs::FsNativeSd sd;
    if (const auto rc = sd.GetFsOpenResult(); R_FAILED(rc)) {
        if (out) {
            out->rc = rc;
        }
        return false;
    }

    // Any startup script is an already-pending one-shot workflow. Do not replace it.
    if (sd.FileExists("/startup.te")) {
        log_write("StageDowngradeFix: /startup.te already exists; refusing to overwrite\n");
        if (out) {
            out->rc = FsError_PathAlreadyExists;
        }
        return false;
    }

    // Validate the payload before creating any staged state.
    fs::FsPath te_bin;
    if (!utils::ensureTegraExplorerPayload(te_bin)) {
        log_write("StageDowngradeFix: ensureTegraExplorerPayload failed\n");
        if (out) {
            out->rc = FsError_FileNotFound;
        }
        return false;
    }

    // 1. Stage to /TegraExplorer/scripts/downgrade_fix.te
    std::vector<u8> script_bytes(script.begin(), script.end());
    if (const auto rc = sd.CreateDirectoryRecursively("/TegraExplorer/scripts"); R_FAILED(rc)) {
        log_write("StageDowngradeFix: failed to create /TegraExplorer/scripts (0x%x)\n", rc);
        if (out) {
            out->rc = rc;
        }
        return false;
    }
    if (const auto rc = sd.write_entire_file("/TegraExplorer/scripts/downgrade_fix.te", script_bytes); R_FAILED(rc)) {
        log_write("StageDowngradeFix: failed to write /TegraExplorer/scripts/downgrade_fix.te (0x%x)\n", rc);
        DisarmDowngradeFix();
        if (out) {
            out->rc = rc;
        }
        return false;
    }

    // 2. Write target flag /config/kefir/downgrade_nand
    if (const auto rc = sd.CreateDirectoryRecursively("/config/kefir"); R_FAILED(rc)) {
        log_write("StageDowngradeFix: failed to create /config/kefir (0x%x)\n", rc);
        DisarmDowngradeFix();
        if (out) {
            out->rc = rc;
        }
        return false;
    }
    std::vector<u8> target_bytes(target.begin(), target.end());
    if (const auto rc = sd.write_entire_file("/config/kefir/downgrade_nand", target_bytes); R_FAILED(rc)) {
        log_write("StageDowngradeFix: failed to write /config/kefir/downgrade_nand (0x%x)\n", rc);
        DisarmDowngradeFix();
        if (out) {
            out->rc = rc;
        }
        return false;
    }

    // 3. Arm /startup.te only if requested (e.g. standalone apply flow)
    if (arm_startup) {
        if (const auto rc = sd.write_entire_file("/startup.te", script_bytes); R_FAILED(rc)) {
            log_write("StageDowngradeFix: failed to write /startup.te (0x%x)\n", rc);
            DisarmDowngradeFix();
            if (out) {
                out->rc = rc;
            }
            return false;
        }
    }

    fsdevCommitDevice("sdmc");
    if (const auto rc = sd.Commit(); R_FAILED(rc)) {
        log_write("StageDowngradeFix: sd.Commit failed (0x%x)\n", rc);
        DisarmDowngradeFix();
        if (out) {
            out->rc = rc;
        }
        return false;
    }

    log_write("StageDowngradeFix: successfully %s for %s\n",
        arm_startup ? "staged and armed /startup.te" : "preflight-staged downgrade fix",
        target.c_str());
    if (out) {
        out->staged = arm_startup;
        out->rc = 0;
    }
    return true;
}

auto ArmDowngradeFix(DowngradeFixResult* out) -> bool {
    if (out) {
        out->staged = false;
    }

    fs::FsNativeSd sd;
    if (const auto rc = sd.GetFsOpenResult(); R_FAILED(rc)) {
        log_write("ArmDowngradeFix: failed to open SD (0x%x)\n", rc);
        if (out) {
            out->rc = rc;
        }
        return false;
    }

    // A script appearing between preflight and activation belongs to another workflow.
    if (sd.FileExists("/startup.te")) {
        log_write("ArmDowngradeFix: /startup.te appeared after preflight; refusing to overwrite\n");
        if (out) {
            out->rc = FsError_PathAlreadyExists;
        }
        return false;
    }

    std::vector<u8> script_bytes;
    Result rc = sd.read_entire_file("/TegraExplorer/scripts/downgrade_fix.te", script_bytes);
    if (R_FAILED(rc) || script_bytes.empty()) {
        log_write("ArmDowngradeFix: staged script is missing or unreadable (0x%x)\n", rc);
        if (out) {
            out->rc = R_FAILED(rc) ? rc : static_cast<Result>(FsError_PathNotFound);
        }
        DisarmDowngradeFix();
        return false;
    }

    rc = sd.write_entire_file("/startup.te", script_bytes);
    if (R_FAILED(rc)) {
        log_write("ArmDowngradeFix: failed to write /startup.te (0x%x)\n", rc);
        DisarmDowngradeFix();
        if (out) {
            out->rc = rc;
            out->staged = false;
        }
        return false;
    }

    fsdevCommitDevice("sdmc");
    rc = sd.Commit();
    if (R_FAILED(rc)) {
        log_write("ArmDowngradeFix: sd.Commit failed (0x%x)\n", rc);
        DisarmDowngradeFix();
        if (out) {
            out->rc = rc;
            out->staged = false;
        }
        return false;
    }

    log_write("ArmDowngradeFix: successfully armed /startup.te\n");
    if (out) {
        out->staged = true;
        out->rc = 0;
    }
    return true;
}

auto DisarmDowngradeFix() -> bool {
    fs::FsNativeSd sd;
    if (R_FAILED(sd.GetFsOpenResult())) {
        return false;
    }
    bool ok = true;
    const auto remove = [&](const char* path) {
        if (sd.FileExists(path)) {
            const auto rc = sd.DeleteFile(path);
            if (R_FAILED(rc) && rc != FsError_PathNotFound && rc != FsError_DirectoryNotEmpty) {
                ok = false;
            }
        }
    };
    if (IsDowngradeStartupScript(sd)) {
        remove("/startup.te");
    }
    remove("/config/kefir/downgrade_nand");
    remove("/TegraExplorer/scripts/downgrade_fix.te");
    fsdevCommitDevice("sdmc");
    return R_SUCCEEDED(sd.Commit()) && ok;
}

auto StageAndLaunchDowngradeFix(bool is_emummc) -> bool {
    DowngradeFixResult fix{};
    if (!StageDowngradeFix(is_emummc, &fix, /*arm_startup=*/true)) {
        return false;
    }
    fs::FsPath te_bin;
    if (!utils::findTegraExplorerPayload(te_bin)) {
        log_write("StageAndLaunchDowngradeFix: findTegraExplorerPayload failed\n");
        DisarmDowngradeFix();
        return false;
    }
    if (!utils::rebootToPayload(static_cast<const char*>(te_bin))) {
        log_write("StageAndLaunchDowngradeFix: rebootToPayload failed\n");
        DisarmDowngradeFix();
        return false;
    }
    return true;
}

void ApplyDowngradeFix(DowngradeFixResult* out) {
    StageDowngradeFix(App::IsEmummc(), out, /*arm_startup=*/true);
}

auto DescribeDowngradeFix(const DowngradeFixResult& fix) -> std::string {
    if (!fix.attempted) {
        return {};
    }

    if (fix.staged) {
        return "Downgrade fix staged: console will reboot to TegraExplorer to delete system save 8000000000000073, themes, and translations."_i18n;
    }

    if (fix.deleted) {
        return "Downgrade fix applied: system save 8000000000000073, themes, and translations deleted."_i18n;
    }

    if (R_FAILED(fix.rc)) {
        char rc_str[32];
        std::snprintf(rc_str, sizeof(rc_str), "0x%08X", R_VALUE(fix.rc));
        std::string out = "WARNING: Downgrade fix staging or activation failed ("_i18n;
        out += rc_str;
        out += "). Automatic recovery is NOT armed. System save 8000000000000073 must be removed manually via TegraExplorer or Maintenance Mode."_i18n;
        return out;
    }

    return "Downgrade fix could not be staged. Automatic recovery is NOT armed."_i18n;
}

void CleanupFirmwareFiles(ProgressBox* pbox, const fs::FsPath& path, bool is_manual_folder) {
    if (!ShouldAutomaticCleanupFirmware(path.s, is_manual_folder)) {
        return;
    }

    fs::FsNativeSd fs;
    if (R_FAILED(fs.GetFsOpenResult())) {
        return;
    }

    fs::FsPath firmware_path = path;
    if (firmware_path.s[0] == '\0') {
        firmware_path = FIRMWARE_DEST;
    }

    if (pbox) {
        pbox->NewTransfer("Removing firmware files..."_i18n);
    }

    if (fs.DirExists(firmware_path)) {
        fs.DeleteDirectoryRecursively(firmware_path);
    }
    if (ShouldAutomaticCleanupZip(path.s, is_manual_folder) && fs.FileExists(FIRMWARE_ZIP)) {
        fs.DeleteFile(FIRMWARE_ZIP);
    }
    fs.Commit();
}

void CleanupManualFirmwareStaging() {
    fs::FsNativeSd fs;
    if (R_FAILED(fs.GetFsOpenResult())) {
        return;
    }

    if (fs.DirExists(MANUAL_FIRMWARE_DEST)) {
        fs.DeleteDirectoryRecursively(MANUAL_FIRMWARE_DEST);
        fs.Commit();
    }
}

// A crash in malloc right after a firmware install (Data Abort at address 0 in
// _malloc_r, seen on the console) means the heap was damaged during it. This asks the
// allocator for a big block after each stage and logs the answer, so the log names
// the first stage after which the heap is broken (the process dies in the probe).
static void HeapProbe(const char* stage) {
    auto* p = std::malloc(0x80000);
    const auto mi = mallinfo();
    log_write("[fw] heap after %s: probe %s, arena %zu, in use %zu, free %zu\n",
        stage, p ? "ok" : "NULL", (size_t)mi.arena, (size_t)mi.uordblks, (size_t)mi.fordblks);
    std::free(p);
}

auto InstallValidatedFirmware(ProgressBox* pbox, bool use_exfat, const fs::FsPath& path, bool apply_downgrade_fix, DowngradeFixResult* out_fix, bool is_manual_folder) -> Result {
    // declared first, so it runs last: after ams:su and its transfer memory are closed
    ON_SCOPE_EXIT(HeapProbe("ams:su closed"));
    Result rc = amssuInitialize();
    if (R_FAILED(rc)) {
        return rc;
    }
    ON_SCOPE_EXIT(amssuExit());

    HeapProbe("start");
    constexpr size_t UPDATE_TASK_BUFFER_SIZE = 0x100000;
    const auto service_path = BuildFirmwareServicePath(path);
    pbox->NewTransfer("Setting up system update..."_i18n);
    R_TRY(amssuSetupUpdate(nullptr, UPDATE_TASK_BUFFER_SIZE, service_path.c_str(), use_exfat));

    HeapProbe("setup");
    AsyncResult prepare{};
    R_TRY(amssuRequestPrepareUpdate(&prepare));
    ON_SCOPE_EXIT(asyncResultClose(&prepare));
    pbox->NewTransfer("Preparing system update...");

    while (true) {
        // nothing is written to the system until the apply below: Stop is safe here.
        R_TRY(pbox->ShouldExitResult());
        rc = asyncResultWait(&prepare, 0);
        if (R_FAILED(rc) && rc != 0xea01) {
            return rc;
        }
        if (R_SUCCEEDED(rc)) {
            R_TRY(asyncResultGet(&prepare));
        }

        bool prepared = false;
        R_TRY(amssuHasPreparedUpdate(&prepared));
        if (prepared) {
            break;
        }

        NsSystemUpdateProgress progress{};
        R_TRY(amssuGetPrepareUpdateProgress(&progress));
        pbox->UpdateTransfer(progress.current_size, progress.total_size);
        svcSleepThread(50'000'000);
    }

    HeapProbe("prepare");
    // last point where Stop leaves the console as it was. From here on a confirmed Stop waits for
    // the end: a firmware applied half-way does not boot.
    R_TRY(pbox->ShouldExitResult());
    pbox->SetCancelDeferred(true);
    ON_SCOPE_EXIT(pbox->SetCancelDeferred(false));
    if (apply_downgrade_fix) {
        pbox->NewTransfer("Staging downgrade fix...");
        DowngradeFixResult fix{};
        if (!StageDowngradeFix(App::IsEmummc(), &fix, /*arm_startup=*/false)) {
            if (out_fix) {
                *out_fix = fix;
            }
            R_THROW(R_FAILED(fix.rc) ? fix.rc : static_cast<Result>(FsError_PathNotFound));
        }
        if (out_fix) {
            *out_fix = fix;
        }
    }

    pbox->NewTransfer("Applying system update...");
    rc = amssuApplyPreparedUpdate();
    if (R_FAILED(rc)) {
        if (apply_downgrade_fix) {
            DisarmDowngradeFix();
        }
        return rc;
    }

    if (apply_downgrade_fix) {
        pbox->NewTransfer("Activating downgrade fix...");
        if (!ArmDowngradeFix(out_fix)) {
            log_write("InstallValidatedFirmware: failed to arm downgrade fix\n");
            DisarmDowngradeFix();
        }
    }

    HeapProbe("apply");
    // Clean themes and translations unconditionally on ANY firmware installation (both update and downgrade)
    // to prevent Atmosphere fatal crash 2162-0002 and mismatched qlaunch components on reboot.
    pbox->NewTransfer("Removing themes and translations...");
    const bool cleanup_ok = CleanThemesAndTranslations();
    if (out_fix) {
        out_fix->cleanup_failed = !cleanup_ok;
    }

    HeapProbe("themes cleanup");
    CleanupFirmwareFiles(pbox, path, is_manual_folder);
    HeapProbe("files cleanup");

    R_SUCCEED();
}

} // namespace detail
} // namespace sphaira::ui::menu::kefir
