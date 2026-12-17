#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#ifndef __SWITCH2__
#include "forwarder_auto_plan.hpp"
#include <algorithm>
#include <span>
#endif

namespace sphaira::launch32 {

// The first instruction is an unconditional A32 branch (AL, B).
constexpr bool IsArm32(std::uint32_t instruction) {
    return (instruction >> 24) == 0xea;
}

#ifndef __SWITCH2__
enum class Source { Unsupported, Game, Hub };

// The auto-installer groups games with Album. Here the return destination matters.
constexpr Source Classify(bool application, std::uint64_t id) {
    if (!application) return Source::Unsupported;
    if (id == forwarder_auto::KEFIR_HUB_FORWARDER_TID) return Source::Hub;
    if ((id >> 56) == 1 && id >= 0x0100000000010000ULL) return Source::Game;
    return Source::Unsupported;
}

constexpr std::string_view Unquote(std::string_view path) {
    if (path.size() >= 2 && path.front() == '"' && path.back() == '"') {
        return path.substr(1, path.size() - 2);
    }
    return path;
}

// An interrupted write to a preallocated temporary file can leave a zero-filled tail.
// A published exefs.nsp must match in full, even if the cfg looks like ours.
inline bool IsStagedCopy(std::span<const std::uint8_t> data, std::span<const std::uint8_t> expected) {
    if (data.empty() || data.size() != expected.size()) return false;
    const auto mismatch = std::mismatch(data.begin(), data.end(), expected.begin());
    return std::all_of(mismatch.first, data.end(), [](auto byte) { return byte == 0; });
}

inline std::string MakeConfig(Source src, std::string_view path, std::string_view argv, std::size_t path_limit) {
    constexpr std::string_view separators{"\r\n\0", 3};
    if (src == Source::Unsupported || !path.starts_with("sdmc:/") || path.size() >= path_limit ||
        argv.empty() || argv.size() >= 2048 || path.find_first_of(separators) != path.npos ||
        argv.find_first_of(separators) != argv.npos) {
        return {};
    }
    std::string cfg{path};
    cfg += '\n';
    cfg += argv;
    cfg += src == Source::Game ? "\nhome\n" : "\nrestart\n";
    return cfg;
}

inline bool MatchesConfig(Source src, std::string_view cfg, std::size_t path_limit) {
    const auto first = cfg.find('\n');
    if (first == cfg.npos) return false;
    const auto second = cfg.find('\n', first + 1);
    return second != cfg.npos && cfg == MakeConfig(src, cfg.substr(0, first),
        cfg.substr(first + 1, second - first - 1), path_limit);
}
#endif

} // namespace sphaira::launch32
