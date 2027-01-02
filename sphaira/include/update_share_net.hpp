#pragma once

// Game updates between consoles through the system's own transfer (see update_share.hpp).
// Every call here blocks: run it in a ProgressBox or in the install queue.

#include "ui/install_progress.hpp"
#include "update_share.hpp"
#include "yati/container/base.hpp"
#include "yati/source/base.hpp"

#include <string>
#include <switch.h>

namespace sphaira::update_share {

// the status connection between the two Hubs, open for the whole transfer.
struct Session {
    Session() = default;
    ~Session();
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    int fd{-1};
    u32 peer{}; // host byte order, like every address given to ns
    Offer offer{};
    u32 installed{};    // receiving: version of the update already here, 0 = none
    bool not_advised{}; // receiving: between a Switch 1 and a Switch 2, and the game has a Switch 2 version
};

// checks that the file is one genuine-looking update and says which.
Result OpenPackage(yati::source::Base* source, const yati::container::Collections& collections, const std::string& file_name, Package& out);

// waits for a receiving console, then hands it the update installed here.
Result SendInstalled(ui::InstallProgress* progress, u64 app_id, u32 version, const std::string& name);
// the same with an update file.
Result SendFile(ui::InstallProgress* progress, yati::source::Base* source, const Package& package, const std::string& name);

// fetches the offer of the console at `ip` and checks it against this console.
Result Connect(ui::InstallProgress* progress, u32 ip, Session& session);
// takes the offered update. Only after the user agreed.
Result Receive(ui::InstallProgress* progress, Session& session);

// what the user is asked about before InstallHere(): fills the offer of `s` from an update file.
Result DescribePackage(const Package& package, const std::string& name, Session& s);

// installs an update file on this very console: it is both the sender and the receiver.
Result InstallHere(ui::InstallProgress* progress, yati::source::Base* source, const yati::container::Collections& collections, const std::string& file_name);

} // namespace sphaira::update_share
