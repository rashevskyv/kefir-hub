#include "ui/menus/console_updates_transfer.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "download.hpp"
#include "i18n.hpp"
#include "net.hpp"
#include "path_util.hpp"
#include "swkbd.hpp"
#include "title_info.hpp"
#include "update_share_handoff.hpp"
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
#include <yyjson.h>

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

Result ConnectWithRetry(ProgressBox* pbox, u32 ip, update_share::Session& session, int max_attempts = 24) {
    for (int attempt = 0; attempt < max_attempts; ++attempt) {
        if (pbox->ShouldExit()) {
            return Result_TransferCancelled;
        }
        const auto rc = update_share::Connect(pbox, ip, session);
        if (rc != Result_UpdatePeerLost || attempt + 1 == max_attempts) {
            return rc;
        }
        svcSleepThread(250'000'000);
    }
    return Result_UpdatePeerLost;
}

Result TriggerHttpShareUpdate(ProgressBox* pbox, const std::string& base_url, const std::string& app_id_hex) {
    curl::Api api;
    api.SetOption(curl::Url{update_share::handoff::BuildShareUpdateUrl(base_url, app_id_hex)});
    api.SetOption(curl::Timeout{3, 6});
    api.SetOption(curl::OnProgress{[pbox](s64, s64, s64, s64) { return !pbox->ShouldExit(); }});
    const auto res = curl::ToMemory(api);
    if (pbox->ShouldExit()) {
        return Result_TransferCancelled;
    }
    if (!res.success || res.code != 200 || res.data.empty()) {
        return Result_UpdatePeerLost;
    }
    const std::string_view body{reinterpret_cast<const char*>(res.data.data()), res.data.size()};
    return update_share::handoff::ReplyAccepted(body) ? Result{0} : static_cast<Result>(Result_UpdatePeerLost);
}

bool ProbeHttpGames(ProgressBox* pbox, const std::string& ip_text, std::string& out_base_url,
        std::vector<update_share::handoff::HttpGameUpdate>& out_games) {
    out_base_url.clear();
    out_games.clear();
    for (const auto& url : update_share::handoff::CandidateGameUrls(ip_text)) {
        if (pbox->ShouldExit()) {
            return false;
        }
        curl::Api api;
        api.SetOption(curl::Url{url + "/games"});
        api.SetOption(curl::Timeout{1, 3});
        api.SetOption(curl::OnProgress{[pbox](s64, s64, s64, s64) { return !pbox->ShouldExit(); }});
        const auto res = curl::ToMemory(api);
        if (!res.success || res.code != 200 || res.data.empty()) {
            continue;
        }
        yyjson_doc* doc = yyjson_read(reinterpret_cast<const char*>(res.data.data()), res.data.size(), 0);
        if (!doc) {
            continue;
        }
        ON_SCOPE_EXIT(yyjson_doc_free(doc));
        yyjson_val* games = yyjson_obj_get(yyjson_doc_get_root(doc), "games");
        if (!yyjson_is_arr(games)) {
            continue;
        }
        std::vector<update_share::handoff::HttpGameUpdate> parsed;
        size_t gi, gmax;
        yyjson_val* game;
        yyjson_arr_foreach(games, gi, gmax, game) {
            const char* id = yyjson_get_str(yyjson_obj_get(game, "id"));
            const char* name = yyjson_get_str(yyjson_obj_get(game, "name"));
            const auto ver = static_cast<u32>(yyjson_get_uint(yyjson_obj_get(game, "update_version")));
            if (id && *id) {
                parsed.push_back({id, name && *name ? name : id, ver});
            }
        }
        auto with_updates = update_share::handoff::FilterWithUpdates(parsed);
        if (!with_updates.empty()) {
            out_base_url = url;
            out_games = std::move(with_updates);
            return true;
        }
    }
    return false;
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
    auto http_base = std::make_shared<std::string>();
    auto http_games = std::make_shared<std::vector<update_share::handoff::HttpGameUpdate>>();
    App::Push<ProgressBox>(0, "Testing Connection..."_i18n, input, [session, input, http_base, http_games, ip = ntohl(address.s_addr)](ProgressBox* pbox) -> Result {
        pbox->SetCancelWithoutConfirm(true);
        const auto rc = update_share::Connect(pbox, ip, *session);
        if (rc != Result_UpdatePeerLost) {
            return rc;
        }
        if (!ProbeHttpGames(pbox, input, *http_base, *http_games)) {
            return pbox->ShouldExit() ? static_cast<Result>(Result_TransferCancelled) : rc;
        }
        if (http_games->size() == 1) {
            const auto& g = (*http_games)[0];
            http_games->clear();
            R_TRY(TriggerHttpShareUpdate(pbox, *http_base, g.id));
            return ConnectWithRetry(pbox, ip, *session);
        }
        R_SUCCEED();
    }, [session, http_base, http_games](Result rc){
        if (R_SUCCEEDED(rc)) {
            if (!http_games->empty()) {
                PopupList::Items items;
                for (const auto& g : *http_games) {
                    items.push_back(g.name + " " + VersionText(g.update_version));
                }
                App::Push<PopupList>("Receive game update"_i18n, items, [http_base, http_games](auto index){
                    if (index) {
                        const auto& g = (*http_games)[*index];
                        ReceiveFromHttpGame(*http_base, g.id, g.name);
                    }
                });
                return;
            }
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

void ReceiveFromHttpGame(const std::string& base_url, std::string app_id_hex, std::string name) {
    const auto host = update_share::handoff::ExtractHost(base_url);
    in_addr address{};
    if (inet_pton(AF_INET, host.c_str(), &address) != 1) {
        App::Push<OptionBox>("This is not an IP address. The sending console shows the address to enter."_i18n, "OK"_i18n);
        return;
    }

    auto session = std::make_shared<update_share::Session>();
    App::Push<ProgressBox>(0, "Receive game update"_i18n, name,
        [session, base_url, app_id_hex = std::move(app_id_hex), ip = ntohl(address.s_addr)](ProgressBox* pbox) -> Result {
            pbox->SetCancelWithoutConfirm(true);
            R_TRY(TriggerHttpShareUpdate(pbox, base_url, app_id_hex));
            return ConnectWithRetry(pbox, ip, *session);
        }, [session](Result rc){
            if (R_SUCCEEDED(rc)) {
                Confirm(session);
            } else {
                Finished(rc, {});
            }
        }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
}

} // namespace sphaira::ui::menu::updates_transfer
