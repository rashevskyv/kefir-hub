#include "ui/menus/filebrowser.hpp"
#include "text_helper.hpp"
#include "path_util.hpp"
#include "ui/menus/filebrowser_assoc.hpp"
#include "ui/menus/filebrowser_forwarder.hpp"
#include "ui/menus/homebrew.hpp"
#include "ui/sidebar.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "ui/error_box.hpp"
#include "ui/menus/file_viewer.hpp"
#include "ui/menus/theme_creator.hpp"
#include "ui/menus/appstore.hpp"
#include "ui/menus/settings_menu.hpp"
#include "ui/menus/uninstaller_menu.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/menus/save/save_paths.hpp"
#include "title_info.hpp"
#include "utils/devoptab_smb2.hpp"
#include "utils/devoptab_curl_device.hpp"
#include "utils/devoptab_mtp.hpp"
#include "utils/nfs_url.hpp"
#include "utils/utils.hpp"
#include "app_paths.hpp"

#include "log.hpp"
#include "app.hpp"
#include "ui/nvg_util.hpp"
#include "fs.hpp"
#include "fs_zip.hpp"
#include "fs_ncm.hpp"
#include "haze_helper.hpp"
#include "ftpsrv_helper.hpp"
#include "nacp_util.hpp"
#include "nro.hpp"
#include "defines.hpp"
#include "image.hpp"
#include "download.hpp"
#include "owo.hpp"
#include "swkbd.hpp"
#include "i18n.hpp"
#include "hasher.hpp"
#include "location.hpp"
#include "net.hpp"
#include "evman.hpp"
#include "threaded_file_transfer.hpp"
#include "minizip_helper.hpp"
#include "web.hpp"

#include "yati/yati.hpp"
#include "yati/source/file.hpp"

#include <minIni.h>
#include <usbhsfs.h>
#include <minizip/zip.h>
#include <minizip/unzip.h>
#include <dirent.h>
#include <cstring>
#include <cstdlib>
#include <cassert>
#include <string>
#include <string_view>
#include <ctime>
#include <span>
#include <utility>
#include <ranges>
#include <expected>
#include <memory>
#include <optional>
#include <unordered_map>
#include <limits>
#include <algorithm>
#include "ui/menus/filebrowser/filebrowser_internal.hpp"

namespace sphaira::ui::menu::filebrowser {
using namespace detail;

auto NetworkFsEntry(const location::Entry& e) -> FsEntry {
    return FsEntry{
        .name = e.name,
        .root = e.IsSmb() ? "smb2:/" : MakeNetworkRoot(e.url),
        .type = FsType::Network,
        .flags = e.IsReadOnlyProtocol() ? FsEntryFlag_ReadOnly : FsEntryFlag_None,
        .url = e.url,
        .protocol = e.protocol,
        .user = e.user,
        .pass = e.pass,
        .port = e.port
    };
}

auto LoadSources(bool take_port, bool images) -> std::vector<FsEntry> {
    std::vector<FsEntry> out{FS_ENTRY_DEFAULT};
    const auto add_devices = [&out](const location::StdioEntries& devices) {
        for (const auto& e : devices) {
            out.push_back(FsEntry{.name = e.name, .root = e.mount, .type = FsType::Stdio, .flags = e.flags});
        }
    };

#if !DOCS_DEMO // the demo drive needs no port
    // with "USB storage" off the drive stack never runs, but a phone still shows
    if (take_port || ((usbHsFsGetStatusChangeUserEvent() || !App::GetHddEnable()) && !haze::IsRunning()))
#endif
    {
        add_devices(location::GetStdio(false));
        if (take_port || devoptab::mtp::GetHostBusState().mtp) {
            add_devices(location::GetMtpHostDevices(false));
        }
    }

    if (images) {
        out.insert(out.end(), std::begin(FS_ENTRIES) + 1, std::end(FS_ENTRIES));
    }

    for (const auto& e : location::Load()) {
        if (!e.IsNfs() || sphaira::nfs::ValidateUrl(e.url)) {
            out.push_back(NetworkFsEntry(e));
        }
    }
    return out;
}

// only touched from the main thread (ui callbacks).
std::unordered_map<std::string, ConnectionStatus> g_source_status;

void SetSourceConnectionStatus(const std::string& url, bool connected) {
    if (url.empty()) {
        return;
    }
    g_source_status[url] = connected ? ConnectionStatus::Connected : ConnectionStatus::Failed;
    // every test and every open of a network location ends here.
    if (!connected) {
        net::NotifyIfWifiOff();
    }
}

auto GetSourceConnectionStatus(const std::string& url) -> ConnectionStatus {
    const auto it = g_source_status.find(url);
    return it == g_source_status.end() ? ConnectionStatus::Unknown : it->second;
}

void ConnectToNetwork(const FsEntry& target_entry, std::function<void()> on_connected) {
    const auto target_url_str = target_entry.url.toString();
    const auto target_proto_str = target_entry.protocol.toString();
    std::string proto = (target_url_str.starts_with("smb://") || target_proto_str == "smb") ? "SMB" :
                        ((target_url_str.starts_with("nfs://") || target_proto_str == "nfs") ? "NFS" : "Network Storage");
    // Generic storage uses the existing translated progress text; protocol names stay visible.
    std::string msg = proto == "Network Storage" ? "Connecting..."_i18n : "Connecting to "_i18n + proto + "...";

    App::Push<ProgressBox>(0, msg, target_entry.name, [target_entry](auto pbox) -> Result {
        const auto url_str = target_entry.url.toString();
        const auto proto_str = target_entry.protocol.toString();
        if (url_str.starts_with("smb://") || proto_str == "smb") {
#ifdef BUILD_SMB2
            if (g_smb2fs) {
                if (g_smb2fs->GetConnectUrl() == url_str) {
                    R_SUCCEED();
                }
                delete g_smb2fs;
                g_smb2fs = nullptr;
            }
            g_smb2fs = new CSMB2FS(url_str, target_entry.user.toString(), target_entry.pass.toString(), "smb2");
            if (g_smb2fs->RegisterFilesystem_v2()) {
                R_SUCCEED();
            } else {
                delete g_smb2fs;
                g_smb2fs = nullptr;
                R_THROW(Result_SmbConnectionFailed);
            }
#else
            R_THROW(Result_SmbNotSupported);
#endif
        } else if (url_str.starts_with("nfs://") || proto_str == "nfs") {
            if (!sphaira::nfs::ValidateUrl(url_str)) {
                log_write("[FILEBROWSER] invalid NFS URL format\n");
                R_THROW(0xCCCC);
            }

            if (devoptab::common::IsNetworkDeviceMounted(url_str)) {
                R_SUCCEED();
            }

            sphaira::devoptab::common::MountConfig config{
                .name = target_entry.name.toString(),
                .url = url_str,
                .user = "",
                .pass = "",
                .port = target_entry.port,
                .read_only = true
            };

            const auto dev_name = MakeNetworkDeviceName(url_str);
            const auto mount_name = MakeNetworkRoot(url_str);

            if (sphaira::devoptab::nfs::Mount(config, dev_name.c_str(), mount_name.c_str())) {
                R_SUCCEED();
            } else {
                R_THROW(0xCCCC);
            }
        } else {
            curl::Api api{
                curl::Url{url_str},
                curl::UserPass{target_entry.user.toString(), target_entry.pass.toString()},
                curl::Port{target_entry.port},
                curl::StopToken{pbox->GetToken()}, // Cancel joins this thread: the probe must abort
            };
            auto probe_type = curl::ProbeType::Http;
            if (proto_str == "webdav" ||
                url_str.starts_with("webdav://") || url_str.starts_with("webdavs://")) {
                probe_type = curl::ProbeType::Webdav;
            } else if (url_str.starts_with("ftp://") || url_str.starts_with("ftps://")) {
                probe_type = curl::ProbeType::Ftp;
            }

            const auto probe = curl::Probe(api, probe_type);
            log_write("[FILEBROWSER] source probe: success=%d code=%ld url=%s\n", probe.success, probe.code, target_entry.url.s);
            if (!probe.success) {
                R_THROW(0xCCCC);
            }

            if (devoptab::common::IsNetworkDeviceMounted(url_str)) {
                R_SUCCEED();
            }

            sphaira::devoptab::common::MountConfig config{
                .name = target_entry.name.toString(),
                .url = url_str,
                .user = target_entry.user.toString(),
                .pass = target_entry.pass.toString(),
                .port = target_entry.port,
                .read_only = target_entry.IsReadOnly()
            };
            auto device = std::make_unique<sphaira::devoptab::common::MountCurlDevice>(config);
            const auto dev_name = MakeNetworkDeviceName(url_str);
            const auto mount_name = MakeNetworkRoot(url_str);

            if (sphaira::devoptab::common::MountNetworkDevice2(std::move(device), config, sizeof(sphaira::devoptab::common::CurlFileState), sizeof(sphaira::devoptab::common::CurlDirState), dev_name.c_str(), mount_name.c_str())) {
                R_SUCCEED();
            } else {
                R_THROW(0xCCCC);
            }
        }
        R_SUCCEED();
    }, [target_entry, on_connected](Result rc) {
        SetSourceConnectionStatus(target_entry.url.toString(), R_SUCCEEDED(rc));

        if (R_FAILED(rc)) {
            App::Push<OptionBox>("Failed to connect to network storage!"_i18n + "\n" +
                "Check that the server is powered on and reachable on your network."_i18n, "OK"_i18n);
        } else {
            on_connected();
        }
    });
}

void FsView::ConnectToLocation(const FsEntry& target_entry) {
    ConnectToNetwork(target_entry, [this, target_entry]() {
        m_menu->m_sources->MeasureNetworkSpace(target_entry);
        SetFs(target_entry.root, target_entry);
    });
}

void FsView::OpenSource(const FsEntry& entry) {
    if (entry.type != FsType::Network) {
        SetFs(entry.root, entry);
        return;
    }

    // there is one SMB connection: whoever is on another share lets go of it first.
    if (entry.root == "smb2:/") {
        const auto on_other_share = [&entry](const FsEntry& e) {
            return e.type == FsType::Network && e.root == entry.root && !IsSameNetworkLocation(e, entry);
        };
        if (on_other_share(m_menu->m_selected.m_source)) {
            m_menu->ResetSelection();
        }
        for (auto* v : {m_menu->view_left.get(), m_menu->view_right.get()}) {
            if (v && on_other_share(v->GetSource())) {
                v->SetFs("/", FS_ENTRY_DEFAULT);
            }
        }
    }
    ConnectToLocation(entry);
}

void Menu::ConnectToLocation(const ::sphaira::location::Entry& e) {
    if (e.IsNfs() && !sphaira::nfs::ValidateUrl(e.url)) {
        log_write("[FILEBROWSER] ConnectToLocation rejected invalid NFS URL\n");
        App::Push<OptionBox>("Failed to connect to network storage!"_i18n + "\n" +
            "Check that the server is powered on and reachable on your network."_i18n, "OK"_i18n);
        return;
    }

    view->OpenSource(NetworkFsEntry(e));
}

// Protocol first, then one form with every field (name, address, login, Test Connection): the old
// flow asked only for a name and left the user to find the empty source in the list and edit it.
void AddNetworkLocationInteractive(std::function<void()> on_success) {
    PopupList::Items protocols = {"Samba (SMB)", "NFS", "WebDAV", "FTP", "HTTP"};
    App::Push<PopupList>("Select Protocol"_i18n, protocols, [on_success](std::optional<s64> op_proto) {
        if (!op_proto || *op_proto < 0 || *op_proto >= 5) return;
        constexpr std::array values{"smb", "nfs", "webdav", "ftp", "http"};
        constexpr std::array labels{"SMB", "NFS", "WebDAV", "FTP", "HTTP"};
        const auto proto = *op_proto;

        // a free default name; the form has a Name row to change it.
        const auto locations = location::Load();
        const auto taken = [&](const std::string& n) {
            return std::ranges::any_of(locations, [&](const auto& l){ return l.name == n; });
        };
        std::string name = labels[proto];
        for (int n = 2; taken(name); n++) {
            name = std::string{labels[proto]} + " (" + std::to_string(n) + ")";
        }

        location::Entry e;
        e.name = name;
        e.protocol = values[proto];
        e.url = std::string{values[proto]} + "://";
        e.port = (proto == 3) ? 21 : 0;
        location::Add(e);

        App::Pop();
        evman::push(evman::FunctionalEventData{[on_success, name]() {
            if (on_success) {
                on_success();
            }
            App::Push<settings::SourceEditMenu>(name);
        }});
    });
}
} // namespace sphaira::ui::menu::filebrowser
