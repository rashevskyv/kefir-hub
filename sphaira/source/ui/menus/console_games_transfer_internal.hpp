#pragma once

// Console Transfer, installed games: what the sender offers and the receiver's steps,
// shared by console_games_transfer.cpp, console_games_mods.cpp and console_games_pick.cpp.

#include "games_transfer_plan.hpp"
#include "ui/progress_box.hpp"

#include <switch.h>

#include <functional>
#include <string>
#include <vector>

namespace sphaira::ui::menu::game {
struct Entry;
}

namespace sphaira::ui::menu::games_transfer {

using Pick = sphaira::games_transfer::Pick;

struct RemoteFile {
    u32 n{};
    std::string name{};
    s64 size{};
};

struct RemoteMod {
    u32 m{};
    std::string name{};
    bool on{};
};

struct RemoteGame {
    std::string id{};
    std::string name{};
    std::string base{}; // the base NSP name, also when the base is not sent
    u32 update_version{};
    bool installed{}; // on this console (Switch 2 only): it takes the update as an update
    std::vector<RemoteFile> files{};
    std::vector<RemoteMod> mods{};

    auto Size() const -> s64 {
        s64 total{};
        for (const auto& f : files) {
            total += f.size;
        }
        return total;
    }
};

// installs the offered mods of one game. A mod that fails is named in `report`, the others still come.
Result ReceiveMods(ui::ProgressBox* pbox, const std::string& base_url, const RemoteGame& game, std::vector<std::string>& report);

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
void StartSendingByCable(const std::vector<Pick>& picks, const std::string& wait = {});

#ifdef __SWITCH2__
// asks for the folder received games go to.
void AskReceiveFolder(std::function<void(const std::string&)> chosen);
// console_games_cable.cpp: saves the games the other console sends over the USB cable.
void ReceiveOverCable();
#endif

} // namespace sphaira::ui::menu::games_transfer
