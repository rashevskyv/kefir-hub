#include "title_nsp.hpp"
#include "merged_nsp_tag.hpp"
#include "title_export_name.hpp"
#include "title_info.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "log.hpp"
#include "utils/utils.hpp"

#include "yati/nx/ncm.hpp"
#include "yati/nx/nca.hpp"
#include "yati/nx/es.hpp"
#include "yati/nx/keys.hpp"
#include "yati/container/nsp.hpp"

#include <algorithm>
#include <cstring>
#include <ranges>
#include <span>

namespace sphaira::title {

auto ReadDisplayVersion(const NsApplicationContentMetaStatus& status) -> std::string {
    if (status.meta_type != NcmContentMetaType_Application && status.meta_type != NcmContentMetaType_Patch) {
        return {}; // add-on content has no control data
    }
    u64 program_id;
    fs::FsPath path;
    char display[sizeof(NacpStruct::display_version) + 1]{};
    if (R_FAILED(GetControlPathFromStatus(status, &program_id, &path))
        || R_FAILED(nca::ParseControl(path, program_id, display, sizeof(NacpStruct::display_version), nullptr, offsetof(NacpStruct, display_version)))) {
        return {};
    }
    return display;
}

// the same for a component whose contents are already listed: the control nca is read by its exact
// content id, so an update that is only on the game card (no latest meta key) still gets its version.
auto ReadDisplayVersion(const ContentInfoEntry& info) -> std::string {
    const auto it = std::ranges::find_if(info.content_infos, [](const NcmContentInfo& c) {
        return c.content_type == NcmContentType_Control;
    });
    if (it == info.content_infos.end()) {
        log_write("[NSP] no control nca for %016lX\n", info.status.application_id);
        return {};
    }

    auto& cs = GetNcmCs(info.status.storageID);
    u64 program_id;
    fs::FsPath path;
    char display[sizeof(NacpStruct::display_version) + 1]{};
    auto rc = ncmContentStorageGetProgramId(&cs, &program_id, &it->content_id, static_cast<FsContentAttributes>(it->attr & FsContentAttributes_All));
    if (R_SUCCEEDED(rc)) {
        rc = ncmContentStorageGetPath(&cs, path.s, sizeof(path), &it->content_id);
    }
    if (R_SUCCEEDED(rc)) {
        rc = nca::ParseControl(path, program_id, display, sizeof(NacpStruct::display_version), nullptr, offsetof(NacpStruct, display_version));
    }
    if (R_FAILED(rc)) {
        log_write("[NSP] display version of %016lX storage %u not readable: 0x%X\n", info.status.application_id, info.status.storageID, rc);
        return {};
    }
    return display;
}

namespace {

auto isRightsIdValid(FsRightsId id) -> bool {
    FsRightsId empty_id{};
    return 0 != std::memcmp(std::addressof(id), std::addressof(empty_id), sizeof(id));
}

auto InRange(s64 off, s64 offset, s64 size) -> bool {
    return off < offset + size && off >= offset;
}

auto ClipSize(s64 off, s64 size, s64 file_size) -> s64 {
    return std::min(size, file_size - off);
}

auto BuildNspPath(const char* name, const ContentInfoEntry& info, bool app_folder) -> fs::FsPath {
    const auto& status = info.status;
    const std::string safe_name = ResolveExportTitleName(name, status.application_id);

    std::string version;
    if (status.meta_type == NcmContentMetaType_Patch) {
        if (const auto display = ReadDisplayVersion(info); !display.empty()) {
            version = display + " ";
        }
    }

    fs::FsPath path;
    if (app_folder) {
        std::snprintf(path, sizeof(path), "%s/%s %s[%016lX][v%u][%s].nsp", safe_name.c_str(), safe_name.c_str(), version.c_str(), status.application_id, status.version, ncm::GetMetaTypeShortStr(status.meta_type));
    } else {
        std::snprintf(path, sizeof(path), "%s %s[%016lX][v%u][%s].nsp", safe_name.c_str(), version.c_str(), status.application_id, status.version, ncm::GetMetaTypeShortStr(status.meta_type));
    }

    return path;
}

// eShop games and DBI installs keep a personalized ticket: there is no common one to read. Fall back to
// the personalized ticket (PatchTicket turns it into a common one) with the common certificate chain.
Result GetTicketAndCert(const FsRightsId& rights_id, TikEntry& entry) {
    u64 tik_size{}, cert_size{};
    if (R_SUCCEEDED(es::GetCommonTicketAndCertificateSize(&tik_size, &cert_size, &rights_id))) {
        entry.tik_data.resize(tik_size);
        entry.cert_data.resize(cert_size);
        R_TRY(es::GetCommonTicketAndCertificateData(&tik_size, &cert_size, entry.tik_data.data(), entry.tik_data.size(), entry.cert_data.data(), entry.cert_data.size(), &rights_id));
        R_SUCCEED();
    }
    log_write("[NSP] no common ticket for %s, trying the personalized one\n", utils::hexIdToStr(rights_id).str);
    R_TRY(es::GetPersonalizedTicketSize(&tik_size, &rights_id));
    entry.tik_data.resize(tik_size);
    R_TRY(es::GetPersonalizedTicketData(&tik_size, entry.tik_data.data(), entry.tik_data.size(), &rights_id));
    entry.tik_data.resize(tik_size);
    return es::GetAnyCommonCertificate(entry.cert_data);
}

Result BuildNspEntryFromInfoEntries(const char* name, const fs::FsPath& path, std::span<const ContentInfoEntry> content_entries, const keys::Keys& keys, NspEntry& out) {
    out = {};
    out.application_name = name;
    out.path = path;
    s64 offset{};

    std::vector<NcmContentId> added_content_ids;
    for (const auto& info : content_entries) {
        for (const auto& e : info.content_infos) {
            const auto it = std::ranges::find_if(added_content_ids, [&e](const auto& id) {
                return 0 == std::memcmp(&id, &e.content_id, sizeof(id));
            });
            if (it != added_content_ids.end()) {
                continue;
            }
            added_content_ids.push_back(e.content_id);

            char nca_name[0x200];
            std::snprintf(nca_name, sizeof(nca_name), "%s%s", utils::hexIdToStr(e.content_id).str, e.content_type == NcmContentType_Meta ? ".cnmt.nca" : ".nca");

            const auto size = ncm::GetContentSize(&GetNcmCs(info.status.storageID), e);

            out.collections.emplace_back(nca_name, offset, size);
            out.nca_storage.push_back({e.content_id, info.status.storageID});
            offset += size;
        }
    }

    std::vector<FsRightsId> added_rights_ids;
    for (const auto& info : content_entries) {
        for (const auto& ncm_rights_id : info.ncm_rights_id) {
            const auto rights_id = ncm_rights_id.rights_id;
            const auto key_gen = ncm_rights_id.key_generation;

            const auto it = std::ranges::find_if(added_rights_ids, [&rights_id](const auto& id) {
                return 0 == std::memcmp(&id, &rights_id, sizeof(id));
            });
            if (it != added_rights_ids.end()) {
                continue;
            }
            added_rights_ids.push_back(rights_id);

            TikEntry entry{rights_id, key_gen};
#ifdef __SWITCH2__
            // probe: es and keys are unproven there. A failed ticket leaves the NSP without it (logged).
            if (const Result rc = GetTicketAndCert(rights_id, entry); R_FAILED(rc)) {
                log_write("[NSP sw2] ticket %s gen %u: 0x%X, dumped without ticket\n", utils::hexIdToStr(rights_id).str, key_gen, rc);
                continue;
            }
            if (const Result rc = es::PatchTicket(entry.tik_data, entry.cert_data, key_gen, keys, App::GetApp()->m_dump_convert_to_common_ticket.Get()); R_FAILED(rc)) {
                log_write("[NSP sw2] ticket %s patch: 0x%X, kept as read\n", utils::hexIdToStr(rights_id).str, rc);
            } else {
                log_write("[NSP sw2] ticket %s gen %u: ok (%zu bytes)\n", utils::hexIdToStr(rights_id).str, key_gen, entry.tik_data.size());
            }
#else
            R_TRY(GetTicketAndCert(rights_id, entry));

            // patch fake ticket / convert personalised to common if needed.
            R_TRY(es::PatchTicket(entry.tik_data, entry.cert_data, key_gen, keys, App::GetApp()->m_dump_convert_to_common_ticket.Get()));
#endif

            char tik_name[0x200];
            std::snprintf(tik_name, sizeof(tik_name), "%s%s", utils::hexIdToStr(rights_id).str, ".tik");

            char cert_name[0x200];
            std::snprintf(cert_name, sizeof(cert_name), "%s%s", utils::hexIdToStr(rights_id).str, ".cert");

            out.collections.emplace_back(tik_name, offset, entry.tik_data.size());
            offset += entry.tik_data.size();

            out.collections.emplace_back(cert_name, offset, entry.cert_data.size());
            offset += entry.cert_data.size();

            out.tickets.emplace_back(entry);
        }
    }

    out.nsp_data = yati::container::Nsp::Build(out.collections, out.nsp_size);
    R_SUCCEED();
}

} // namespace

Result BuildContentEntry(const NsApplicationContentMetaStatus& status, ContentInfoEntry& out) {
    auto& cs = GetNcmCs(status.storageID);
    auto& db = GetNcmDb(status.storageID);
    // ncm::GetAppId leaves a DLC update (DataPatch) id as is: its game is the DLC's game,
    // so the search below found nothing (0x59F9, Hollow Knight on v0.14.457).
    const u64 app_id = status.meta_type == NcmContentMetaType_DataPatch
        ? ((status.application_id & ~u64{0xFFF}) ^ 0x1000)
        : ncm::GetAppId(status.meta_type, status.application_id);

    auto id_min = status.application_id;
    auto id_max = status.application_id;
    // workaround N bug where they don't check the full range in the ID filter.
    // https://github.com/Atmosphere-NX/Atmosphere/blob/1d3f3c6e56b994b544fc8cd330c400205d166159/libraries/libstratosphere/source/ncm/ncm_on_memory_content_meta_database_impl.cpp#L22
    if (status.storageID == NcmStorageId_None || status.storageID == NcmStorageId_GameCard) {
        id_min -= 1;
        id_max += 1;
    }

    s32 meta_total;
    s32 meta_entries_written;
    NcmContentMetaKey key;
    R_TRY(ncmContentMetaDatabaseList(std::addressof(db), std::addressof(meta_total), std::addressof(meta_entries_written), std::addressof(key), 1, (NcmContentMetaType)status.meta_type, app_id, id_min, id_max, NcmContentInstallType_Full));
    log_write("ncmContentMetaDatabaseList(): AppId: %016lX Id: %016lX total: %d written: %d storageID: %u key.id %016lX\n", app_id, status.application_id, meta_total, meta_entries_written, status.storageID, key.id);
    R_UNLESS(meta_total == 1, Result_GameMultipleKeysFound);
    R_UNLESS(meta_entries_written == 1, Result_GameMultipleKeysFound);

    std::vector<NcmContentInfo> cnmt_infos;
    for (s32 i = 0; ; i++) {
        s32 entries_written;
        NcmContentInfo info_out;
        R_TRY(ncmContentMetaDatabaseListContentInfo(std::addressof(db), std::addressof(entries_written), std::addressof(info_out), 1, std::addressof(key), i));

        if (!entries_written) {
            break;
        }

        // check if we need to fetch tickets.
        NcmRightsId ncm_rights_id;
#ifdef __SWITCH2__
        // Switch 2 fs rejects the All mask (InvalidArgument); it wants the content's own attributes.
        // tickets are not shown there, so a failed read only leaves the rights id empty.
        if (R_FAILED(ncmContentStorageGetRightsIdFromContentId(std::addressof(cs), std::addressof(ncm_rights_id), std::addressof(info_out.content_id), static_cast<FsContentAttributes>(info_out.attr & 0x0F)))) {
            log_write("[NSP sw2] rights id of %016lX not readable, no ticket\n", status.application_id);
            ncm_rights_id = {};
        }
#else
        R_TRY(ncmContentStorageGetRightsIdFromContentId(std::addressof(cs), std::addressof(ncm_rights_id), std::addressof(info_out.content_id), FsContentAttributes_All));
#endif

        if (isRightsIdValid(ncm_rights_id.rights_id)) {
            const auto it = std::ranges::find_if(out.ncm_rights_id, [&ncm_rights_id](auto& e){
                return !std::memcmp(&e, &ncm_rights_id, sizeof(ncm_rights_id));
            });

            if (it == out.ncm_rights_id.end()) {
                out.ncm_rights_id.emplace_back(ncm_rights_id);
            }
        }

        if (info_out.content_type == NcmContentType_Meta) {
            cnmt_infos.emplace_back(info_out);
        } else {
            out.content_infos.emplace_back(info_out);
        }
    }

    // append cnmt at the end of the list, following StandardNSP spec.
    out.content_infos.insert_range(out.content_infos.end(), cnmt_infos);
    out.status = status;
    R_SUCCEED();
}

// todo: benchmark manual sdcard read and decryption vs ncm.
Result NspEntry::Read(void* buf, s64 off, s64 size, u64* bytes_read) {
    *bytes_read = 0;

    // past the end of the nsp, report eof rather than failing the transfer.
    if (off < 0 || off >= nsp_size) {
        R_SUCCEED();
    }

    if (off < (s64)nsp_data.size()) {
        *bytes_read = size = ClipSize(off, size, nsp_data.size());
        std::memcpy(buf, nsp_data.data() + off, size);
        R_SUCCEED();
    }

    // adjust offset.
    off -= nsp_data.size();

    for (const auto& collection : collections) {
        if (InRange(off, collection.offset, collection.size)) {
            // adjust offset relative to the collection.
            off -= collection.offset;
            *bytes_read = size = ClipSize(off, size, collection.size);

            if (collection.name.ends_with(".nca")) {
                const auto id = ncm::GetContentIdFromStr(collection.name.c_str());
                const auto gen = std::ranges::find_if(generated, [&id](const auto& g) {
                    return 0 == std::memcmp(&g.content_id, &id, sizeof(id));
                });
                if (gen != generated.end()) {
                    return gen->data->Read(buf, off, size, bytes_read);
                }
                const auto it = std::ranges::find_if(nca_storage, [&id](const auto& entry) {
                    return 0 == std::memcmp(&entry.content_id, &id, sizeof(id));
                });
                R_UNLESS(it != nca_storage.end(), Result_GameBadReadForDump);
                auto& cs = GetNcmCs(it->storage_id);
#ifdef __SWITCH2__
                const Result rc = ncmContentStorageReadContentIdFile(&cs, buf, size, &id, off);
                if (R_FAILED(rc) || off == 0) {
                    log_write("[NSP sw2] read %s storage %u off %ld: 0x%X\n", collection.name.c_str(), it->storage_id, off, rc);
                }
                return rc;
#else
                return ncmContentStorageReadContentIdFile(&cs, buf, size, &id, off);
#endif
            } else if (collection.name.ends_with(".tik") || collection.name.ends_with(".cert")) {
                FsRightsId id;
                keys::parse_hex_key(&id, collection.name.c_str());

                const auto it = std::ranges::find_if(tickets, [&id](auto& e){
                    return !std::memcmp(&id, &e.id, sizeof(id));
                });
                R_UNLESS(it != tickets.end(), Result_GameBadReadForDump);

                const auto& data = collection.name.ends_with(".tik") ? it->tik_data : it->cert_data;
                std::memcpy(buf, data.data() + off, size);
                R_SUCCEED();
            }
        }
    }

    log_write("did not find collection...\n");
    *bytes_read = 0;
    return 0x1;
}

Result BuildNspEntries(u64 app_id, const char* name, u32 flags, bool app_folder, std::vector<NspEntry>& out) {
    // tickets come from es; the MTP drive builds NSPs without any menu having opened it first.
#ifdef __SWITCH2__
    // probe: log and go on, the ticket step below then fails per rights id and is logged there.
    const Result es_rc = es::Initialize();
    log_write("[NSP sw2] es init 0x%X\n", es_rc);
    ON_SCOPE_EXIT(if (R_SUCCEEDED(es_rc)) es::Exit());
#else
    R_TRY(es::Initialize());
    ON_SCOPE_EXIT(es::Exit());
#endif

    MetaEntries meta_entries;
    R_TRY(GetMetaEntries(app_id, meta_entries, flags));

    keys::Keys keys;
#ifdef __SWITCH2__
    log_write("[NSP sw2] keys 0x%X\n", keys::parse_keys(keys, true));
#else
    R_TRY(keys::parse_keys(keys, true));
#endif

    Result first_rc = 0;
    for (const auto& status : meta_entries) {
        // one broken component (missing ticket, odd meta) must not hide the rest of the game.
        ContentInfoEntry info;
        NspEntry nsp;
        Result rc = BuildContentEntry(status, info);
        if (R_SUCCEEDED(rc)) {
            rc = BuildNspEntryFromInfoEntries(name, BuildNspPath(name, info, app_folder), std::span(&info, 1), keys, nsp);
        }
        if (R_FAILED(rc)) {
            log_write("[NSP] %016lX type %u skipped: 0x%X\n", status.application_id, status.meta_type, rc);
            first_rc = first_rc ? first_rc : rc;
            continue;
        }
        nsp.status = info.status;
        out.emplace_back(std::move(nsp));
    }
    if (out.empty() && first_rc) {
        return first_rc;
    }

    R_UNLESS(!out.empty(), Result_GameNoNspEntriesBuilt);
    R_SUCCEED();
}

Result BuildMergedNspEntry(u64 app_id, const char* name, NspEntry& out) {
    constexpr u32 default_flags = ContentFlag_Application | ContentFlag_Patch | ContentFlag_AddOnContent;
    return BuildMergedNspEntry(app_id, name, default_flags, out);
}

Result BuildMergedNspEntry(u64 app_id, const char* name, u32 flags, NspEntry& out, const ContentEdit& edit) {
    constexpr u32 supported_flags = ContentFlag_Application | ContentFlag_Patch | ContentFlag_AddOnContent;
    flags &= supported_flags;
    R_UNLESS(flags, Result_GameNoNspEntriesBuilt);

    R_TRY(es::Initialize());
    ON_SCOPE_EXIT(es::Exit());

    MetaEntries meta_entries;
    R_TRY(GetMetaEntries(app_id, meta_entries, flags));

    const NsApplicationContentMetaStatus* base_status = nullptr;
    const NsApplicationContentMetaStatus* highest_patch_status = nullptr;
    std::vector<const NsApplicationContentMetaStatus*> dlc_statuses;

    for (const auto& status : meta_entries) {
        if ((flags & ContentFlag_Application) && status.meta_type == NcmContentMetaType_Application) {
            base_status = &status;
        } else if ((flags & ContentFlag_Patch) && status.meta_type == NcmContentMetaType_Patch) {
            if (!highest_patch_status || status.version > highest_patch_status->version) {
                highest_patch_status = &status;
            }
        } else if ((flags & ContentFlag_AddOnContent) && status.meta_type == NcmContentMetaType_AddOnContent) {
            dlc_statuses.push_back(&status);
        }
    }

    std::vector<NsApplicationContentMetaStatus> selected_metas;
    if (base_status) {
        selected_metas.push_back(*base_status);
    }
    if (highest_patch_status) {
        selected_metas.push_back(*highest_patch_status);
    }
    for (const auto* dlc : dlc_statuses) {
        selected_metas.push_back(*dlc);
    }

    R_UNLESS(!selected_metas.empty(), Result_GameNoNspEntriesBuilt);

    keys::Keys keys;
    R_TRY(keys::parse_keys(keys, true));

    // every game belongs in the merged folder: a component that cannot be built (no ticket, odd meta)
    // is left out and logged instead of dropping the whole game.
    bool has_base = false;
    bool has_patch = false;
    u32 patch_version = 0;
    u32 dlc_count = 0;
    Result first_rc = 0;
    std::vector<ContentInfoEntry> content_entries;
    for (const auto& status : selected_metas) {
        ContentInfoEntry info;
        NspEntry probe;
        Result rc = BuildContentEntry(status, info);
        if (R_SUCCEEDED(rc)) {
            rc = BuildNspEntryFromInfoEntries(name, "probe.nsp", std::span(&info, 1), keys, probe);
        }
        if (R_FAILED(rc)) {
            log_write("[NSP] merged %016lX type %u skipped: 0x%X\n", status.application_id, status.meta_type, rc);
            first_rc = first_rc ? first_rc : rc;
            continue;
        }
        has_base |= status.meta_type == NcmContentMetaType_Application;
        if (status.meta_type == NcmContentMetaType_Patch) {
            has_patch = true;
            patch_version = status.version;
        }
        dlc_count += status.meta_type == NcmContentMetaType_AddOnContent;
        content_entries.push_back(std::move(info));
    }
    if (content_entries.empty()) {
        return first_rc ? first_rc : Result_GameNoNspEntriesBuilt;
    }

    const std::string safe_name = ResolveExportTitleName(name, app_id);
    const std::string filename = FormatMergedNspFilename(safe_name, app_id, has_base, has_patch, patch_version, dlc_count);
    fs::FsPath path = filename.c_str();

    std::vector<NspEntry::Generated> generated;
    if (edit) {
        R_TRY(edit(content_entries, generated));
    }
    R_TRY(BuildNspEntryFromInfoEntries(name, path, content_entries, keys, out));
    out.generated = std::move(generated);
    R_SUCCEED();
}

} // namespace sphaira::title
