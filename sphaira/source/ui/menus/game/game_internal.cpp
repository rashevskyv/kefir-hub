#include "ui/menus/game/game_internal.hpp"
#include "ui/nvg_onyx.hpp"

#include "app.hpp"
#include "log.hpp"
#include "fs.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "openpak_apply.hpp"
#include "openpak_titles.hpp"
#include "image.hpp"
#include "ui/error_box.hpp"
#include "ui/install_queue.hpp"
#include "ui/option_box.hpp"
#include "ui/nvg_util.hpp"
#include "ui/menus/game_list_info.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "yati/nx/ncm.hpp"
#include "yati/nx/ns.hpp"
#include "ui/menus/save/save_slot_backend.hpp"

#include <algorithm>
#include <cstring>
#include <cstdio>
#include <ctime>
#include <ranges>
#include <strings.h>

extern "C" u32 __nx_applet_exit_mode;

namespace sphaira::ui::menu::game {

using title::ContentInfoEntry;
using title::BuildContentEntry;
using grid::FormatBytes;

NspSource::NspSource(const std::vector<NspEntry>& entries) : m_entries{entries} {
    m_is_file_based_emummc = App::IsFileBaseEmummc();
}

Result NspSource::Read(const std::string& path, void* buf, s64 off, s64 size, u64* bytes_read) {
    const auto it = std::ranges::find_if(m_entries, [&path](auto& e){
        return path.find(e.path.s) != path.npos;
    });
    R_UNLESS(it != m_entries.end(), Result_GameBadReadForDump);

    const auto rc = it->Read(buf, off, size, bytes_read);
    if (m_is_file_based_emummc) {
        svcSleepThread(2e+6); // 2ms
    }
    return rc;
}

auto NspSource::GetName(const std::string& path) const -> std::string {
    const auto it = std::ranges::find_if(m_entries, [&path](auto& e){
        return path.find(e.path.s) != path.npos;
    });

    if (it != m_entries.end()) {
        return it->application_name;
    }

    return {};
}

auto NspSource::GetSize(const std::string& path) const -> s64 {
    const auto it = std::ranges::find_if(m_entries, [&path](auto& e){
        return path.find(e.path.s) != path.npos;
    });

    if (it != m_entries.end()) {
        return it->nsp_size;
    }

    return 0;
}

auto NspSource::GetIcon(const std::string& path) const -> int {
    const auto it = std::ranges::find_if(m_entries, [&path](auto& e){
        return path.find(e.path.s) != path.npos;
    });

    if (it != m_entries.end()) {
        return it->icon;
    }

    return App::GetDefaultImage();
}

Result Notify(Result rc, const std::string& error_message, std::source_location loc) {
    if (R_FAILED(rc)) {
        App::PushErrorBox(rc, i18n::get(error_message), loc);
    } else {
        App::Notify("Success"_i18n);
    }

    return rc;
}
Result GetMetaEntries(const Entry& e, title::MetaEntries& out, u32 flags) {
    return title::GetMetaEntries(e.app_id, out, flags);
}

bool LoadControlImage(Entry& e, title::ThreadResultData* result) {
    if (!e.image && result && !result->icon.empty()) {
        TimeStamp ts;
        const auto image = ImageLoadFromMemory(result->icon, ImageFlag_JPEG);
        if (!image.data.empty()) {
            e.image = nvgCreateImageRGBA(App::GetVg(), image.w, image.h, 0, image.data.data());
            log_write("\t[image load] time taken: %.2fs %zums\n", ts.GetSecondsD(), ts.GetMs());
            return true;
        }
        result->icon.clear(); // not a picture: do not decode it again in every frame
    }

    return false;
}

void LoadResultIntoEntry(Entry& e, title::ThreadResultData* result) {
    if (result) {
        e.status = result->status;
        e.lang = result->lang;
        e.status = result->status;
    }
}

void LoadControlEntry(Entry& e, bool force_image_load) {
    if (e.status != title::NacpLoadStatus::Loaded) {
        LoadResultIntoEntry(e, title::Get(e.app_id));
    }

    if (force_image_load && e.status == title::NacpLoadStatus::Loaded) {
        LoadControlImage(e, title::Get(e.app_id));
    }
}

// the nsp itself is built by title::BuildNspEntries (shared with the MTP games
// drive); this only adds what the dump ui needs - the loaded name and icon.
Result BuildNspEntries(Entry& e, u32 flags, std::vector<NspEntry>& out) {
    LoadControlEntry(e);

    const auto first = out.size();
    R_TRY(title::BuildNspEntries(e.app_id, e.GetName(), flags, App::GetApp()->m_dump_app_folder.Get(), out));

    for (auto i = first; i < out.size(); i++) {
        out[i].icon = e.image;
    }

    R_SUCCEED();
}

void FreeEntry(NVGcontext* vg, Entry& e) {
    nvgDeleteImage(vg, e.image);
    e.image = 0;
}

void LoadContentState(Entry& e) {
    if (R_FAILED(nsIsAnyApplicationEntityInstalled(e.app_id, &e.installed))) {
        e.installed = true;
    }
    e.content_loaded = true;
}

void LaunchEntry(const Entry& e) {
    // asked again rather than trusting the list: the game may have been reinstalled since.
    auto state = e;
    LoadContentState(state);
    if (state.IsArchived()) {
        App::Push<ui::OptionBox>(
            std::string(e.GetName()) + "\n\n" + "This game is archived, it must be reinstalled before it can be played."_i18n,
            "OK"_i18n, [](auto){}, e.image
        );
        return;
    }

    const auto launch = [app_id = e.app_id]() {
        log_write_error("[LAUNCH] game %016lX", app_id);
        const auto rc = appletRequestLaunchApplication(app_id, nullptr);
        if (R_FAILED(rc)) {
            log_write_error("[LAUNCH] refused: 0x%X", rc);
            App::PushErrorBox(rc, "Failed to launch application"_i18n);
            return;
        }
        // the HOME menu gets the request and starts the game once this program has closed. The Hub holds the
        // exit lock, so it leaves by itself and ends the process: mode 0 would give the process back to hbloader.
        __nx_applet_exit_mode = 1;
        App::Exit();
    };

    if (!ui::InstallQueue::Get().IsBusy() && !App::HasActiveTransfer()) {
        launch();
        return;
    }
    App::Push<ui::OptionBox>("Installs are still running. Exit anyway?"_i18n, "No"_i18n, "Yes"_i18n, 0, [launch](auto op_index) {
        if (op_index && *op_index) {
            launch();
        }
    });
}

Result CreateSave(u64 app_id, AccountUid uid, bool& none) {
    save::SaveCreationRequest req{};
    save::SaveBackendStatus status = save::SaveBackendStatus::Success;
    const auto plan_rc = save::PlanAccountSaveCreation(app_id, uid, nullptr, req, &status);
    // skipped, not failed: one such title must not stop a batch.
    none = status == save::SaveBackendStatus::NoUserSaves;
    if (none) {
        R_SUCCEED();
    }
    R_TRY(plan_rc);

    const auto res = save::CreateSaveDataChecked(req);
    if (!res.verified) {
        return R_FAILED(res.rc) ? res.rc : static_cast<Result>(FsError_PathNotFound);
    }

    R_SUCCEED();
}

auto ContentFlagFromMetaType(u8 meta_type) -> u32 {
    return title::ContentMetaTypeToContentFlag(meta_type);
}

Result LoadGameSummary(Entry& entry) {
    if (entry.summary_attempted) {
        return entry.summary_result;
    }

    entry.summary_attempted = true;
    ProbeModsFolder(entry);

    title::MetaEntries entries;
    entry.summary_result = GetMetaEntries(entry, entries);
    if (R_FAILED(entry.summary_result)) {
        return entry.summary_result;
    }

    for (const auto& status : entries) {
        ContentInfoEntry info;
        if (const auto rc = BuildContentEntry(status, info); R_FAILED(rc)) {
            entry.summary_result = rc;
            continue;
        }

        entry.content_flags |= ContentFlagFromMetaType(status.meta_type);
        if (status.storageID != NcmStorageId_GameCard) {
            entry.installed_flags |= ContentFlagFromMetaType(status.meta_type);
        }
        u64 size{};
        for (const auto& content : info.content_infos) {
            u64 content_size{};
            ncmContentInfoSizeToU64(&content, &content_size);
            size += content_size;
        }

        if (status.storageID == NcmStorageId_SdCard) {
            entry.sd_size += size;
        } else if (status.storageID == NcmStorageId_BuiltInUser) {
            entry.nand_size += size;
        } else if (status.storageID == NcmStorageId_GameCard) {
            entry.on_gamecard = true;
            entry.gc_size += size;
        }
    }

    return entry.summary_result;
}

auto StorageName(u8 storage_id) -> std::string {
    return i18n::get(ncm::GetReadableStorageIdStr(storage_id));
}

// whole sentences per direction rather than "<verb> to " + StorageName(): the
// inflected languages need the storage in a different case there, and gluing a
// nominative noun onto a preposition reads broken.
auto MovingToLabel(u8 target) -> std::string {
    return target == NcmStorageId_SdCard ? "Moving to SD"_i18n : "Moving to NAND"_i18n;
}

auto MovedToLabel(u8 target) -> std::string {
    return target == NcmStorageId_SdCard ? "Moved to SD"_i18n : "Moved to NAND"_i18n;
}

// a move is never obviously reversible and can shuffle several GB, so spell out
// what it touches first: which components change storage, which stay where they
// are, and what both storages look like afterwards.
auto BuildMoveSummary(const title::MovePlan& plan, NcmStorageId target) -> std::string {
    const auto target_name = StorageName(target);

    std::string msg;
    for (const auto& e : plan.move) {
        msg += i18n::get(ncm::GetReadableMetaTypeStr(e.status.meta_type)) + ": " +
            StorageName(e.status.storageID) + " > " + target_name +
            "  (" + FormatBytes(e.size) + ")\n";
    }
    for (const auto& e : plan.stay) {
        msg += i18n::get(ncm::GetReadableMetaTypeStr(e.status.meta_type)) + ": " +
            "stays on"_i18n + " " + StorageName(e.status.storageID) +
            "  (" + FormatBytes(e.size) + ")\n";
    }

    s64 nand_free{}, sd_free{};
    fs::GetStorageSpaces(&nand_free, nullptr, &sd_free, nullptr);
    const auto moved = static_cast<s64>(plan.move_size);
    const auto nand_after = nand_free + (target == NcmStorageId_SdCard ? moved : -moved);
    const auto sd_after = sd_free + (target == NcmStorageId_SdCard ? -moved : moved);

    msg += "\n" + "Moving"_i18n + " " + FormatBytes(plan.move_size) + "\n";
    msg += StorageName(NcmStorageId_BuiltInUser) + ": " + FormatBytes(nand_free) + " > " + FormatBytes(std::max<s64>(0, nand_after)) + " " + "free"_i18n + "\n";
    msg += StorageName(NcmStorageId_SdCard) + ": " + FormatBytes(sd_free) + " > " + FormatBytes(std::max<s64>(0, sd_after)) + " " + "free"_i18n;
    return msg;
}

auto FormatPlaytime(u64 nanoseconds) -> std::string {
    if (!nanoseconds) {
        return "-";
    }

    const auto minutes = nanoseconds / 60000000000ULL;
    if (minutes < 60) {
        return std::to_string(minutes) + " " + "min"_i18n;
    }
    return std::to_string(minutes / 60) + " " + "h"_i18n + " " + std::to_string(minutes % 60) + " " + "min"_i18n;
}

auto FormatLastPlayed(u64 posix_seconds) -> std::string {
    if (!posix_seconds) {
        return "-";
    }

    const auto t = (time_t)posix_seconds;
    struct tm tm{};
    localtime_r(&t, &tm);

    char out[24];
    std::snprintf(out, sizeof(out), "%02u/%02u/%u", tm.tm_mday, tm.tm_mon + 1, tm.tm_year + 1900);
    return out;
}

// Removes a title's installed content and its application record while always
// preserving user save data. Unlike nsDeleteApplicationCompletely (which also
// wipes saves and fails outright when any part of the title lives on an inserted
// gamecard), this deletes only the installed (NAND/SD) content and drops the
// record so the title leaves the games list. The gamecard and saves are never
// touched.
Result DeleteApplicationKeepSave(u64 app_id) {
    // ns refuses to delete the running title: say so instead of its bare code (issue 46)
    R_UNLESS(!title::IsHostGame(app_id), Result_UpdateGameRunning);

    title::MetaEntries entries;
    // best-effort: an empty/failed listing just means there is no installed
    // content to remove (e.g. a leftover gamecard record), we still drop the record.
    if (const auto list_rc = title::GetMetaEntries(app_id, entries); R_FAILED(list_rc)) {
        log_write("[GAME DELETE] list %016lX: 0x%X\n", app_id, list_rc);
    }

    const bool on_gamecard = std::ranges::any_of(entries, [](const auto& s){
        return s.storageID == NcmStorageId_GameCard;
    });
    const bool has_installed = std::ranges::any_of(entries, [](const auto& s){
        return s.storageID == NcmStorageId_SdCard || s.storageID == NcmStorageId_BuiltInUser;
    });

    // delete installed content (base/update/DLC on NAND/SD); saves stay intact.
    const auto rc = nsDeleteApplicationEntity(app_id);
    if (R_FAILED(rc)) {
        log_write("[GAME DELETE] entity %016lX: 0x%X (installed=%d card=%d)\n", app_id, rc, has_installed, on_gamecard);
    }
    // surface a genuine failure only for fully-installed titles. When any content
    // lives on the inserted gamecard it can't be removed and ns reports an error
    // even though the installed portion may be gone — tolerate it and still drop
    // the record.
    if (R_FAILED(rc) && has_installed && !on_gamecard) {
        LogTitleState("delete the content", app_id, rc);
        return rc;
    }

    // drop the application record so the title leaves the games list.
    Service srv{}, *srv_ptr = &srv;
    if (hosversionAtLeast(3,0,0)) {
        R_TRY(nsGetApplicationManagerInterface(&srv));
    } else {
        srv_ptr = nsGetServiceSession_ApplicationManagerInterface();
    }
    ON_SCOPE_EXIT(serviceClose(&srv));

    const auto record_rc = ns::DeleteApplicationRecord(srv_ptr, app_id);
    if (R_FAILED(record_rc)) {
        LogTitleState("delete the record", app_id, record_rc);
    }
    // 0x410: ns has no record of this title, so there is nothing left to delete (issue 21)
    return record_rc == 0x410 ? 0 : record_rc;
}

void LogTitleState(const char* step, u64 app_id, Result rc) {
    log_write_error("[TITLE] %016lX: %s failed 0x%X (%s)", app_id, step, rc, App::IsApplet() ? "applet" : "application");

    // which application runs now: ns may refuse to touch a running game (issue 46)
    if (R_SUCCEEDED(pmdmntInitialize())) {
        ON_SCOPE_EXIT(pmdmntExit());
        u64 pid{}, program{};
        auto run_rc = pmdmntGetApplicationProcessId(&pid);
        if (R_SUCCEEDED(run_rc)) {
            run_rc = pmdmntGetProgramId(&program, pid);
        }
        log_write_error("[TITLE] running application %016lX (0x%X)", program, run_rc);
    }

    bool record{}, installed{};
    const auto records_rc = title::ForEachApplicationRecord([&](std::span<const NsApplicationRecord> records) {
        record |= std::ranges::any_of(records, [app_id](const auto& r) { return r.application_id == app_id; });
    });
    const auto installed_rc = nsIsAnyApplicationEntityInstalled(app_id, &installed);
    log_write_error("[TITLE] ns: record %d (0x%X), content installed %d (0x%X)", record, records_rc, installed, installed_rc);

    // ncm knows the content without the record of ns
    if (R_FAILED(title::Init())) {
        return;
    }
    ON_SCOPE_EXIT(title::Exit());
    for (const auto& [storage, name] : {std::pair{NcmStorageId_GameCard, "card"}, {NcmStorageId_BuiltInUser, "nand"}, {NcmStorageId_SdCard, "sd"}}) {
        NcmContentMetaKey keys[8];
        s32 total{}, written{};
        const auto list_rc = ncmContentMetaDatabaseList(&title::GetNcmDb(storage), &total, &written, keys, std::size(keys),
            NcmContentMetaType_Unknown, app_id, 0, UINT64_MAX, NcmContentInstallType_Full);
        std::string line;
        for (s32 i = 0; i < written; i++) {
            char text[48];
            std::snprintf(text, sizeof(text), " %02X:%016lX:v%u", keys[i].type, keys[i].id, keys[i].version);
            line += text;
        }
        log_write_error("[TITLE] ncm %s: %d (0x%X)%s", name, total, list_rc, line.c_str());
    }
}

} // namespace sphaira::ui::menu::game
