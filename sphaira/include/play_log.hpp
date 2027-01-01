#pragma once

#include <cstdint>
#include <cstdio>
#include <string>

// One line of the console's own play log (pdm:qry) for errors.txt: what ran before a file got locked.
namespace sphaira::play_log {

// The arguments are the fields of PdmPlayEvent, the numbers are those of libnx. "" = not worth a line:
// focus changes, and applets such as the keyboard. pdm keeps the high half of a program id first.
inline auto Describe(int type, int applet_id, int event, std::uint32_t id_hi, std::uint32_t id_lo, int power) -> std::string {
    char text[32];
    if (type == 2) { // power state change: sleep, wake, shutdown
        std::snprintf(text, sizeof(text), "power state %d", power);
        return text;
    }
    // applet events only: an application (a game or a HOME icon) and the Album, which opens the Homebrew Menu
    if (type != 0 || (applet_id != 0x01 && applet_id != 0x15)) {
        return {};
    }
    const bool start = event == 0;
    if (!start && event != 1 && event != 5 && event != 6) { // the three kinds of "exit"
        return {};
    }
    std::snprintf(text, sizeof(text), "%s %08X%08X", start ? "start" : "exit", id_hi, id_lo);
    return text;
}

} // namespace sphaira::play_log
