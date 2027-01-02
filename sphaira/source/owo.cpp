// creates and installs nca's on the fly
// based on hacbrewpack (romfs creation) and yati (installation)
#include <switch.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <memory>
#include <string>
#include <string_view>
#include <span>

#include "yati/nx/nca.hpp"
#include "yati/nx/ncm.hpp"
#include "yati/nx/ns.hpp"
#include "yati/nx/es.hpp"
#include "yati/nx/keys.hpp"
#include "yati/nx/crypto.hpp"

#include "owo_internal.hpp"
#include "forwarder_auto_plan.hpp"
#ifndef __SWITCH2__
#include "launch32.hpp"
#include "nro.hpp"
#endif
#include "defines.hpp"
#include "app.hpp"
#include "content_changes.hpp"
#include "nacp_util.hpp"
#include "image.hpp"
#include "ui/progress_box.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "fs_diag.hpp"

namespace sphaira {
namespace {

constexpr const u8 HBL_MAIN_DATA[]{
    #embed <exefs/main>
};

constexpr const u8 HBL_NPDM_DATA[]{
    #embed <exefs/main.npdm>
};

} // namespace

#ifndef __SWITCH2__
auto build_hbl32_exefs(FileEntries& entries, NpdmPatch patch, launch32::Layout layout) -> Result {
    static constexpr u8 main_data[]{
        #embed <hbl32/main>
    };
    static constexpr u8 npdm_data[]{
        #embed <hbl32/main.npdm>
    };
    add_file_entry(entries, "main", main_data);
    add_file_entry(entries, "main.npdm", npdm_data);
    std::memset(patch.title_name, 0, sizeof(patch.title_name));
    std::snprintf(patch.title_name, sizeof(patch.title_name), "%s", launch32::NpdmName(layout));
    // a layout needs the alias region.
    if (patch.address_space != ForwarderAddressSpace::Bit32NoAlias || layout != launch32::Layout::None) {
        patch.address_space = ForwarderAddressSpace::Bit32;
    }
    R_UNLESS(patch_npdm(entries[1].data, patch), Result_OwoBadArgs);
    R_SUCCEED();
}
#endif

auto owo_default_title_id(const std::string& nro_path, const std::string& args) -> u64 {
    u64 hash_data[SHA256_HASH_SIZE / sizeof(u64)];
    const auto hash_path = nro_path + args;
    sha256CalculateHash(hash_data, hash_path.data(), hash_path.length());
    return 0x0500000000000000 | (hash_data[0] & 0x00FFFFFFFFFFF000);
}

namespace {

// ns refused what was just written (report 101: Fs 2002-4058). Did the card change the files, or does the
// console reject correct ones (signature patches)?
void LogStoredNcas(NcmStorageId storage_id, const std::vector<NcaEntry>& entries) {
    NcmContentStorage cs;
    if (const auto rc = ncmOpenContentStorage(&cs, storage_id); R_FAILED(rc)) {
        log_write_error("[OWO] stored NCAs not checked: 0x%X", rc);
        return;
    }
    ON_SCOPE_EXIT(ncmContentStorageClose(&cs));
    for (const auto& nca : entries) {
        NcmContentId id;
        std::memcpy(&id, nca.hash, sizeof(id));
        std::vector<u8> stored(nca.data.size());
        const auto rc = ncmContentStorageReadContentIdFile(&cs, stored.data(), stored.size(), &id, 0);
        log_write_error("[OWO] stored NCA type %u, %zu bytes: 0x%X, %s", nca.type, stored.size(), rc,
            R_FAILED(rc) ? "not read" : stored == nca.data ? "same as written" : "differs");
    }
}

auto install_forwader_internal(ui::ProgressBox* pbox, OwoConfig& config, NcmStorageId storage_id, bool recreate_hub) -> Result {
    if (pbox) {
        pbox->SetTitle(config.name);
        pbox->SetImageDataConst(config.icon);
    }

    R_UNLESS(!config.nro_path.empty(), Result_OwoBadArgs);
    R_UNLESS(!config.icon.empty(), Result_OwoBadArgs);

    fs_diag::JobStep step{"OWO"}; // one code covers many steps: errors.txt names the one that failed (issue 72)
    step("start services and read keys");

    R_TRY(splCryptoInitialize());
    ON_SCOPE_EXIT(splCryptoExit());

    R_TRY(ncmInitialize());
    ON_SCOPE_EXIT(ncmExit());

    R_TRY(nsInitialize());
    ON_SCOPE_EXIT(nsExit());

    keys::Keys keys;
    R_TRY(keys::parse_keys(keys, false));

    // fix args to include nro path
    if (config.args.empty()) {
        config.args = config.nro_path;
    } else {
        config.args = config.nro_path + ' ' + config.args;
    }

    // create tid by using explicit id or a hash over path + args
    const u64 default_tid = owo_default_title_id(config.nro_path, config.args);
    const u64 tid = config.title_id.value_or(default_tid);
    const u64 old_tid = 0x0100000000000000 | (tid & 0x00FFFFFFFFFFF000);

    std::vector<NcaEntry> nca_entries;

    // the editor sets these per-forwarder, everyone else takes the global defaults.
    const auto options = config.options.value_or(App::GetForwarderOptions());

    step("build the NCAs");
    // create program
    if (config.program_nca.empty()) {
        if (pbox) {
            pbox->NewTransfer("Creating Program"_i18n).UpdateTransfer(0, 8);
        }
        FileEntries exefs;
        NpdmPatch patch{};
        patch.tid = tid;
        patch.address_space = options.address_space;
        patch.svc_debug_mode = options.svc_debug_mode;
        patch.core_mode = options.core_mode;
        std::string_view next_path = config.nro_path;
#ifndef __SWITCH2__
        // Check here too: silent installs bypass the editor. Keep argv and the title hash quoted.
        const auto path = launch32::Unquote(next_path);
        bool arm32{};
        if (tid != forwarder_auto::KEFIR_HUB_FORWARDER_TID) {
            R_TRY(nro_is_32bit(nro_normalise_path(std::string{path}), arm32));
        }
        if (arm32) {
            R_UNLESS(path.size() < FS_MAX_PATH && config.args.size() < 2048, Result_OwoBadArgs);
            next_path = path;
            const auto layout = launch32::ReadLayout(nro_normalise_path(std::string{path}));
            if (!config.options && launch32::WantsFourCores(layout)) {
                patch.core_mode = CpuCoreMode::Four;
            }
            R_TRY(build_hbl32_exefs(exefs, patch, layout));
        } else
#endif
        {
            add_file_entry(exefs, "main", HBL_MAIN_DATA);
            add_file_entry(exefs, "main.npdm", HBL_NPDM_DATA);
            R_UNLESS(patch_npdm(exefs[1].data, patch), Result_OwoBadArgs);
        }

        FileEntries romfs;
        add_file_entry(romfs, "/nextArgv", config.args.data(), config.args.length());
        add_file_entry(romfs, "/nextNroPath", next_path.data(), next_path.size());

        FileEntries logo;
        if (!config.logo.empty()) {
            add_file_entry(logo, "NintendoLogo.png", config.logo);
        }
        if (!config.gif.empty()) {
            add_file_entry(logo, "StartupMovie.gif", config.gif);
        }

        nca_entries.emplace_back(
            create_program_nca(tid, keys, exefs, romfs, logo)
        );
    } else {
        nca_entries.emplace_back(
            BufHelper{config.program_nca}, NcmContentType_Program
        );
    }

    // create control
    {
        if (pbox) {
            pbox->NewTransfer("Creating Control"_i18n).UpdateTransfer(1, 8);
        }
        // patch nacp
        NcapPatch nacp_patch{};
        nacp_patch.tid = tid;
        nacp_patch.name = config.name;
        nacp_patch.author = config.author;
        nacp_patch.profile_selection = options.profile_selection;
        nacp_patch.screenshot = options.screenshot;
        nacp_patch.video_capture = options.video_capture;
        patch_nacp(config.nacp, nacp_patch);

        // a 111 KB icon (sotn.nro, quality 100) gave a grey HOME tile and 2137-7403 on launch;
        // a 19 KB one (DBI) works. Keep forwarder icons small.
        // ponytail: 32 KiB is a guess between the two, raise it if a real limit is found.
        constexpr std::size_t FORWARDER_ICON_MAX = 0x8000;
        if (auto fitted = ImageFitJpeg(config.icon, FORWARDER_ICON_MAX); !fitted.empty()) {
            log_write("[OWO] icon %zu -> %zu bytes\n", config.icon.size(), fitted.size());
            config.icon = std::move(fitted);
        }

        FileEntries romfs;
        add_file_entry(romfs, "/control.nacp", &config.nacp, sizeof(config.nacp));
        add_file_entry(romfs, "/icon_AmericanEnglish.dat", config.icon);

        nca_entries.emplace_back(
            create_control_nca(tid, keys, romfs)
        );
    }

    // create meta
    NcmContentMetaHeader content_meta_header;
    NcmContentMetaKey content_meta_key;
    ncm::ContentStorageRecord content_storage_record;
    NcmContentMetaData content_meta_data;
    {
        if (pbox) {
            pbox->NewTransfer("Creating Meta"_i18n).UpdateTransfer(2, 8);
        }
        const auto meta_entry = create_meta_nca(tid, keys, storage_id, nca_entries);

        nca_entries.emplace_back(meta_entry.nca_entry);
        content_meta_header = meta_entry.content_meta_header;
        content_meta_key = meta_entry.content_meta_key;
        content_storage_record = meta_entry.content_storage_record;
        content_meta_data = meta_entry.content_meta_data;
    }

    step("write the NCAs");
    // Build every replacement in memory before removing the existing Hub title.
    if (recreate_hub) {
        R_UNLESS(tid == forwarder_auto::KEFIR_HUB_FORWARDER_TID && App::IsApplet() && App::IsEmummc(), Result_OwoBadArgs);
        R_TRY(nsDeleteApplicationCompletely(tid));
    }

    // write ncas
    {
        NcmContentStorage cs;
        R_TRY(ncmOpenContentStorage(&cs, storage_id));
        ON_SCOPE_EXIT(ncmContentStorageClose(&cs));

        for (const auto& nca : nca_entries) {
            if (pbox) {
                pbox->NewTransfer("Writing Nca"_i18n).UpdateTransfer(3, 8);
            }
            NcmContentId content_id;
            NcmPlaceHolderId placeholder_id;
            std::memcpy(&content_id, nca.hash, sizeof(content_id));
            R_TRY(ncmContentStorageGeneratePlaceHolderId(&cs, &placeholder_id));
            ncmContentStorageDeletePlaceHolder(&cs, &placeholder_id);
            R_TRY(ncmContentStorageCreatePlaceHolder(&cs, &content_id, &placeholder_id, nca.data.size()));
            R_TRY(ncmContentStorageWritePlaceHolder(&cs, &placeholder_id, 0, nca.data.data(), nca.data.size()));
            ncmContentStorageDelete(&cs, &content_id);
            R_TRY(ncmContentStorageRegister(&cs, &content_id, &placeholder_id));
        }
    }

    step("update the ncm database");
    // setup database
    {
        if (pbox) {
            pbox->NewTransfer("Updating ncm database"_i18n).UpdateTransfer(4, 8);
        }
        NcmContentMetaDatabase db;
        R_TRY(ncmOpenContentMetaDatabase(&db, storage_id));
        ON_SCOPE_EXIT(ncmContentMetaDatabaseClose(&db));

        R_TRY(ncmContentMetaDatabaseSet(&db, &content_meta_key, &content_meta_data, sizeof(content_meta_data)));
        R_TRY(ncmContentMetaDatabaseCommit(&db));
    }

    step("push the application record");
    // push record
    {
        if (pbox) {
            pbox->NewTransfer("Pushing application record"_i18n).UpdateTransfer(5, 8);
        }
        Service srv{}, *srv_ptr = &srv;
        bool already_installed{};

        if (hosversionAtLeast(3,0,0)) {
            R_TRY(nsGetApplicationManagerInterface(&srv));
        } else {
            srv_ptr = nsGetServiceSession_ApplicationManagerInterface();
        }
        ON_SCOPE_EXIT(serviceClose(&srv));


        if (hosversionAtLeast(2,0,0)) {
            R_TRY(nsIsAnyApplicationEntityInstalled(tid, &already_installed));
        }

        // remove old id for forwarders.
        const auto rc = nsDeleteApplicationCompletely(old_tid);
        if (R_FAILED(rc) && rc != 0x410) { // not found
            App::Notify("Failed to remove old forwarder, please manually remove it!"_i18n);
        }

        // remove previous application record
        if (forwarder_auto::RemovePreviousRecord(recreate_hub, already_installed, hosversionBefore(2,0,0))) {
            const auto rc = ns::DeleteApplicationRecord(srv_ptr, tid);
            R_UNLESS(R_SUCCEEDED(rc) || hosversionBefore(2,0,0), rc);
        }

        R_TRY(ns::PushApplicationRecord(srv_ptr, tid, &content_storage_record, 1));

        // force flush
        if (already_installed || recreate_hub || hosversionBefore(2,0,0)) {
            const auto rc = ns::InvalidateApplicationControlCache(srv_ptr, tid);
            R_UNLESS(R_SUCCEEDED(rc) || hosversionBefore(2,0,0), rc);
        }
    }

    step("read back the control data");
    // ns must read the new control data, else HOME shows a grey tile that never loads.
    auto control = std::make_unique<NsApplicationControlData>();
    u64 control_size{};
    const auto read_rc = nsGetApplicationControlData(NsApplicationControlSource_Storage, tid, control.get(), sizeof(*control), &control_size);
    log_write("[OWO] %016lX control read back: 0x%X, %lu bytes\n", tid, read_rc, control_size);
    if (R_FAILED(read_rc)) {
        LogStoredNcas(storage_id, nca_entries);
    }
    R_TRY(read_rc);

    step.Done();
    R_SUCCEED();
}

} // namespace

auto install_forwarder(ui::ProgressBox* pbox, OwoConfig& config, NcmStorageId storage_id, bool recreate_hub) -> Result {
    ON_SCOPE_EXIT(NoteContentChange()); // a forwarder is an installed title too
    return install_forwader_internal(pbox, config, storage_id, recreate_hub);
}

auto install_forwarder(OwoConfig& config, NcmStorageId storage_id) -> Result {
    App::Push<ui::ProgressBox>(0, "Installing Forwarder"_i18n, config.name, [config, storage_id](auto pbox) mutable -> Result {
        return install_forwarder(pbox, config, storage_id);
    });
    R_SUCCEED();
}

} // namespace sphaira
