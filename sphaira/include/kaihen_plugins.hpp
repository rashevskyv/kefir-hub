#pragma once

// Settings and native plugins of kaiHEN 1.0.0 and newer (Switch 2 build only), see kaihen_plugins.cpp.
// Layouts and values: libkaihen/include/kaihen/protocol.h (ISC) of ouncebrew/kaihen 1.0.0.
// Everything here but the three screens needs no console: tests/test_kaihen_plugins.cpp runs it.

#include "path_util.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace sphaira::kaihen_plugins {

inline constexpr std::uint32_t PROTOCOL_1_0_0 = 15;        // HenStatus::protocol_version of kaiHEN 1.0.0
inline constexpr std::uint32_t PHASE_FINISHED = 3;         // of an action
inline constexpr std::uint32_t RESULT_STILL_RUNNING = 0xD5C; // asked to close, still running after 5 seconds

struct HenStatus { std::uint64_t process_id; std::uint32_t protocol_version, initialization_result; };
struct PluginName { char name[64]; };
struct ActionRequest { PluginName name; std::uint32_t action, reserved; };
struct ActionStatus { std::uint32_t phase, stage, result, outcome; std::uint64_t process_id; };
struct PluginProcess { std::uint64_t process_id; std::uint32_t state, reserved; };
static_assert(sizeof(HenStatus) == 16 && sizeof(ActionRequest) == 72 && sizeof(ActionStatus) == 24 && sizeof(PluginProcess) == 16);

enum State : std::uint32_t { State_Stopped, State_Running, State_Unknown, State_Closing };
enum Action : std::uint32_t { Action_Start = 1, Action_Stop, Action_Restart, Action_ForceStop, Action_ForceRestart };

// the values of [hbloader] override_key in kaihen.ini; R is kaiHEN's default
inline constexpr std::array<const char*, 16> BUTTON_NAMES{
    "R", "L", "ZR", "ZL", "A", "B", "X", "Y", "DUP", "DDOWN", "DLEFT", "DRIGHT", "PLUS", "MINUS", "LS", "RS"};

inline auto ButtonIndex(std::string_view name) -> int {
    for (int i = 0; i < static_cast<int>(BUTTON_NAMES.size()); i++) {
        if (path::EqualsIC(name, BUTTON_NAMES[i])) {
            return i;
        }
    }
    return 0;
}

// A folder (or <name>.nso) of /kaihen/plugins that kaiHEN starts: not a hidden one, not macOS
// leftovers, not the LayeredFS that kaiHEN has built in.
inline auto IsPluginName(std::string_view name) -> bool {
    return !name.empty() && name.size() < sizeof(PluginName::name) && name.front() != '.' &&
        !path::EqualsIC(name, "__MACOSX") && !path::EqualsIC(name, "layeredfs");
}

auto IsSupported() -> bool; // the running kaiHEN is 1.0.0 or newer
void ShowSettings();
void ShowPlugins();

} // namespace sphaira::kaihen_plugins
