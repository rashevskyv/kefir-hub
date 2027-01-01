// A game's ExeFS and RomFS in the file browser (Switch 2 build only). The system decrypts them
// as for a dump (sw2_dump.cpp), so no keys are needed; a stdio device serves the open files.
#include "sw2_dump.hpp"
#include "sw2_dump_internal.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"

#include <switch.h>
#include <memory>
#include <utility>

namespace sphaira::sw2dump {
namespace {

// ponytail: one component at a time, mounted until the next one or the exit of the Hub.
std::unique_ptr<Part> g_browsed; // holds the license of the title key
const char* g_device{};
bool g_romfs_device{}; // mounted by libnx's romfs, not by fsdev
bool g_fsldr{};        // what fsp-ldr opens belongs to its session

// gives one file system of the part to a device, which closes it from now on.
Result Mount(Part& p, bool exefs) {
    const char* name = exefs ? "sw2exe" : "sw2rom";
    const bool storage = !exefs && p.rom_storage;
    (exefs ? p.has_exefs : p.has_romfs) = false; // libnx closes it, also when it fails
    if (storage) {
        R_TRY(romfsMountFromStorage(p.rom.storage, 0, name));
    } else {
        R_UNLESS(fsdevMountDevice(name, exefs ? p.exefs : p.romfs) != -1, MAKERESULT(Module_Libnx, LibnxError_OutOfMemory));
    }
    g_device = name;
    g_romfs_device = storage;
    R_SUCCEED();
}

void OpenBrowser(const std::string& title, bool exefs) {
    if (const Result rc = Mount(*g_browsed, exefs); R_FAILED(rc)) {
        log_write_error("[sw2browse] %016lX mount %s: 0x%X", g_browsed->status.application_id, exefs ? "exefs" : "romfs", rc);
        CloseBrowse();
        App::PushErrorBox(rc, "The game files could not be opened."_i18n);
        return;
    }
    namespace fb = ui::menu::filebrowser;
    const std::string root = std::string{g_device} + ":/";
    const fb::FsEntry entry{title + (exefs ? " - ExeFS" : " - RomFS"), root, fb::FsType::Stdio, fb::FsEntryFlag_ReadOnly};
    App::Push<fb::Menu>(ui::menu::MenuFlag_None, entry, root);
}

} // namespace

Result OpenRunningStorage(FsStorage& out, u64 app_id) {
    // only for the game the Hub runs in the place of. As NaGaa95/sphaira 1.1.8: an own fsp-srv
    // session bound to this process (kaiHEN's one is not), command 200, else 205 with program 0.
    u64 program_id{};
    svcGetInfo(&program_id, InfoType_ProgramId, CUR_PROCESS_HANDLE, 0);
    R_UNLESS((program_id & 0x00FFFFFFFFFFF000) == (app_id & 0x00FFFFFFFFFFF000), FsError_NotImplemented);

    Handle handle;
    R_TRY(smGetServiceOriginal(&handle, smEncodeName("fsp-srv")));
    Service fs;
    serviceCreate(&fs, handle);
    ON_SCOPE_EXIT(serviceClose(&fs));
    const u64 pid{};
    R_TRY(serviceDispatchIn(&fs, 1, pid, .in_send_pid = true));
    Result rc = serviceDispatch(&fs, 200, .out_num_objects = 1, .out_objects = &out.s);
    if (R_FAILED(rc)) {
        log_write("[sw2browse] data storage of this process 0x%X\n", rc);
        const u8 program_index{};
        rc = serviceDispatchIn(&fs, 205, program_index, .out_num_objects = 1, .out_objects = &out.s);
    }
    log_write("[sw2browse] romfs %016lX of this process 0x%X\n", app_id, rc);
    return rc;
}

void Browse(u64 app_id, u64 meta_id, const std::string& title) {
    CloseBrowse();
    if (const Result rc = fsldrInitialize(); R_FAILED(rc)) {
        log_write_error("[sw2browse] fsldr 0x%X", rc);
        App::PushErrorBox(rc, "The game files could not be opened."_i18n);
        return;
    }
    g_fsldr = true;

    auto parts = std::make_shared<std::vector<std::unique_ptr<Part>>>();
    App::Push<ui::ProgressBox>(0, "Open in file browser"_i18n, title, [app_id, meta_id, parts](auto pbox) -> Result {
        Progress pr{pbox};
        return OpenParts(app_id, {meta_id}, false, true, *parts, pr);
    }, [meta_id, title, parts](Result rc) {
        if (R_FAILED(rc)) {
            log_write_error("[sw2browse] %016lX nothing to open: 0x%X", meta_id, rc);
            CloseBrowse();
            App::PushErrorBox(rc, "The game files could not be opened."_i18n);
            return;
        }
        g_browsed = std::move(parts->front());
        if (!g_browsed->has_exefs || !g_browsed->has_romfs) {
            OpenBrowser(title, g_browsed->has_exefs);
            return;
        }
        App::Push<ui::PopupList>(title, ui::PopupList::Items{"ExeFS", "RomFS"}, [title](std::optional<s64> index) {
            if (index) {
                OpenBrowser(title, *index == 0);
            }
        });
    });
}

void CloseBrowse() {
    if (const auto* device = std::exchange(g_device, nullptr)) {
        if (g_romfs_device) {
            romfsUnmount(device);
        } else {
            fsdevUnmountDevice(device);
        }
    }
    g_browsed.reset();
    if (std::exchange(g_fsldr, false)) {
        fsldrExit();
    }
}

} // namespace sphaira::sw2dump
