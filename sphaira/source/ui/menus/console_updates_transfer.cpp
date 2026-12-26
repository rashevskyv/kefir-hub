#include "ui/menus/console_updates_transfer.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "net.hpp"
#include "path_util.hpp"
#include "swkbd.hpp"
#include "title_info.hpp"
#include "update_share_net.hpp"
#include "yati/source/file.hpp"
#include "yati/yati.hpp"

#include <algorithm>
#include <arpa/inet.h>
#include <cstdio>
#include <memory>
#include <span>
#include <string>
#include <strings.h>
#include <sys/socket.h>
#include <vector>

namespace sphaira::ui::menu::updates_transfer {
namespace {

struct LocalUpdate {
    u64 app_id{};
    u32 version{};
    std::string name{};
};

auto VersionText(u32 version) -> std::string {
    return "v" + std::to_string(version >> 16);
}

// every installed game that has an update, by name.
auto ScanUpdates(ProgressBox* pbox, std::vector<LocalUpdate>& out) -> Result {
    R_TRY(title::Init());
    ON_SCOPE_EXIT(title::Exit());

    title::ForEachApplicationRecord([&](std::span<const NsApplicationRecord> records) {
        for (const auto& rec : records) {
            if (pbox->ShouldExit()) {
                return;
            }
            LocalUpdate update{rec.application_id};
            title::MetaEntries installed;
            title::GetMetaEntries(rec.application_id, installed);
            for (const auto& e : installed) {
                if (e.meta_type == NcmContentMetaType_Patch && e.storageID != NcmStorageId_None) {
                    update.version = std::max(update.version, e.version);
                }
            }
            if (!update.version) {
                continue;
            }
            if (const auto data = title::Get(rec.application_id); data && data->status == title::NacpLoadStatus::Loaded && data->lang.name[0]) {
                update.name = data->lang.name;
            } else {
                char buf[17];
                std::snprintf(buf, sizeof(buf), "%016lX", rec.application_id);
                update.name = buf;
            }
            out.push_back(std::move(update));
        }
    });

    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b){ return strcasecmp(a.name.c_str(), b.name.c_str()) < 0; });
    return pbox->ShouldExit() ? pbox->ShouldExitResult() : Result{0};
}

void Finished(Result rc, const std::string& done) {
    if (R_SUCCEEDED(rc)) {
        App::Notify(done);
    } else if (rc != Result_TransferCancelled) {
        App::PushErrorBox(rc, "The update was not transferred. If it fails again, restart both consoles."_i18n);
    }
}

void SendProgress(std::string name, ProgressBoxCallback run) {
    App::Push<ProgressBox>(0, "Send game update"_i18n, name, [run](ProgressBox* pbox) -> Result {
        pbox->SetCancelWithoutConfirm(true);
        return run(pbox);
    }, [](Result rc){
        Finished(rc, "Update sent"_i18n);
    }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
}

void Confirm(std::shared_ptr<update_share::Session> session) {
    const auto& o = session->offer;
    auto text = "Install this update?"_i18n + "\n\n" + o.name + " " + VersionText(o.update_version) + "\n"
        + "Installed: "_i18n + (session->installed ? VersionText(session->installed) : "no update"_i18n);
    if (session->installed >= o.update_version) {
        text += "\n\n" + "This console already has this update or a newer one."_i18n;
    }
    if (session->not_advised) {
        text += "\n\n" + "This game has a separate Switch 2 version. An update from the other kind of console may not start (error 2211-0520)."_i18n;
    }
    App::Push<OptionBox>(text, "Cancel"_i18n, "Install"_i18n, 1, [session](auto op){
        if (!op || !*op) {
            return; // the last reference closes the connection, and the sender stops waiting
        }
        App::Push<ProgressBox>(0, "Receive game update"_i18n, session->offer.name, [session](ProgressBox* pbox) -> Result {
            return update_share::Receive(pbox, *session);
        }, [](Result rc){
            Finished(rc, "Update installed"_i18n);
        }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
    });
}

void ReceiveOnline() {
    // the first three numbers are the same on both consoles of a home network.
    std::string prefix;
    if (u32 own{}; R_SUCCEEDED(nifmGetCurrentIpAddress(&own)) && own) {
        char buf[16]{};
        std::snprintf(buf, sizeof(buf), "%u.%u.%u.", own & 0xFF, (own >> 8) & 0xFF, (own >> 16) & 0xFF);
        prefix = buf;
    }
    std::string input;
    if (R_FAILED(swkbd::ShowText(input, "Enter sending console IP address"_i18n.c_str(), prefix.c_str())) || input.empty()) {
        return;
    }
    std::erase(input, ' ');
    in_addr address{};
    if (inet_pton(AF_INET, input.c_str(), &address) != 1) {
        App::Push<OptionBox>("This is not an IP address. The sending console shows the address to enter."_i18n, "OK"_i18n);
        return;
    }

    auto session = std::make_shared<update_share::Session>();
    App::Push<ProgressBox>(0, "Testing Connection..."_i18n, input, [session, ip = ntohl(address.s_addr)](ProgressBox* pbox) -> Result {
        pbox->SetCancelWithoutConfirm(true);
        return update_share::Connect(pbox, ip, *session);
    }, [session](Result rc){
        if (R_SUCCEEDED(rc)) {
            Confirm(session);
        } else {
            Finished(rc, {});
        }
    }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
}

} // namespace

void Send() {
    net::RequireConnection([](){
        auto updates = std::make_shared<std::vector<LocalUpdate>>();
        App::Push<ProgressBox>(0, "Reading"_i18n, "Installed games"_i18n, [updates](ProgressBox* pbox) -> Result {
            return ScanUpdates(pbox, *updates);
        }, [updates](Result rc){
            if (R_FAILED(rc)) {
                if (rc != Result_TransferCancelled) {
                    App::PushErrorBox(rc, "Could not read the installed games"_i18n);
                }
                return;
            }
            if (updates->empty()) {
                App::Push<OptionBox>("No installed game has an update."_i18n, "OK"_i18n);
                return;
            }
            PopupList::Items items;
            for (const auto& u : *updates) {
                items.push_back(u.name + " " + VersionText(u.version));
            }
            App::Push<PopupList>("Send game update"_i18n, items, [updates](auto index){
                if (!index) {
                    return;
                }
                const auto u = (*updates)[*index];
                SendProgress(u.name, [u](ProgressBox* pbox) -> Result {
                    return update_share::SendInstalled(pbox, u.app_id, u.version, u.name);
                });
            });
        }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
    });
}

void Send(u64 app_id, std::string name) {
    net::RequireConnection([app_id, name = std::move(name)]() mutable {
        SendProgress(name, [app_id, name](ProgressBox* pbox) -> Result {
            R_TRY(title::Init());
            ON_SCOPE_EXIT(title::Exit());
            u32 version{};
            title::MetaEntries installed;
            title::GetMetaEntries(app_id, installed);
            for (const auto& e : installed) {
                if (e.meta_type == NcmContentMetaType_Patch && e.storageID != NcmStorageId_None) {
                    version = std::max(version, e.version);
                }
            }
            if (!version) {
                return Result_UpdateFileUnsupported;
            }
            return update_share::SendInstalled(pbox, app_id, version, name);
        });
    });
}

void SendFile(fs::Fs* fs, const fs::FsPath& path) {
    net::RequireConnection([fs, path](){
        const std::string name{path::ExtractBasename(path.toString())};
        SendProgress(name, [fs, path, name](ProgressBox* pbox) -> Result {
            yati::source::File source{fs, path};
            R_TRY(source.GetOpenResult());
            yati::InstallAnalysis analysis;
            R_TRY(yati::AnalyzeSource(&source, path, analysis));
            update_share::Package package;
            R_TRY(update_share::OpenPackage(&source, analysis.collections, name, package));
            return update_share::SendFile(pbox, &source, package, name);
        });
    });
}

void Receive() {
    net::RequireConnection(ReceiveOnline);
}

} // namespace sphaira::ui::menu::updates_transfer
