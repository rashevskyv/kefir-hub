#include "location.hpp"
#include "fs.hpp"
#include "app.hpp"
#include "i18n.hpp"
#include "utils/utils.hpp"
#include "utils/devoptab_mtp.hpp"
#include "haze_helper.hpp"

#include <cstring>
#include <minIni.h>
#include <string>
#include <usbhsfs.h>
#if DOCS_DEMO
#include "demo/demo_data.hpp"
#endif

namespace sphaira::location {
namespace {

// every caller of GetStdio() runs on the ui thread, so anything blocking in
// here is a frozen frame.
void EnsureUsbHsFsInitialized() {
    // MTP and usb host storage both want the usb port; only one can have it.
    // haze::Exit() hands it back and, when the drive is enabled, re-initializes
    // usbhsfs on its way out -- so the check below then finds it already up.
    if (haze::IsRunning()) {
        UsbState usb_state{};
        const bool pc = R_SUCCEEDED(usbDsGetState(&usb_state)) && usb_state == UsbState_Configured;
        if (pc) {
            // a PC is in the middle of an MTP session; listing USB would drop it.
            return;
        }
        log_write("[USB_HOST] haze MTP server idle; stopping haze to switch USB port to Host mode\n");
        haze::Exit();
    }

    // ask the library rather than keeping a flag of our own: usbHsFsInitialize()
    // is also called at boot, by the hdd setting and by haze, and a local static
    // cannot stay in sync with any of them -- it started false every session, so
    // the first listing always redid an init that had already happened. The
    // event is NULL only while the interface really is down.
    if (usbHsFsGetStatusChangeUserEvent()) {
        return;
    }

    if (R_SUCCEEDED(InitUsbDrives())) {
        log_write("[USBHSFS] dynamically initialized usbHsFs Host interface\n");
        // deliberately no settle wait here. Drives mount on the library's own
        // thread and a listing built a moment too early just misses them --
        // App::PollUsbStorage() spots the new count within the second and
        // refreshes the focused menu, which is how hot-plug already works.
    }
}

} // namespace

void ApplyUsbMountFlags() {
    // without the replay, an NTFS drive that was pulled out of a PC (dirty journal) is refused for writing.
    // no UpdateAccessTimes: it writes to an NTFS drive after every read, which makes installs slow.
    usbHsFsSetFileSystemMountFlags(UsbHsFsMountFlags_ShowHiddenFiles |
        (App::GetWriteProtect() ? UsbHsFsMountFlags_ReadOnly : UsbHsFsMountFlags_ReplayJournal));
}

Result InitUsbDrives() {
    // off is off: with the setting off no code path may open a drive
    if (!App::GetHddEnable()) {
        return MAKERESULT(Module_Libnx, LibnxError_NotInitialized);
    }
    ApplyUsbMountFlags();
    return usbHsFsInitialize(1);
}

void Add(const Entry& e) {
    if (e.name.empty()) {
        return;
    }

    ini_puts(e.name.c_str(), "url", e.url.c_str(), paths::LOCATIONS.c_str());
    ini_puts(e.name.c_str(), "user", e.user.c_str(), paths::LOCATIONS.c_str());
    ini_puts(e.name.c_str(), "pass", e.pass.c_str(), paths::LOCATIONS.c_str());
    ini_puts(e.name.c_str(), "bearer", e.bearer.c_str(), paths::LOCATIONS.c_str());
    ini_puts(e.name.c_str(), "pub_key", e.pub_key.c_str(), paths::LOCATIONS.c_str());
    ini_puts(e.name.c_str(), "priv_key", e.priv_key.c_str(), paths::LOCATIONS.c_str());
    ini_putl(e.name.c_str(), "port", e.port, paths::LOCATIONS.c_str());
    ini_puts(e.name.c_str(), "protocol", e.protocol.c_str(), paths::LOCATIONS.c_str());
}

void Remove(const std::string& name) {
    if (name.empty()) {
        return;
    }
    ini_puts(name.c_str(), nullptr, nullptr, paths::LOCATIONS.c_str());
}

auto Load() -> Entries {
    Entries out{};

    auto cb = [](const mTCHAR *Section, const mTCHAR *Key, const mTCHAR *Value, void *UserData) -> int {
        auto e = static_cast<Entries*>(UserData);

        if (!Section || !Key || !Value) {
            return 1;
        }

        // add new entry if use section changed.
        if (e->empty() || std::strcmp(Section, e->back().name.c_str())) {
            e->emplace_back(Section);
        }

        if (!std::strcmp(Key, "url")) {
            e->back().url = Value;
        } else if (!std::strcmp(Key, "user")) {
            e->back().user = Value;
        } else if (!std::strcmp(Key, "pass")) {
            e->back().pass = Value;
        } else if (!std::strcmp(Key, "bearer")) {
            e->back().bearer = Value;
        } else if (!std::strcmp(Key, "pub_key")) {
            e->back().pub_key = Value;
        } else if (!std::strcmp(Key, "priv_key")) {
            e->back().priv_key = Value;
        } else if (!std::strcmp(Key, "port")) {
            e->back().port = std::atoi(Value);
        } else if (!std::strcmp(Key, "protocol")) {
            e->back().protocol = Value;
        }

        return 1;
    };

    ini_browse(cb, &out, paths::LOCATIONS.c_str());

    return out;
}

auto GetStdio(bool write) -> StdioEntries {
    // no drives with the setting off, so an idle MTP server keeps the port
    if (App::GetHddEnable()) {
        EnsureUsbHsFsInitialized();
    }

    static UsbHsFsDevice devices[0x20];
    const auto count = usbHsFsListMountedDevices(devices, std::size(devices));

    StdioEntries out{};

    for (s32 i = 0; i < count; i++) {
        const auto& e = devices[i];

        if (write && (e.write_protect || (e.flags & UsbHsFsMountFlags_ReadOnly))) {
            log_write("[USBHSFS] skipping write protect\n");
            continue;
        }

        // what identifies a drive to the user is the brand, the model and the
        // size -- the mount point (ums0:) means nothing to them. Some drives
        // already carry the brand inside the model string, so don't repeat it.
        const std::string brand = e.manufacturer;
        const std::string model = e.product_name;
        std::string label = model;
        if (!brand.empty() && !model.starts_with(brand)) {
            label = model.empty() ? brand : brand + " " + model;
        }
        if (label.empty()) {
            label = e.name;
        }

        const bool read_only = e.write_protect || (e.flags & UsbHsFsMountFlags_ReadOnly);

        const std::string suffix = read_only ? " [" + "read-only"_i18n + "]" : std::string{};
        const auto capacity = utils::formatSizeStorage(e.capacity);

        char display_name[0x100];
        std::snprintf(display_name, sizeof(display_name), "%s — %s (%s)%s",
            label.c_str(), capacity.c_str(), LIBUSBHSFS_FS_TYPE_STR(e.fs_type), suffix.c_str());

        u32 flags{};
        if (read_only) {
            flags |= ui::menu::filebrowser::FsEntryFlag_ReadOnly;
        }
        out.emplace_back(e.name, display_name, flags);
        log_write("\t[USBHSFS] %s fs: %s flags: 0x%X vid:%04x pid:%04x name: %s serial: %s man: %s\n",
            e.name, LIBUSBHSFS_FS_TYPE_STR(e.fs_type), e.flags, e.vid, e.pid, e.product_name, e.serial_number, e.manufacturer);
    }
#if DOCS_DEMO
    // docs screenshots: a read-only folder on the SD plays a USB drive (Eden has no USB host).
    if (!write) {
        out.emplace_back(demo::USB_ROOT, "SanDisk Ultra Fit — 64.00 GB (exFAT)", ui::menu::filebrowser::FsEntryFlag_ReadOnly);
    }
#endif

    return out;
}

auto GetMtpHostDevices(bool write) -> StdioEntries {
    if (write) {
        // MTP Host mounts are read-only
        return {};
    }

    EnsureUsbHsFsInitialized();

    const auto mtp_configs = devoptab::mtp::ScanAndMountMtpDevices();
    StdioEntries out{};

    for (const auto& config : mtp_configs) {
        // Keep the trailing slash for devoptab paths (e.g. "mtp0:/").
        // fix_path needs at least one character after ':' to produce a valid path.
        const std::string mount_name = config.url;
        const std::string display_name = "MTP: " + config.name;

        // Every stat on an MTP mount is a USB round trip, so the browser must
        // not walk the listing collecting child counts and time stamps.
        u32 flags = ui::menu::filebrowser::FsEntryFlag_ReadOnly;
        if (config.no_stat_file) {
            flags |= ui::menu::filebrowser::FsEntryFlag_NoStatFile;
        }
        if (config.no_stat_dir) {
            flags |= ui::menu::filebrowser::FsEntryFlag_NoStatDir;
        }

        out.emplace_back(mount_name, display_name, flags);
    }

    return out;
}

} // namespace sphaira::location
