#include "console_files_cable.hpp"
#include "ui/menus/console_finder.hpp"
#include "ui/menus/console_games_transfer.hpp"
#include "ui/menus/console_updates_transfer.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "download.hpp"
#include "dumper.hpp"
#include "evman.hpp"
#include "games_transfer_plan.hpp"
#include "i18n.hpp"
#include "net.hpp"
#include "path_util.hpp"
#include "swkbd.hpp"
#include "title_info.hpp"
#include "update_share_handoff.hpp"
#include "update_share_net.hpp"
#include "yati/container/nsp.hpp"
#include "yati/source/file.hpp"
#include "yati/source/usb.hpp"
#include "yati/yati.hpp"

#include <algorithm>
#include <arpa/inet.h>
#include <atomic>
#include <cstdio>
#include <map>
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

auto Question(const update_share::Session& s) -> std::string {
    const auto& o = s.offer;
    auto text = "Install this update?"_i18n + "\n\n" + o.name + " " + VersionText(o.update_version) + "\n"
        + "Installed: "_i18n + (s.installed ? VersionText(s.installed) : "no update"_i18n);
    if (s.installed >= o.update_version) {
        text += "\n\n" + "This console already has this update or a newer one."_i18n;
    }
    if (s.not_advised) {
        text += "\n\n" + "This game has a separate Switch 2 version. An update from the other kind of console may not start (error 2211-0520)."_i18n;
    }
    return text;
}

void Confirm(std::shared_ptr<update_share::Session> session) {
    App::Push<OptionBox>(Question(*session), "Cancel"_i18n, "Install"_i18n, 1, [session](auto op){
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

// what one console offers: an update that waits in its "Send game update" window, or the updates of the games
// it shares ("Send installed games").
struct Source {
    std::shared_ptr<update_share::Session> session{std::make_shared<update_share::Session>()};
    std::string http_base{};
    std::vector<update_share::handoff::HttpGameUpdate> http_games{};
    Result rc{}; // why the waiting update does not fit this console
};

// Result_UpdatePeerLost: the console at `address` offers no update.
Result Ask(ProgressBox* pbox, const std::string& address, Source& s) {
    in_addr ip{};
    R_UNLESS(inet_pton(AF_INET, address.c_str(), &ip) == 1, Result_UpdatePeerLost);
    s.rc = update_share::Connect(pbox, ntohl(ip.s_addr), *s.session);
    if (s.rc != Result_UpdatePeerLost) {
        return s.rc;
    }
    s.rc = 0;
    R_TRY(pbox->ShouldExitResult());
    R_UNLESS(ProbeHttpGames(pbox, address, s.http_base, s.http_games), Result_UpdatePeerLost);
    R_SUCCEED();
}

void Open(std::shared_ptr<Source> s) {
    if (R_FAILED(s->rc)) {
        Finished(s->rc, {});
        return;
    }
    if (s->http_games.empty()) {
        Confirm(s->session);
        return;
    }
    const auto take = [s](size_t i) {
        const auto& g = s->http_games[i];
        ReceiveFromHttpGame(s->http_base, g.id, g.name);
    };
    if (s->http_games.size() == 1) {
        take(0);
        return;
    }
    PopupList::Items items;
    for (const auto& g : s->http_games) {
        items.push_back(g.name + " " + VersionText(g.update_version));
    }
    App::Push<PopupList>("Receive game update"_i18n, items, [take](auto index){
        if (index) {
            take(*index);
        }
    });
}

void ReceiveTyped() {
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

    auto source = std::make_shared<Source>();
    App::Push<ProgressBox>(0, "Testing Connection..."_i18n, input, [source, input](ProgressBox* pbox) -> Result {
        pbox->SetCancelWithoutConfirm(true);
        return Ask(pbox, input, *source);
    }, [source](Result rc){
        if (R_SUCCEEDED(rc)) {
            Open(source);
        } else {
            Finished(rc, {});
        }
    }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
}

void ReceiveOnline() {
    // the connection to each console found stays open until the choice: the others go back to waiting after it.
    auto sources = std::make_shared<std::map<std::string, std::shared_ptr<Source>>>();
    FindConsole([sources](ProgressBox* pbox, ConsoleOffer& offer) {
        auto source = std::make_shared<Source>();
        const auto rc = Ask(pbox, offer.address, *source);
        if (rc == Result_UpdatePeerLost || rc == Result_TransferCancelled) {
            return false;
        }
        const auto& o = source->session->offer;
        offer.what = source->http_games.size() > 1 ? "Updates: "_i18n + std::to_string(source->http_games.size())
            : source->http_games.size() == 1 ? source->http_games[0].name + " " + VersionText(source->http_games[0].update_version)
            : std::string{o.name} + " " + VersionText(o.update_version);
        sources->insert_or_assign(offer.address, source);
        return true;
    }, [sources](const ConsoleOffer& offer) {
        const auto source = sources->at(offer.address);
        sources->clear();
        Open(source);
    }, ReceiveTyped);
}

#if defined(__SWITCH2__) && ENABLE_NETWORK_INSTALL
// "Install this update?" from the worker: the other console keeps the cable link open meanwhile.
Result AskInstall(ProgressBox* pbox, const update_share::Session& s, bool& yes) {
    enum { Waiting, No, Yes };
    auto answer = std::make_shared<std::atomic<int>>(Waiting);
    evman::push(evman::FunctionalEventData{[answer, text = Question(s)] {
        App::Push<OptionBox>(text, "Cancel"_i18n, "Install"_i18n, 1, [answer](auto op) {
            *answer = op && *op ? Yes : No;
        });
    }}, false);
    pbox->NewTransfer("Waiting for your answer"_i18n);
    while (*answer == Waiting) {
        R_TRY(pbox->ShouldExitResult());
        svcSleepThread(1e+8);
    }
    yes = *answer == Yes;
    R_SUCCEED();
}

// the updates among the files of the other console go to the system, one after another. `said` is what the
// user reads at the end.
Result InstallOffered(ProgressBox* pbox, yati::source::Usb& usb, const std::vector<std::string>& names, std::string& said) {
    said = "The other console sends games. Open Console Transfer → Receive games."_i18n;
    Result missed{}; // an update that does not fit this console does not stop the others
    for (const auto& name : names) {
        if (name == sphaira::games_transfer::EXTRAS_NAME) {
            continue;
        }
        usb.SetFileNameForTranfser(name);
        yati::container::Collections files;
        R_TRY(yati::container::Nsp{&usb}.GetCollections(files));
        update_share::Package package;
        const auto rc = update_share::OpenPackage(&usb, files, name, package);
        if (rc == Result_UpdateFileUnsupported) {
            continue; // a game or a DLC
        }
        R_TRY(rc);

        update_share::Session s;
        if (const auto describe_rc = update_share::DescribePackage(package, name.substr(0, name.find(" [")), s); R_FAILED(describe_rc)) {
            missed = describe_rc;
            continue;
        }
        if (s.installed >= s.offer.update_version) {
            said = "This console already has this update or a newer one."_i18n;
            continue;
        }
        bool yes{};
        R_TRY(AskInstall(pbox, s, yes));
        said.clear();
        if (yes) {
            pbox->SetTitle(s.offer.name);
            R_TRY(update_share::InstallHere(pbox, &usb, files, name));
            said = "Update installed"_i18n;
        }
    }
    return missed;
}

Result ReceiveByCable(ProgressBox* pbox, std::string& said) {
    auto usb = std::make_unique<yati::source::Usb>(1e+10);
    std::vector<std::string> names;
    R_TRY(console_files::WaitForSender(pbox, *usb, names));

    Result rc{};
    if (names.front() == files_transfer::MANIFEST_NAME) {
        said = "The other console sends files. Open Console Transfer → Receive files."_i18n;
    } else if (usb->IsStream()) {
        said = "On the other console, send with Console Transfer → Send game update."_i18n;
    } else {
        rc = InstallOffered(pbox, *usb, names, said);
    }
    // the sender closes its window, also when the update does not fit this console.
    const auto closed = usb->Finished(3e+9);
    return R_FAILED(rc) ? rc : closed;
}

void ReceiveOverCable() {
    auto said = std::make_shared<std::string>();
    console_files::RunWithUsbDevice([said](ProgressBox* pbox) {
        return ReceiveByCable(pbox, *said);
    }, [said](Result rc) {
        if (R_FAILED(rc)) {
            Finished(rc, {});
        } else if (!said->empty()) {
            App::Push<OptionBox>(*said, "OK"_i18n);
        }
    });
}
#endif

#if ENABLE_NETWORK_INSTALL && !defined(__SWITCH2__)
// one file of the card under its own name, for the cable.
struct FileOnCard final : dump::BaseSource {
    FileOnCard(fs::Fs* fs, const fs::FsPath& path) : m_file{fs, path} {}

    auto OpenResult() -> Result {
        R_TRY(m_file.GetOpenResult());
        return m_file.GetSize(&m_size);
    }
    Result Read(const std::string&, void* buf, s64 off, s64 size, u64* bytes_read) override {
        return m_file.Read(buf, off, size, bytes_read);
    }
    auto GetName(const std::string& path) const -> std::string override { return path; }
    auto GetSize(const std::string&) const -> s64 override { return m_size; }

private:
    yati::source::File m_file;
    s64 m_size{};
};

void SendFileByCable(fs::Fs* fs, const fs::FsPath& path) {
    auto source = std::make_shared<FileOnCard>(fs, path);
    if (const auto rc = source->OpenResult(); R_FAILED(rc)) {
        Finished(rc, {});
        return;
    }
    dump::DumpLocation location{};
    location.entry = {dump::DumpLocationType_UsbS2S, 0};
    location.usb_stream = false;
    location.usb_wait = "Waiting for USB — open Receive game update → USB cable on the other console"_i18n;
    dump::Dump(source, location, {fs::FsPath{path::ExtractBasename(path.toString())}}, [](Result){});
}
#endif

} // namespace

void Send() {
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
            if (index) {
                Send((*updates)[*index].app_id, (*updates)[*index].name);
            }
        });
    }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
}

void Send(u64 app_id, std::string name) {
    std::function<void()> cable;
#if ENABLE_NETWORK_INSTALL && !defined(__SWITCH2__)
    cable = [app_id] { games_transfer::SendUpdateByCable(app_id); };
#endif
    AskConsoleLink(name, [app_id, name] { SendOverWifi(app_id, name); }, cable);
}

void SendOverWifi(u64 app_id, std::string name) {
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
    const std::string name{path::ExtractBasename(path.toString())};
    std::function<void()> cable;
#if ENABLE_NETWORK_INSTALL && !defined(__SWITCH2__)
    cable = [fs, path] { SendFileByCable(fs, path); };
#endif
    AskConsoleLink(name, [fs, path, name] {
        net::RequireConnection([fs, path, name] {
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
    }, cable);
}

void Receive() {
    std::function<void()> cable;
#if ENABLE_NETWORK_INSTALL && defined(__SWITCH2__)
    // the system of this console takes the update from the Hub over its own network address.
    cable = [] { net::RequireConnection(ReceiveOverCable); };
#elif ENABLE_NETWORK_INSTALL
    cable = [] { App::ConfirmInstall(games_transfer::ReceiveByInstaller); };
#endif
    AskConsoleLink({}, [] { net::RequireConnection(ReceiveOnline); }, cable);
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
