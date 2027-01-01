#include "ui/menus/console_games_transfer.hpp"
#include "ui/menus/console_updates_transfer.hpp"
#include "ui/menus/install_share.hpp"
#include "ui/menus/dbi_menu.hpp"
#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/popup_list.hpp"
#include "ui/popup_multi_select.hpp"
#include "ui/progress_box.hpp"
#include "ui/sidebar.hpp"
#include "ui/option_box.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "download.hpp"
#include "dumper.hpp"
#include "title_nsp.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "net.hpp"
#include "title_info.hpp"
#include "ui/menus/console_files_transfer.hpp"
#include "console_games_transfer_internal.hpp"
#include "app_paths.hpp"
#include "files_transfer_plan.hpp"
#ifdef __SWITCH2__
#include "nup_launch.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/menus/nup_games.hpp"
#endif
#include "web.hpp"
#include "web_games.hpp"
#include "yati/yati.hpp"
#include "yati/source/http.hpp"

#include <algorithm>
#include <cstring>
#include <memory>
#include <span>
#include <string>
#include <vector>
#include <yyjson.h>

namespace sphaira::ui::menu::games_transfer {
namespace {

using grid::FormatBytes;

auto CountTicked(const std::vector<u8>& ticks) -> size_t {
    return static_cast<size_t>(std::count(ticks.begin(), ticks.end(), 1));
}

auto PickedLabel(size_t ticked, size_t total) -> std::string {
    return std::to_string(ticked) + " / " + std::to_string(total);
}

void StartSharing(std::vector<Pick> picks) {
    net::RequireConnection([picks = std::move(picks)]() {
        // an earlier Send files offer would else win over the games on the receiving console.
        fs::FsNativeSd().DeleteFile(fs::FsPath{paths::DATA_ROOT + "/console_send/" + files_transfer::MANIFEST_NAME});
        WebGamesSetShared(picks);

        WebShareResult result;
        const auto rc = WebStartServer("", result);
        if (R_FAILED(rc)) {
            WebGamesClear();
            App::PushErrorBox(rc, "Failed to start folder server"_i18n);
            return;
        }

        if (WebGetProgressBox()) {
            nvgDeleteImage(App::GetVg(), result.qr_image);
            App::Notify("Sharing "_i18n + std::to_string(picks.size()) + " " + "games"_i18n);
            return;
        }

        WebPushServerProgressBox(result.ip_url, result.qr_image, "Send installed games"_i18n,
            "The other console opens Console Transfer → Receive games → Wi-Fi and enters this address."_i18n,
            [](){ WebGamesClear(); });
    });
}

// cable: this console is the USB host (usb:hs) and speaks the tinfoil protocol
// to the other console's PC Install (USB), exactly like Dump → USB transfer
// (Switch 2 Switch); one NSP per installed component of every chosen game.
void StartSendingByCable(const std::vector<Pick>& picks) {
    if (R_FAILED(title::Init())) {
        App::Notify("Could not read the installed games"_i18n);
        return;
    }

    std::vector<title::NspEntry> entries;
    for (const auto& pick : picks) {
        const auto id = pick.app_id;
        std::string name;
        if (const auto data = title::Get(id); data && data->status == title::NacpLoadStatus::Loaded && data->lang.name[0]) {
            name = data->lang.name;
        }
        std::vector<title::NspEntry> game;
        if (const auto rc = title::BuildNspEntries(id, name.c_str(), title::ContentFlag_All, false, game); R_FAILED(rc)) {
            title::Exit();
            App::PushErrorBox(rc, "Failed to prepare NSP dump"_i18n);
            return;
        }
        std::ranges::copy_if(game, std::back_inserter(entries), [&pick](const auto& e) { return pick.HasPart(e.status.application_id); });
    }
    if (entries.empty()) {
        title::Exit();
        App::Notify("No matching installed content to dump"_i18n);
        return;
    }

    std::vector<fs::FsPath> paths;
    for (const auto& e : entries) {
        paths.emplace_back(e.path);
    }

    dump::DumpLocation location{};
    location.entry = {dump::DumpLocationType_UsbS2S, 0};
    location.usb_stream = false;
    auto source = std::make_shared<game::NspSource>(entries);
    dump::Dump(source, location, paths, [](Result){
        title::Exit();
    });
}

auto FetchRemoteGames(ProgressBox* pbox, const std::string& base_url, std::vector<RemoteGame>& out) -> Result {
    curl::Api api;
    api.SetOption(curl::Url{base_url + "/games"});
    api.SetOption(curl::OnProgress{[pbox](s64, s64, s64, s64) { return !pbox->ShouldExit(); }});
    const auto res = curl::ToMemory(api);
    if (pbox->ShouldExit()) {
        return Result_TransferCancelled;
    }
    R_UNLESS(res.success && res.code == 200 && !res.data.empty(), Result_FsInvalidType);

    yyjson_doc* doc = yyjson_read(reinterpret_cast<const char*>(res.data.data()), res.data.size(), 0);
    R_UNLESS(doc, Result_FsInvalidType);
    ON_SCOPE_EXIT(yyjson_doc_free(doc));

    yyjson_val* games = yyjson_obj_get(yyjson_doc_get_root(doc), "games");
    R_UNLESS(yyjson_is_arr(games), Result_FsInvalidType);

    size_t gi, gmax;
    yyjson_val* game;
    yyjson_arr_foreach(games, gi, gmax, game) {
        RemoteGame rg{};
        const char* id = yyjson_get_str(yyjson_obj_get(game, "id"));
        const char* name = yyjson_get_str(yyjson_obj_get(game, "name"));
        if (!id || !*id) {
            continue;
        }
        rg.id = id;
        rg.name = name && *name ? name : id;
        if (const char* base = yyjson_get_str(yyjson_obj_get(game, "base"))) {
            rg.base = base;
        }
        rg.update_version = static_cast<u32>(yyjson_get_uint(yyjson_obj_get(game, "update_version")));

        yyjson_val* files = yyjson_obj_get(game, "files");
        size_t fi, fmax;
        yyjson_val* file;
        if (yyjson_is_arr(files)) {
            yyjson_arr_foreach(files, fi, fmax, file) {
                const char* fname = yyjson_get_str(yyjson_obj_get(file, "name"));
                rg.files.push_back({
                    static_cast<u32>(yyjson_get_uint(yyjson_obj_get(file, "n"))),
                    fname ? fname : "game.nsp",
                    static_cast<s64>(yyjson_get_sint(yyjson_obj_get(file, "size"))),
                });
            }
        }
        yyjson_val* mods = yyjson_obj_get(game, "mods");
        yyjson_val* mod;
        yyjson_arr_foreach(mods, fi, fmax, mod) {
            const char* mname = yyjson_get_str(yyjson_obj_get(mod, "name"));
            rg.mods.push_back({static_cast<u32>(fi), mname ? mname : "", yyjson_get_bool(yyjson_obj_get(mod, "on"))});
        }
        if (!rg.files.empty() || !rg.mods.empty()) {
            out.push_back(std::move(rg));
        }
    }
    R_SUCCEED();
}

// "size · 12 files · 2 mods" under a game of the receive list.
auto Contents(const RemoteGame& g) -> std::string {
    auto out = FormatBytes(static_cast<u64>(g.Size())) + " · " + std::to_string(g.files.size()) + " " + "files"_i18n;
    if (!g.mods.empty()) {
        out += " · " + std::to_string(g.mods.size()) + " " + "mods"_i18n;
    }
    return out;
}

void ShowReport(const std::vector<std::string>& report) {
    std::string message;
    for (const auto& line : report) {
        message += (message.empty() ? "" : "\n") + line;
    }
    if (!message.empty()) {
        App::Push<OptionBox>(message, "OK"_i18n);
    }
}

void InstallRemote(const std::string& base_url, std::shared_ptr<std::vector<RemoteGame>> games, std::shared_ptr<std::vector<u8>> ticks) {
    std::vector<RemoteGame> chosen;
    for (size_t i = 0; i < games->size(); i++) {
        if ((*ticks)[i]) {
            chosen.push_back((*games)[i]);
        }
    }
    if (chosen.empty()) {
        App::Notify("No games chosen"_i18n);
        return;
    }

    auto installed = std::make_shared<size_t>(0);
    auto report = std::make_shared<std::vector<std::string>>();
    App::PopToMenu();
    App::Push<ProgressBox>(0, "Installing "_i18n, chosen.front().name, [base_url, chosen, installed, report](ProgressBox* pbox) -> Result {
        for (const auto& game : chosen) {
            pbox->SetTitle(game.name);
            for (const auto& file : game.files) {
                const auto url = base_url + "/games/file?id=" + game.id + "&n=" + std::to_string(file.n);
                yati::source::Http source{url, "", ""};
                // yati picks the container by the path's extension.
                R_TRY(yati::InstallFromSource(pbox, &source, file.name));
            }
            R_TRY(ReceiveMods(pbox, base_url, game, *report));
            (*installed)++;
        }
        console_files::TellSenderReceived(base_url);
        R_SUCCEED();
    }, [installed, report](Result rc) {
        App::PushErrorBox(rc, "Install failed!"_i18n);
        if (R_SUCCEEDED(rc)) {
            App::Notify("Installed "_i18n + std::to_string(*installed) + " " + "games"_i18n);
            ShowReport(*report);
        }
    });
}

[[maybe_unused]] void ShowReceivePicker(const std::string& base_url, std::shared_ptr<std::vector<RemoteGame>> games) {
    auto ticks = std::make_shared<std::vector<u8>>(games->size(), 1);

    auto options = std::make_unique<Sidebar>("Receive games"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    const auto pick = options->Add<SidebarEntryTextBase>("Choose games"_i18n, PickedLabel(games->size(), games->size()), SidebarEntryTextBase::Callback{},
        "All offered games are ticked. Untick what you do not want."_i18n);
    pick->SetCallback([games, ticks, pick](){
        PopupMultiSelect::Items items;
        for (const auto& g : *games) {
            items.emplace_back(PopupMultiSelect::Item{g.name, Contents(g), false});
        }
        App::Push<PopupMultiSelect>("Choose games"_i18n, items, *ticks, [games, ticks, pick](){
            pick->SetValue(PickedLabel(CountTicked(*ticks), games->size()));
        });
    });

    options->Add<SidebarEntryCallback>("Install"_i18n, [base_url, games, ticks](){
        InstallRemote(base_url, games, ticks);
    }, true, "Base game, updates and DLC are installed one after another."_i18n);
}

#ifdef __SWITCH2__
// Switch 2 cannot install a Switch 1 game: its NSP files go to a folder that a launcher on this card
// scans. A game that is installed here takes the update as an update (console_updates_transfer).

auto DefaultGamesFolder() -> std::string {
    fs::FsNativeSd sd;
    const auto any = [&sd](std::span<const char* const> paths) {
        return std::ranges::any_of(paths, [&sd](const char* p){ return sd.FileExists(p); });
    };
    const auto text = [&sd](const char* path) {
        std::vector<u8> data;
        return R_SUCCEEDED(sd.read_entire_file(path, data))
            ? std::string{reinterpret_cast<const char*>(data.data()), data.size()} : std::string{};
    };
    return nup_launch::GamesFolder(any(nup_launch::BRERUN_PATHS), sd.FileExists(nup_launch::FLOW_MENU),
        text("/nx2-flow/menu.cfg"), any(nup_launch::NLAUNCHER_PATHS) ? text(nup_launch::NLAUNCHER_CFG) : std::string{});
}

void MarkInstalled(std::vector<RemoteGame>& games) {
    if (R_FAILED(title::Init())) {
        return;
    }
    ON_SCOPE_EXIT(title::Exit());
    for (auto& g : games) {
        title::MetaEntries installed;
        g.installed = R_SUCCEEDED(title::GetMetaEntries(std::strtoull(g.id.c_str(), nullptr, 16), installed)) && title::HasContent(installed);
    }
}

Result DownloadFile(ProgressBox* pbox, fs::FsNativeSd& sd, const std::string& url, const std::string& target, s64 size) {
    const fs::FsPath path{target};
    // the same file from an earlier run stays: only what is new (an update) is downloaded.
    if (sd.FileExists(path)) {
        fs::File file;
        s64 have{};
        if (R_SUCCEEDED(sd.OpenFile(path, FsOpenMode_Read, &file)) && R_SUCCEEDED(file.GetSize(&have)) && have == size) {
            R_SUCCEED();
        }
    }

    const fs::FsPath part{target + ".part"};
    R_TRY(sd.CreateDirectoryRecursivelyWithPath(part));
    sd.DeleteFile(part);
    ON_SCOPE_EXIT(sd.DeleteFile(part)); // gone already when the rename worked
    R_TRY(console_files::DownloadSized(pbox, sd, url, part, size));
    sd.DeleteFile(path);
    return sd.RenameFile(part, path);
}

Result DownloadGames(ProgressBox* pbox, const std::string& base_url, const std::vector<RemoteGame>& games, const std::string& folder,
        std::vector<std::string>& report) {
    fs::FsNativeSd sd;
    for (const auto& game : games) {
        std::vector<std::string> names;
        for (const auto& file : game.files) {
            R_UNLESS(files_transfer::IsSafeName(file.name), Result_FsInvalidType);
            names.push_back(file.name);
        }
        R_UNLESS(game.base.empty() || files_transfer::IsSafeName(game.base), Result_FsInvalidType);
        const auto targets = nup_launch::ReceivedPaths(folder, names, game.base);
        pbox->SetTitle(game.name);
        for (size_t i = 0; i < targets.size(); i++) {
            const auto& file = game.files[i];
            pbox->NewTransfer(file.name);
            R_TRY(DownloadFile(pbox, sd, base_url + "/games/file?id=" + game.id + "&n=" + std::to_string(file.n), targets[i], file.size));
        }
        R_TRY(ReceiveMods(pbox, base_url, game, report));
    }
    R_SUCCEED();
}

// the sender leaves its web share to send an update, so this comes after the files.
void ReceiveUpdates(const std::string& base_url, std::vector<RemoteGame> games) {
    if (games.empty()) {
        return;
    }
    if (games.size() == 1) {
        updates_transfer::ReceiveFromHttpGame(base_url, games[0].id, games[0].name);
        return;
    }
    PopupList::Items items;
    for (const auto& g : games) {
        items.push_back(g.name + " v" + std::to_string(g.update_version >> 16));
    }
    App::Push<PopupList>("Receive game update"_i18n, items, [base_url, games](auto index){
        if (index) {
            updates_transfer::ReceiveFromHttpGame(base_url, games[*index].id, games[*index].name);
        }
    });
}

void StartReceiveFiles(const std::string& base_url, const std::vector<RemoteGame>& games, const std::vector<u8>& ticks, const std::string& folder) {
    std::vector<RemoteGame> files, updates;
    for (size_t i = 0; i < games.size(); i++) {
        if (!ticks[i]) {
            continue;
        }
        if (!games[i].installed) {
            files.push_back(games[i]);
            continue;
        }
        if (games[i].update_version) {
            updates.push_back(games[i]);
        }
        if (!games[i].mods.empty()) { // an installed game takes only its mods as files
            files.push_back(games[i]);
            files.back().files.clear();
        }
    }
    if (files.empty() && updates.empty()) {
        App::Notify("Nothing chosen"_i18n);
        return;
    }

    App::PopToMenu();
    if (files.empty()) {
        ReceiveUpdates(base_url, std::move(updates));
        return;
    }
    auto report = std::make_shared<std::vector<std::string>>();
    App::Push<ProgressBox>(0, "Receiving"_i18n, files.front().name, [base_url, files, folder, report, last = updates.empty()](ProgressBox* pbox) -> Result {
        R_TRY(DownloadGames(pbox, base_url, files, folder, *report));
        if (last) { // the updates below still need the sender's server
            console_files::TellSenderReceived(base_url);
        }
        R_SUCCEED();
    }, [base_url, updates, report, count = files.size()](Result rc) {
        if (rc == Result_TransferCancelled) {
            return;
        }
        App::PushErrorBox(rc, "Receive failed!"_i18n);
        if (R_SUCCEEDED(rc)) {
            App::Notify("Received"_i18n + " " + std::to_string(count) + " " + "games"_i18n);
            ShowReport(*report);
            ReceiveUpdates(base_url, updates);
        }
    });
}

// a game that is not installed here comes as files: ask where they go before the download.
void AskFolderAndReceive(const std::string& base_url, std::shared_ptr<std::vector<RemoteGame>> games, std::shared_ptr<std::vector<u8>> ticks) {
    bool has_files{};
    for (size_t i = 0; i < games->size(); i++) {
        has_files |= (*ticks)[i] && !(*games)[i].installed;
    }
    if (!has_files) {
        StartReceiveFiles(base_url, *games, *ticks, {});
        return;
    }

    AskReceiveFolder([base_url, games, ticks](const std::string& folder){
        StartReceiveFiles(base_url, *games, *ticks, folder);
    });
}

void ShowReceiveFilesPicker(const std::string& base_url, std::shared_ptr<std::vector<RemoteGame>> games) {
    auto ticks = std::make_shared<std::vector<u8>>(games->size(), 1);

    auto options = std::make_unique<Sidebar>("Receive games"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    const auto pick = options->Add<SidebarEntryTextBase>("Choose games"_i18n, PickedLabel(games->size(), games->size()), SidebarEntryTextBase::Callback{},
        "All offered games are ticked. Untick what you do not want."_i18n);
    pick->SetCallback([games, ticks, pick](){
        PopupMultiSelect::Items items;
        for (const auto& g : *games) {
            items.emplace_back(PopupMultiSelect::Item{g.name, g.installed && g.mods.empty() ? "Receive game update"_i18n : Contents(g), false});
        }
        App::Push<PopupMultiSelect>("Choose games"_i18n, items, *ticks, [games, ticks, pick](){
            pick->SetValue(PickedLabel(CountTicked(*ticks), games->size()));
        });
    });

    options->Add<SidebarEntryCallback>("Receive"_i18n, [base_url, games, ticks](){
        AskFolderAndReceive(base_url, games, ticks);
    }, true, "Download the ticked files and folders."_i18n);
}
#endif

} // namespace

#ifdef __SWITCH2__
void AskReceiveFolder(std::function<void(const std::string&)> chosen) {
    std::vector<std::string> folders{DefaultGamesFolder()};
    for (const auto& folder : nup_games::GameFolders()) {
        if (folder != folders.front()) {
            folders.push_back(folder);
        }
    }
    PopupList::Items items{folders.begin(), folders.end()};
    items.push_back("Choose folder..."_i18n);

    App::Push<PopupList>("Save to"_i18n, items, [chosen, folders](auto op_index){
        if (!op_index) {
            return;
        }
        if (static_cast<size_t>(*op_index) < folders.size()) {
            chosen(folders[*op_index]);
            return;
        }
        auto browser = std::make_unique<filebrowser::Menu>(MenuFlag_None);
        browser->SetFolderPicker([chosen](const fs::FsPath& path){
            chosen(path.toString());
        }, "Select folder to save to"_i18n, "Save the received files to this folder?"_i18n);
        App::Push(std::move(browser));
    });
}
#endif

void SendPicks(std::vector<Pick> picks, const std::string& title) {
    PopupList::Items items{"Wi-Fi (same network)"_i18n, "USB cable: without mods"_i18n};
    App::Push<PopupList>(title, items, [picks = std::move(picks)](auto op_index){
        if (!op_index) {
            return;
        }
        if (*op_index == 0) {
            StartSharing(picks);
        } else {
            StartSendingByCable(picks);
        }
    });
}

void Send(std::vector<u64> preselected) {
    if (preselected.empty()) {
        ShowSendGrid();
        return;
    }
    std::vector<Pick> picks;
    for (const auto id : preselected) {
        picks.push_back({id});
    }
    SendPicks(std::move(picks), "How is the other console connected?"_i18n);
}

void ReceiveOverWifi();

#ifndef __SWITCH2__
void ReceiveConfirmed() {
    PopupList::Items items{"Wi-Fi (same network)"_i18n, "USB cable"_i18n};
    App::Push<PopupList>("How is the other console connected?"_i18n, items, [](auto op_index){
        if (!op_index) {
            return;
        }
        if (*op_index == 0) {
            ReceiveOverWifi();
            return;
        }
#if ENABLE_NETWORK_INSTALL
        // the other console sends the list the moment it sees this one; the
        // usual USB install screen takes it from there.
        App::Push<ui::menu::dbi::Menu>(ui::menu::MenuFlag_None);
#else
        App::Notify("USB install is not part of this build"_i18n);
#endif
    });
}
#endif

void ReceiveOverWifi() {
    ConnectConsoleTransfer([](const std::string& base_url) { ReceiveFrom(base_url); });
}

void ReceiveFrom(const std::string& base_url, bool files_tried) {
    auto games = std::make_shared<std::vector<RemoteGame>>();
    App::Push<ProgressBox>(0, "Fetching game list..."_i18n, base_url, [base_url, games](ProgressBox* pbox) -> Result {
        R_TRY(FetchRemoteGames(pbox, base_url, *games));
#ifdef __SWITCH2__
        MarkInstalled(*games);
#endif
        R_SUCCEED();
    }, [base_url, games, files_tried](Result rc){
        if (rc == Result_TransferCancelled) {
            return;
        }
        if (R_FAILED(rc) || games->empty()) {
            if (!files_tried) {
                console_files::ReceiveFrom(base_url, true);
            } else {
                App::Push<OptionBox>("The other console offers no files.\n\nOn it, open Console Transfer and choose Send files first."_i18n, "OK"_i18n);
            }
            return;
        }
#ifdef __SWITCH2__
        // an installed game without an update has nothing to receive.
        std::erase_if(*games, [](const RemoteGame& g){ return g.installed && !g.update_version && g.mods.empty(); });
        if (games->empty()) {
            App::Push<OptionBox>("No installed game has an update."_i18n, "OK"_i18n);
            return;
        }
        ShowReceiveFilesPicker(base_url, games);
#else
        // from Receive files nothing has asked about installing yet.
        if (files_tried) {
            App::ConfirmInstall([base_url, games]{ ShowReceivePicker(base_url, games); });
        } else {
            ShowReceivePicker(base_url, games);
        }
#endif
    }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
}

void Receive() {
#ifdef __SWITCH2__
    // nothing is installed here: the files are saved (ConfirmInstall would refuse), over the
    // network or the cable.
#if ENABLE_NETWORK_INSTALL
    PopupList::Items items{"Wi-Fi (same network)"_i18n, "USB cable"_i18n};
    App::Push<PopupList>("How is the other console connected?"_i18n, items, [](auto op_index){
        if (!op_index) {
            return;
        }
        if (*op_index == 0) {
            ReceiveOverWifi();
        } else {
            ReceiveOverCable();
        }
    });
#else
    ReceiveOverWifi();
#endif
#else
    App::ConfirmInstall(ReceiveConfirmed);
#endif
}

} // namespace sphaira::ui::menu::games_transfer
