#pragma once

// Console Transfer, installed games: what the sender offers and the receiver's steps,
// shared by the console_games_*.cpp files.

#include "fs.hpp"
#include "games_transfer_plan.hpp"
#include "ui/progress_box.hpp"

#include <switch.h>

#include <functional>
#include <map>
#include <string>
#include <vector>
#include <yyjson.h>

namespace sphaira::ui::menu::game {
struct Entry;
}
namespace sphaira::ui::menu::save {
struct ReceivedSave;
}
namespace sphaira::yati::source {
struct Usb;
}

namespace sphaira::ui::menu::games_transfer {

using Pick = sphaira::games_transfer::Pick;
using PackedSave = sphaira::games_transfer::PackedSave;

struct RemoteFile {
    u32 n{};
    std::string name{};
    s64 size{};
};

// a file of a mod or a save. `path` is on the sender.
struct WireFile {
    std::string path{};
    s64 size{};
};

struct RemoteMod {
    u32 m{};
    std::string name{};
    bool on{};
    std::map<std::string, WireFile> files{}; // by place; over Wi-Fi they are asked for with /games/mods
};

struct RemoteGame {
    std::string id{};
    std::string name{};
    std::string base{}; // the base NSP name, also when the base is not sent
    u32 update_version{};
    bool installed{}; // on this console (Switch 2 only): it takes the update as an update
    std::vector<RemoteFile> files{};
    std::vector<RemoteMod> mods{};
    std::vector<PackedSave> saves{}; // path: on the sender

    auto HasExtras() const -> bool { return !mods.empty() || !saves.empty(); }

    auto Size() const -> s64 {
        s64 total{};
        for (const auto& f : files) {
            total += f.size;
        }
        return total;
    }
};

// the mods and saves of one game in the sender's JSON (GET /games, and the list on the cable).
void ParseExtras(yyjson_val* json, RemoteGame& game);

// brings one file of the sender to `to`: over HTTP or over the cable.
using Fetch = std::function<Result(ui::ProgressBox* pbox, fs::FsNativeSd& fs, const WireFile& file, const fs::FsPath& to)>;
auto HttpFetch(const std::string& base_url) -> Fetch;
// the cable was lost: everything stops here, the caller may connect again and call the same step once more.
auto IsCableLost(Result rc) -> bool;

// installs the offered mods of one game. A mod that fails is named in `report`, the others still come.
// base_url empty: the files of the mods are known already (cable).
Result ReceiveMods(ui::ProgressBox* pbox, const std::string& base_url, const Fetch& fetch, const RemoteGame& game, std::vector<std::string>& report);
// puts the offered saves of one game into the backup folder; save::Menu::RestoreReceived takes them from there.
Result ReceiveSaves(ui::ProgressBox* pbox, const Fetch& fetch, const RemoteGame& game, std::vector<save::ReceivedSave>& out, std::vector<std::string>& report);
// the mods and saves of all games of a cable session: its last name (EXTRAS_NAME).
Result ReceiveExtras(ui::ProgressBox* pbox, yati::source::Usb& usb, std::vector<save::ReceivedSave>& out, std::vector<std::string>& report);

// a save of a game that can be sent. Cache storages are left out: the game makes them anew.
struct SaveItem {
    std::string key{}; // save::SaveEntryKey
    std::string nick{}; // the user, or the save type
    FsSaveDataInfo info{};
};
auto ListSaves(u64 app_id) -> std::vector<SaveItem>;
// backs the chosen saves up into a folder of their own, then calls `then`; without saves at once. UI thread.
void PackSaves(std::vector<Pick> picks, std::function<void(std::vector<PackedSave> packed)> then);
void DeletePackedSaves();
// the end of a receive: restores the saves and shows one summary of `done` and `report`; without saves, a
// notification and the report. `then` runs last. UI thread.
void FinishReceive(std::string done, std::vector<save::ReceivedSave> saves, const std::vector<std::string>& report, std::function<void()> then = {});

// every application with installed content, by name.
Result ScanInstalled(ui::ProgressBox* pbox, std::vector<game::Entry>& out);
// the grid of installed games with marks; calls SendPicks with the choice.
void ShowSendGrid();
// the list of parts of one game with a tick each, then SendPicks.
void ShowSendParts(u64 app_id);
// how to send (Wi-Fi or USB cable), then does it. `what` names the choice, `back` runs when B closes the question.
void SendPicks(std::vector<Pick> picks, const std::string& what, std::function<void()> back = {});

// offers the choice to the console on the USB cable: the tinfoil list of PC Install (USB). `wait` tells the
// user what to open there.
void StartSendingByCable(const std::vector<Pick>& picks, const std::vector<PackedSave>& saves = {}, const std::string& wait = {});

#ifdef __SWITCH2__
// asks for the folder received games go to.
void AskReceiveFolder(std::function<void(const std::string&)> chosen);
// console_games_cable.cpp: saves the games the other console sends over the USB cable.
void ReceiveOverCable();
#endif

} // namespace sphaira::ui::menu::games_transfer
