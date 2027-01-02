#pragma once

#include <functional>
#include <string>

namespace sphaira::ui {
struct ProgressBox;
}

namespace sphaira::ui::menu {

// a console of the network that offers what the receiving screen needs.
struct ConsoleOffer {
    std::string address{}; // "192.168.0.97"
    std::string where{};   // what the receiver connects to (a base URL); may stay empty
    std::string what{};    // "Hades v3": the row when several consoles answer
};

// asks the console at offer.address for its offer and fills the rest. Runs on a worker; false = nothing of the kind.
using ConsoleProbe = std::function<bool(ProgressBox* pbox, ConsoleOffer& offer)>;

// searches the network until a console with an offer answers, then runs `chosen`; several consoles are shown as
// a list. "Enter an address" in the search and in the list runs `by_address`. The network must be up.
void FindConsole(ConsoleProbe probe, std::function<void(const ConsoleOffer&)> chosen, std::function<void()> by_address);

// "How is the other console connected?", then the chosen way. `what` names the thing that goes over, `back` runs
// when B closes the question. Without `cable` there is nothing to ask: a Switch 2 cannot send over the cable.
void AskConsoleLink(const std::string& what, std::function<void()> wifi, std::function<void()> cable, std::function<void()> back = {});

} // namespace sphaira::ui::menu
