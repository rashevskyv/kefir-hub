#include "title_info.hpp"
#include "defines.hpp"
#include "ui/types.hpp"
#include "i18n.hpp"
#include "app.hpp"
#include "log.hpp"

#include "dlc_required_log.hpp"
#include "yati/nx/nca.hpp"
#include "yati/nx/ncm.hpp"
#include "yati/nx/ns.hpp"
#include "ui/progress_box.hpp"

#include <algorithm>
#include "utils/utils.hpp"

#include <cstring>
#include <ctime>
#include <cstdio>
#include <vector>
#include <algorithm>

namespace sphaira::title {
namespace {

constexpr bool IsMovableStorage(u8 storage_id) {
    return storage_id == NcmStorageId_SdCard || storage_id == NcmStorageId_BuiltInUser;
}

// a move runs on a worker thread while the menu underneath keeps issuing ncm
// requests from its Draw() (icons, per-title sizes). the kernel serialises
// requests per session, so sharing the global handles would park every frame
// behind a multi-MiB transfer and freeze the ui - the move gets its own.
struct NcmSession {
    NcmContentStorage cs{};
    NcmContentMetaDatabase db{};

    Result Open(u8 storage_id) {
        R_TRY(ncmOpenContentStorage(std::addressof(cs), (NcmStorageId)storage_id));
        R_TRY(ncmOpenContentMetaDatabase(std::addressof(db), (NcmStorageId)storage_id));
        R_SUCCEED();
    }

    ~NcmSession() {
        ncmContentStorageClose(std::addressof(cs));
        ncmContentMetaDatabaseClose(std::addressof(db));
    }
};

// sets the launch-required version of a game; ns and avm must be initialised.
Result PushLaunchVersion(u64 app_id, u32 version) {
    R_TRY(avmPushLaunchVersion(app_id, version));
#ifdef __SWITCH2__
    // Switch 2: ns keeps its own copy. As VersionForge launch_check.c (MIT): IApplicationManagerInterface 36.
    Service am{};
    R_TRY(nsGetApplicationManagerInterface(&am));
    ON_SCOPE_EXIT(serviceClose(&am));
    const struct { u32 version; u32 pad; u64 app_id; } in{version, 0, app_id};
    R_TRY(serviceDispatchIn(&am, 36, in));
#endif
    R_SUCCEED();
}

#ifdef __SWITCH2__
// VersionForge's two steps: the launch-required version becomes 0, then the update's entry in the
// system version list gets the installed version (no "A new update is available"). Only the first
// step decides the result: a game that is not in the list has no notice to hide.
Result ResetRequiredVersionSw2(u64 app_id, u32 installed) {
    u32 before{}, after{};
    avmGetLaunchRequiredVersion(app_id, &before);
    const Result rc = PushLaunchVersion(app_id, 0);
    const Result rc_after = avmGetLaunchRequiredVersion(app_id, &after);

    std::vector<AvmVersionListEntry> list(0x10000);
    u32 count{};
    Result rc_list = avmListVersionList(list.data(), list.size(), &count);
    bool listed{};
    // a full buffer may be truncated: importing it would drop entries
    if (R_SUCCEEDED(rc_list) && count < list.size()) {
        list.resize(count);
        for (auto& e : list) {
            if (e.application_id != (app_id | 0x800)) {
                continue;
            }
            listed = true;
            if (e.version <= installed) {
                break;
            }
            e.version = installed;
            e.required = std::min(e.required, installed);

            AvmVersionListImporter importer{};
            if (R_SUCCEEDED(rc_list = avmGetVersionListImporter(&importer))) {
                ON_SCOPE_EXIT(avmVersionListImporterClose(&importer));
                rc_list = avmVersionListImporterSetTimestamp(&importer, static_cast<u64>(std::time(nullptr)) + 1);
                if (R_SUCCEEDED(rc_list)) {
                    rc_list = avmVersionListImporterSetData(&importer, list.data(), static_cast<u32>(list.size()));
                }
                if (R_SUCCEEDED(rc_list)) {
                    rc_list = avmVersionListImporterFlush(&importer);
                }
            }
            break;
        }
    }

    log_write("[launch version] sw2 %016lX installed %u: launch %u -> %u, push 0x%X read 0x%X, "
              "list 0x%X count %u listed %d\n",
              app_id, installed, before, after, rc, rc_after, rc_list, count, listed);
    R_TRY(rc);
    R_TRY(rc_after);
    R_UNLESS(!after, MAKERESULT(Module_Libnx, LibnxError_ShouldNotHappen));
    R_SUCCEED();
}
#endif

// resolves the ncm meta key of a component on its own storage, plus the ncas it
// is made of.
Result GetComponentContents(NcmContentMetaDatabase& db, const NsApplicationContentMetaStatus& status, NcmContentMetaKey& key, std::vector<NcmContentInfo>& infos) {
    const auto app_id = ncm::GetAppId(status.meta_type, status.application_id);
    auto id_min = status.application_id;
    auto id_max = status.application_id;
    if (status.storageID == NcmStorageId_None || status.storageID == NcmStorageId_GameCard) {
        id_min -= 1;
        id_max += 1;
    }

    s32 meta_total{};
    s32 meta_written{};
    key = {};
    R_TRY(ncmContentMetaDatabaseList(std::addressof(db), std::addressof(meta_total), std::addressof(meta_written), std::addressof(key), 1, (NcmContentMetaType)status.meta_type, app_id, id_min, id_max, NcmContentInstallType_Full));
    R_UNLESS(meta_written == 1, Result_GameEmptyMetaEntries);

    return ncm::GetContentInfos(std::addressof(db), std::addressof(key), infos);
}

auto SumContentSize(const std::vector<NcmContentInfo>& infos) -> u64 {
    u64 total{};
    for (const auto& info : infos) {
        u64 size{};
        ncmContentInfoSizeToU64(std::addressof(info), std::addressof(size));
        total += size;
    }
    return total;
}

// undoes everything a component copy placed on the target storage. armed until
// Commit(), which is only reached once the application record points at the new
// storage - up to that moment the source copy is still whole and still the one
// the system launches from.
struct MoveRollback {
    NcmContentStorage* cs{};
    NcmContentMetaDatabase* db{};
    std::vector<NcmPlaceHolderId> placeholders{};
    std::vector<NcmContentId> registered{};
    NcmContentMetaKey meta_key{};
    bool has_meta{};
    bool committed{};

    void Commit() {
        committed = true;
    }

    ~MoveRollback() {
        if (committed) {
            return;
        }

        log_write("[MOVE] rolling back %zu placeholders, %zu ncas, meta: %u\n", placeholders.size(), registered.size(), has_meta);

        if (has_meta) {
            ncmContentMetaDatabaseRemove(db, std::addressof(meta_key));
            ncmContentMetaDatabaseCommit(db);
        }
        for (const auto& id : registered) {
            ncmContentStorageDelete(cs, std::addressof(id));
        }
        for (const auto& id : placeholders) {
            ncmContentStorageDeletePlaceHolder(cs, std::addressof(id));
        }
    }
};

Result ReadApplicationRecords(ns::AppManager& am, u64 app_id, std::vector<ncm::ContentStorageRecord>& records) {
    // the whole list is re-pushed by the caller, so a truncated read would silently drop
    // records (and with them, installed dlc): page until ns runs out.
    constexpr s32 PAGE = 32;
    for (;;) {
        const auto offset = records.size();
        records.resize(offset + PAGE);

        s32 count{};
        R_TRY(ns::ListApplicationRecordContentMeta(am.get(), offset, app_id, records.data() + offset, PAGE, std::addressof(count)));
        records.resize(offset + count);

        if (count < PAGE) {
            break;
        }
    }
    R_SUCCEED();
}

// rewrites the application record so the moved key resolves to its new storage.
// ns keeps its own copy of "which storage holds which meta key" and it is that
// copy - not the ncm databases - which decides whether the title launches, so
// this is the single commit point of a move.
Result RepointApplicationRecord(u64 app_id, const NcmContentMetaKey& key, NcmStorageId target_storage) {
    ns::AppManager am;
    R_UNLESS(am, Result_GameMoveNoAppManager);

    std::vector<ncm::ContentStorageRecord> records;
    R_TRY(ReadApplicationRecords(am, app_id, records));
    const auto original = records;

    bool found{};
    for (auto& record : records) {
        if (record.key.id == key.id && record.key.type == key.type) {
            record.storage_id = target_storage;
            found = true;
        }
    }

    if (!found) {
        auto& record = records.emplace_back();
        record.key = key;
        record.storage_id = target_storage;
    }

    // ns has no "update one record" cmd - the list is replaced wholesale.
    R_TRY(ns::DeleteApplicationRecord(am.get(), app_id));
    if (const auto rc = ns::PushApplicationRecord(am.get(), app_id, records.data(), records.size()); R_FAILED(rc)) {
        // the source copy is still intact: put the old record back so the game keeps launching from it.
        log_write("[MOVE] record push failed 0x%X, restoring old record: 0x%X\n", rc,
            ns::PushApplicationRecord(am.get(), app_id, original.data(), original.size()));
        return rc;
    }
    R_SUCCEED();
}

// copy -> register -> repoint the record -> only then delete the source.
// done/total drive one continuous progress bar across every component of a title.
Result MoveComponentImpl(const NsApplicationContentMetaStatus& status, NcmStorageId target_storage, ui::ProgressBox* pbox, u64& done, u64 total) {
    const auto src_storage = static_cast<NcmStorageId>(status.storageID);
    if (src_storage == target_storage) {
        R_SUCCEED();
    }
    R_UNLESS(IsMovableStorage(src_storage), Result_GameEmptyMetaEntries);
    R_UNLESS(IsMovableStorage(target_storage), Result_GameEmptyMetaEntries);

    NcmSession src{}, dst{};
    R_TRY(src.Open(src_storage));
    R_TRY(dst.Open(target_storage));

    auto& src_db = src.db;
    auto& src_cs = src.cs;
    auto& dst_db = dst.db;
    auto& dst_cs = dst.cs;

    NcmContentMetaKey key{};
    std::vector<NcmContentInfo> infos;
    R_TRY(GetComponentContents(src_db, status, key, infos));

    u64 meta_size{};
    R_TRY(ncmContentMetaDatabaseGetSize(std::addressof(src_db), std::addressof(meta_size), std::addressof(key)));
    std::vector<u8> meta_buf(meta_size);
    u64 out_meta_size{};
    R_TRY(ncmContentMetaDatabaseGet(std::addressof(src_db), std::addressof(key), std::addressof(out_meta_size), meta_buf.data(), meta_buf.size()));

    const auto meta_label = i18n::get(ncm::GetReadableMetaTypeStr(status.meta_type));

    auto file_label = [&](const NcmContentInfo& info, size_t i, u64 nca_size) {
        char buf[256];
        std::snprintf(buf, sizeof(buf), "%s · %s  (%zu/%zu)  %s",
            meta_label.c_str(), ncm::GetContentTypeStr(info.content_type),
            i + 1, infos.size(), utils::formatSizeStorage(nca_size).c_str());
        return std::string{buf};
    };

    auto show_step = [&](const std::string& step, const std::string& file, s64 offset, s64 size) {
        if (!pbox) {
            return;
        }
        pbox->SetTransfer(file.empty() ? step : (step + " · " + file));
        if (size > 0) {
            pbox->UpdateTransfer(offset, size);
        }
        // ncm CreatePlaceHolder can sit on a multi-GB allocate with no byte
        // callbacks; sleep one frame so the label actually paints first.
        pbox->Yield();
        svcSleepThread(16'000'000);
    };

    MoveRollback rollback{std::addressof(dst_cs), std::addressof(dst_db)};

    // every WritePlaceHolder is its own transaction on a journalled bis
    // partition, so small chunks cost throughput rather than saving latency -
    // 512 KiB made a move roughly four times slower, which is what a bar that
    // "never moves" actually was. same sizing as the installer.
    const u64 CHUNK_SIZE = App::IsFileBaseEmummc() ? 512ULL * 1024ULL : 4ULL * 1024ULL * 1024ULL;
    std::vector<u8> chunk_buf(CHUNK_SIZE);

    for (size_t i = 0; i < infos.size(); i++) {
        const auto& info = infos[i];
        u64 nca_size{};
        ncmContentInfoSizeToU64(std::addressof(info), std::addressof(nca_size));
        const auto file = file_label(info, i, nca_size);

        bool has{};
        ncmContentStorageHas(std::addressof(dst_cs), std::addressof(has), std::addressof(info.content_id));
        if (has) {
            // already present on the target (shared nca), nothing to copy.
            done += nca_size;
            if (pbox) {
                pbox->UpdateTransfer(nca_size, nca_size ? nca_size : 1);
            }
            continue;
        }

        show_step("Allocating"_i18n, file, 0, nca_size ? static_cast<s64>(nca_size) : 1);

        NcmPlaceHolderId placeholder_id{};
        R_TRY(ncmContentStorageGeneratePlaceHolderId(std::addressof(dst_cs), std::addressof(placeholder_id)));
        R_TRY(ncmContentStorageCreatePlaceHolder(std::addressof(dst_cs), std::addressof(info.content_id), std::addressof(placeholder_id), nca_size));
        rollback.placeholders.emplace_back(placeholder_id);

        show_step("Copying"_i18n, file, 0, nca_size ? static_cast<s64>(nca_size) : 1);

        u64 nca_offset{};
        TimeStamp log_ts;
        u64 log_done = done;
        while (nca_offset < nca_size) {
            R_TRY(pbox ? pbox->ShouldExitResult() : 0);

            const u64 to_read = std::min<u64>(CHUNK_SIZE, nca_size - nca_offset);
            R_TRY(ncmContentStorageReadContentIdFile(std::addressof(src_cs), chunk_buf.data(), to_read, std::addressof(info.content_id), nca_offset));
            R_TRY(ncmContentStorageWritePlaceHolder(std::addressof(dst_cs), std::addressof(placeholder_id), nca_offset, chunk_buf.data(), to_read));

            nca_offset += to_read;
            done += to_read;
            if (pbox) {
                pbox->UpdateTransfer(static_cast<s64>(nca_offset), static_cast<s64>(nca_size));
            }

            // one line a second, so a "the bar never moves" report can be
            // answered with the actual throughput instead of a guess.
            if (log_ts.GetSeconds() >= 1) {
                const auto secs = log_ts.GetSecondsD();
                log_write("[MOVE] %llu/%llu MiB  %.2f MiB/s\n",
                    (unsigned long long)(done >> 20), (unsigned long long)(total >> 20),
                    secs > 0 ? ((double)(done - log_done) / (1024.0 * 1024.0)) / secs : 0.0);
                log_ts.Update();
                log_done = done;
            }
        }

        R_TRY(ncmContentStorageRegister(std::addressof(dst_cs), std::addressof(info.content_id), std::addressof(placeholder_id)));
        rollback.placeholders.pop_back();
        rollback.registered.emplace_back(info.content_id);
    }

    // every nca is on the target now; publish the meta entry there.
    show_step("Updating ncm database"_i18n, {}, 1, 1);
    R_TRY(ncmContentMetaDatabaseSet(std::addressof(dst_db), std::addressof(key), meta_buf.data(), meta_buf.size()));
    R_TRY(ncmContentMetaDatabaseCommit(std::addressof(dst_db)));
    rollback.meta_key = key;
    rollback.has_meta = true;

    // point of no return: from here the title launches from the target copy.
    // cancelling is refused rather than half-applied.
    show_step("Pushing application record"_i18n, {}, 1, 1);
    R_TRY(RepointApplicationRecord(ncm::GetAppId(key), key, target_storage));
    rollback.Commit();

    show_step("Removing old copy"_i18n, {}, 1, 1);
    R_TRY(ncm::DeleteKey(std::addressof(src_cs), std::addressof(src_db), std::addressof(key)));

    if (ns::AppManager am; am) {
        ns::InvalidateApplicationControlCache(am.get(), status.application_id);
    }

    R_SUCCEED();
}

} // namespace

Result GetMovePlan(u64 app_id, NcmStorageId target_storage, MovePlan& out) {
    out = {};

    MetaEntries entries;
    R_TRY(GetMetaEntries(app_id, entries));

    for (const auto& status : entries) {
        NcmContentMetaKey key{};
        std::vector<NcmContentInfo> infos;
        // plans are built on the ui thread before any transfer starts, so the
        // shared sessions are fine here.
        if (R_FAILED(GetComponentContents(GetNcmDb(status.storageID), status, key, infos))) {
            continue;
        }

        const MoveEntry entry{status, SumContentSize(infos)};
        if (status.storageID == NcmStorageId_SdCard) {
            out.sd_size += entry.size;
        } else if (status.storageID == NcmStorageId_BuiltInUser) {
            out.nand_size += entry.size;
        }

        if (IsMovableStorage(status.storageID) && status.storageID != target_storage) {
            out.move_size += entry.size;
            out.move.emplace_back(entry);
        } else {
            out.stay.emplace_back(entry);
        }
    }

    R_SUCCEED();
}

Result DeleteComponent(const NsApplicationContentMetaStatus& status) {
    NcmSession session{};
    R_TRY(session.Open(status.storageID));

    NcmContentMetaKey key{};
    std::vector<NcmContentInfo> infos;
    R_TRY(GetComponentContents(session.db, status, key, infos));

    // the record goes first: ns would otherwise list a component whose files are gone.
    const auto app_id = ncm::GetAppId(key);
    ns::AppManager am;
    R_UNLESS(am, Result_GameMoveNoAppManager);
    std::vector<ncm::ContentStorageRecord> records;
    R_TRY(ReadApplicationRecords(am, app_id, records));
    std::erase_if(records, [&](const auto& r) { return r.key.id == key.id && r.key.type == key.type; });
    R_TRY(ns::DeleteApplicationRecord(am.get(), app_id));
    if (!records.empty()) {
        R_TRY(ns::PushApplicationRecord(am.get(), app_id, records.data(), records.size()));
    }

    R_TRY(ncm::DeleteKey(std::addressof(session.cs), std::addressof(session.db), std::addressof(key)));
    ns::InvalidateApplicationControlCache(am.get(), status.application_id);

    // an update from the eShop or another installer raises the launch-required version;
    // with the update gone the base would ask for it again.
    if (key.type == NcmContentMetaType_Patch && hosversionAtLeast(6,0,0) && R_SUCCEEDED(avmInitialize())) {
        log_write("[DELETE] launch version reset %016lX: 0x%X\n", app_id, PushLaunchVersion(app_id, 0));
        avmExit();
    }
    R_SUCCEED();
}

int ResetRaisedLaunchVersions() {
#if DOCS_DEMO
    return 0;
#endif
    if (hosversionBefore(6,0,0) || R_FAILED(nsInitialize())) {
        return 0;
    }
    ON_SCOPE_EXIT(nsExit());
    if (R_FAILED(avmInitialize())) {
        return 0;
    }
    ON_SCOPE_EXIT(avmExit());

    int reset{};
    ForEachApplicationRecord([&](std::span<const NsApplicationRecord> records) {
        for (const auto& record : records) {
            u32 required{};
            if (R_FAILED(avmGetLaunchRequiredVersion(record.application_id, &required)) || !required) {
                continue;
            }
            MetaEntries metas;
            if (R_FAILED(GetMetaEntries(record.application_id, metas, ContentFlag_Application | ContentFlag_Patch)) || metas.empty()) {
                continue;
            }
            u32 installed{};
            for (const auto& meta : metas) {
                installed = std::max(installed, meta.version);
            }
            if (required <= installed) {
                continue;
            }
            const auto rc = PushLaunchVersion(record.application_id, 0);
            log_write("[launch version] %016lX required %u > installed %u: reset 0x%X\n", record.application_id, required, installed, rc);
            reset += R_SUCCEEDED(rc);
        }
    });
    return reset;
}

// walks the installed dlc of a game; `pick(dlc id, demand)` answers the demand to write, or the same
// number to leave that dlc alone.
static Result EditDlcRequiredVersion(u64 app_id, const std::function<u32(u64, u32)>& pick) {
    MetaEntries dlcs;
    R_TRY(GetMetaEntries(app_id, dlcs, ContentFlag_AddOnContent));
    for (const auto& status : dlcs) {
        if (!IsMovableStorage(status.storageID)) {
            continue; // a gamecard's meta is read-only
        }
        NcmSession session{};
        R_TRY(session.Open(status.storageID));
        NcmContentMetaKey key{};
        std::vector<NcmContentInfo> infos;
        R_TRY(GetComponentContents(session.db, status, key, infos));
        u64 size{};
        R_TRY(ncmContentMetaDatabaseGetSize(&session.db, &size, &key));
        std::vector<u8> meta(size);
        R_TRY(ncmContentMetaDatabaseGet(&session.db, &key, &size, meta.data(), meta.size()));

        // meta = header, then the extended header. The legacy layout (0x10, dlc made before fw 15)
        // is the start of the new one (0x18), so it reads and writes both.
        NcmContentMetaHeader header{};
        NcmLegacyAddOnContentMetaExtendedHeader ext{};
        if (meta.size() < sizeof(header) + sizeof(ext)) {
            continue;
        }
        std::memcpy(&header, meta.data(), sizeof(header));
        std::memcpy(&ext, meta.data() + sizeof(header), sizeof(ext));
        if (header.extended_header_size < sizeof(ext)) {
            continue;
        }
        const u32 want = pick(key.id, ext.required_application_version);
        if (want == ext.required_application_version) {
            continue;
        }
        ext.required_application_version = want;
        std::memcpy(meta.data() + sizeof(header), &ext, sizeof(ext));
        R_TRY(ncmContentMetaDatabaseSet(&session.db, &key, meta.data(), meta.size()));
        R_TRY(ncmContentMetaDatabaseCommit(&session.db));
    }
    R_SUCCEED();
}

// an installed dlc may demand a newer game than the installed one, and the system then offers the
// update at every launch. Lower that demand in the dlc's meta to the installed version.
static Result LowerDlcRequiredVersion(u64 app_id, u32 installed, std::vector<LoweredDlc>* lowered) {
    return EditDlcRequiredVersion(app_id, [&](u64 id, u32 required) -> u32 {
        if (required <= installed) {
            return required;
        }
        log_write("[launch version] dlc %016lX asks for game %u, installed %u: lowered\n", id, required, installed);
        // keep what the DLC asked for, so the change can be undone (RestoreDlcRequiredVersion)
        dlc_required::Remember(dlc_required::LOG_PATH, id, required);
        if (lowered) {
            lowered->push_back({id, required, installed});
        }
        return installed;
    });
}

Result RestoreDlcRequiredVersion(u64 app_id, u64 dlc_id, std::optional<u32>& restored) {
    restored = dlc_required::FindOriginal(dlc_required::ReadText(dlc_required::LOG_PATH), dlc_id);
    if (!restored) {
        R_SUCCEED(); // the Hub never lowered this one
    }
    bool seen{}; // the walk reached this DLC and could read its meta
    R_TRY(EditDlcRequiredVersion(app_id, [&](u64 id, u32 required) -> u32 {
        if (id != dlc_id) {
            return required;
        }
        seen = true;
        return std::max(required, *restored); // never lower a demand that is higher already
    }));
    // a DLC that is gone, on a gamecard or with a short meta keeps its line: the value is not lost
    R_UNLESS(seen, MAKERESULT(Module_Libnx, LibnxError_NotFound));
    dlc_required::Forget(dlc_required::LOG_PATH, dlc_id);
    R_SUCCEED();
}

Result ResetRequiredVersion(u64 app_id, std::vector<LoweredDlc>* lowered) {
    if (hosversionBefore(6,0,0)) {
        R_SUCCEED();
    }
    R_TRY(nsInitialize());
    ON_SCOPE_EXIT(nsExit());
    MetaEntries metas;
    R_TRY(GetMetaEntries(app_id, metas, ContentFlag_Application | ContentFlag_Patch));
    u32 installed{};
    for (const auto& meta : metas) {
        installed = std::max(installed, meta.version);
    }
    // no base and no update (a DLC alone): no version to point at. A base without updates is version 0.
    R_UNLESS(!metas.empty(), MAKERESULT(Module_Libnx, LibnxError_NotFound));

    R_TRY(avmInitialize());
    ON_SCOPE_EXIT(avmExit());

#ifdef __SWITCH2__
    return ResetRequiredVersionSw2(app_id, installed);
#endif

    // Same steps as DBI "Reset required version": the system's lists of the newest version of every
    // game (filled from the eShop) get the installed one, in avm and in ns. The version list is keyed
    // by the update id (switchbrew); DBI writes the plain app id. Write both.
    const u64 patch_id = app_id | 0x800;
    const u64 now = static_cast<u64>(std::time(nullptr)); // Unix seconds, as DBI

    // what the system itself thinks about this game; check != 0 means it wants an update
    const auto log_state = [&](const char* when) {
        AvmVersionListEntry patch{}, app{};
        u32 available{}, required{}, launch{};
        const Result rc_check = nsCheckApplicationLaunchVersion(app_id);
        avmGetVersionListEntry(patch_id, &patch);
        avmGetVersionListEntry(app_id, &app);
        const Result rc_available = avmGetHighestAvailableVersion(app_id, patch_id, &available);
        const Result rc_required = avmGetHighestRequiredVersion(app_id, patch_id, &required);
        avmGetLaunchRequiredVersion(app_id, &launch);
        log_write("[launch version] %s %016lX: check 0x%X, update entry %u/%u, game entry %u/%u, "
                  "available %u (0x%X), required %u (0x%X), launch %u\n",
                  when, app_id, rc_check, patch.version, patch.required, app.version, app.required,
                  available, rc_available, required, rc_required, launch);
    };
    log_state("before");
    if (const Result rc = LowerDlcRequiredVersion(app_id, installed, lowered); R_FAILED(rc)) {
        log_write("[launch version] dlc of %016lX not lowered: 0x%X\n", app_id, rc);
    }

    std::vector<AvmVersionListEntry> list(0x10000);
    u32 count{};
    R_TRY(avmListVersionList(list.data(), list.size(), &count));

    // ns first: avm answered 2188-0121 when its list already carried the same timestamp. The full
    // import below comes after, so nothing is lost if this call replaces the list.
    Result rc_ns_list = -1, rc_ns_list_app = -1;
    Service am{};
    const bool has_am = R_SUCCEEDED(nsGetApplicationManagerInterface(&am));
    ON_SCOPE_EXIT(if (has_am) serviceClose(&am));
    const auto ns_update_list = [&](u64 id) -> Result {
        char json[192];
        const int len = std::snprintf(json, sizeof(json),
            "{\"titles\":[{\"id\":\"%016lX\",\"required_version\":%u,\"version\":%u}],\"format_version\":1,\"last_modified\":%lu}",
            id, installed, installed, now);
        return serviceDispatch(&am, 35, // UpdateVersionList
            .buffer_attrs = { SfBufferAttr_HipcMapAlias | SfBufferAttr_In },
            .buffers = { { json, static_cast<size_t>(len) } });
    };
    if (has_am && count < list.size()) {
        rc_ns_list = ns_update_list(patch_id);
        rc_ns_list_app = ns_update_list(app_id);
    }

    Result rc_import = 0;
    if (count < list.size()) { // a full buffer may be truncated: importing it would drop entries
        list.resize(count);
        std::erase_if(list, [&](const AvmVersionListEntry& e) {
            return e.application_id == app_id || e.application_id == patch_id;
        });
        list.push_back({patch_id, installed, installed});
        list.push_back({app_id, installed, installed});

        AvmVersionListImporter importer{};
        R_TRY(avmGetVersionListImporter(&importer));
        ON_SCOPE_EXIT(avmVersionListImporterClose(&importer));
        rc_import = avmVersionListImporterSetTimestamp(&importer, now + 1);
        if (R_SUCCEEDED(rc_import)) {
            rc_import = avmVersionListImporterSetData(&importer, list.data(), static_cast<u32>(list.size()));
        }
        if (R_SUCCEEDED(rc_import)) {
            rc_import = avmVersionListImporterFlush(&importer);
        }
    }

    const Result rc_push = avmPushLaunchVersion(app_id, installed);
    avmUpgradeLaunchRequiredVersion(app_id, installed); // DBI calls it; nothing changes when not higher

    // ns keeps its own copy. libnx has no wrappers for these three; the layouts are DBI's. Log only.
    const struct { u32 version; u64 app_id; u64 zero; } in{installed, app_id, 0};
    Result rc_ns_push = -1, rc_ns_up = -1;
    if (has_am) {
        rc_ns_push = serviceDispatchIn(&am, 36, in); // PushLaunchVersion
    }
    Service ver{};
    if (R_SUCCEEDED(nsGetApplicationVersionInterface(&ver))) {
        rc_ns_up = serviceDispatchIn(&ver, 1, in); // UpgradeLaunchRequiredVersion
        serviceClose(&ver);
    }

    // read back: the console log shows which calls took effect
    AvmVersionListEntry entry{};
    u32 launch{}, count_after{};
    const Result rc_entry = avmGetVersionListEntry(patch_id, &entry);
    avmGetLaunchRequiredVersion(app_id, &launch);
    list.resize(0x10000);
    avmListVersionList(list.data(), list.size(), &count_after);
    log_write("[launch version] reset %016lX to %u: import 0x%X push 0x%X ns35 0x%X/0x%X ns36 0x%X ver1 0x%X | "
              "entry rc 0x%X version %u required %u, launch %u, list %u -> %u\n",
              app_id, installed, rc_import, rc_push, rc_ns_list, rc_ns_list_app, rc_ns_push, rc_ns_up,
              rc_entry, entry.version, entry.required, launch, count, count_after);
    log_state("after");
    R_TRY(rc_import);
    return rc_push;
}

Result MoveComponents(const std::vector<NsApplicationContentMetaStatus>& statuses, NcmStorageId target_storage, ui::ProgressBox* pbox) {
    u64 total{};
    for (const auto& status : statuses) {
        if (status.storageID == target_storage) {
            continue;
        }
        NcmContentMetaKey key{};
        std::vector<NcmContentInfo> infos;
        R_TRY(GetComponentContents(GetNcmDb(status.storageID), status, key, infos));
        total += SumContentSize(infos);
    }

    // same up-front space check as MoveApplication: a half-done move strands ncas.
    s64 nand_free{}, sd_free{};
    fs::GetStorageSpaces(&nand_free, nullptr, &sd_free, nullptr);
    const auto free_space = target_storage == NcmStorageId_SdCard ? sd_free : nand_free;
    R_UNLESS(free_space <= 0 || (u64)free_space > total, Result_GameMoveNotEnoughSpace);

    u64 done{};
    for (const auto& status : statuses) {
        R_TRY(pbox ? pbox->ShouldExitResult() : 0);
        if (pbox) {
            pbox->NewTransfer(i18n::get(ncm::GetReadableMetaTypeStr(status.meta_type)));
            pbox->UpdateTransfer(done, total);
        }
        R_TRY(MoveComponentImpl(status, target_storage, pbox, done, total));
    }
    R_SUCCEED();
}

Result MoveApplication(u64 app_id, NcmStorageId target_storage, ui::ProgressBox* pbox) {
    if (pbox) {
        pbox->NewTransfer("Preparing move"_i18n);
        pbox->UpdateTransfer(0, 1);
    }

    MovePlan plan;
    R_TRY(GetMovePlan(app_id, target_storage, plan));
    if (plan.move.empty()) {
        R_SUCCEED();
    }

    // refuse up front rather than filling the target and failing halfway: a
    // partial move leaves ncas stranded on both storages.
    s64 nand_free{}, sd_free{};
    fs::GetStorageSpaces(&nand_free, nullptr, &sd_free, nullptr);
    const auto free_space = target_storage == NcmStorageId_SdCard ? sd_free : nand_free;
    R_UNLESS(free_space <= 0 || (u64)free_space > plan.move_size, Result_GameMoveNotEnoughSpace);

    u64 done{};

    for (const auto& entry : plan.move) {
        R_TRY(pbox ? pbox->ShouldExitResult() : 0);
        R_TRY(MoveComponentImpl(entry.status, target_storage, pbox, done, plan.move_size));
    }

    R_SUCCEED();
}

} // namespace sphaira::title
