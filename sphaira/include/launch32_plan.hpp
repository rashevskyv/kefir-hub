#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#ifndef __SWITCH2__
#include "forwarder_auto_plan.hpp"
#include <algorithm>
#include <iterator>
#include <span>
#endif

namespace sphaira::launch32 {

// The first instruction is an unconditional A32 branch (AL, B).
constexpr bool IsArm32(std::uint32_t instruction) {
    return (instruction >> 24) == 0xea;
}

#ifndef __SWITCH2__
enum class Source { Unsupported, Game, Hub };

// Memory layouts of the Xenosphere kernel patches, which Atmosphere of Kefir has (Kefirosphere core 0029-0036).
// The kernel picks one by the start of the NPDM name; any other kernel ignores the name.
enum class Layout : std::uint8_t { None, Vita32, Ctr32, Big32 };
inline constexpr Layout LAYOUTS[]{Layout::None, Layout::Vita32, Layout::Ctr32, Layout::Big32};

constexpr const char* NpdmName(Layout layout) {
    switch (layout) {
        case Layout::Vita32: return "vita32hb"; // PS Vita: 0x80000000-0xBFFFFFFF stays free
        case Layout::Ctr32:  return "ctr32hbl"; // Nintendo 3DS
        case Layout::Big32:  return "big32hbl"; // one big heap
        case Layout::None:   break;
    }
    return "hbl32";
}

// The 3DS and PS Vita emulators expect all 4 cores.
constexpr bool WantsFourCores(Layout layout) {
    return layout == Layout::Vita32 || layout == Layout::Ctr32;
}

// MOD0 header, then up to 8 records of 12 bytes: "LNY?", "OUN0" and "XEN0". The word after "XEN0" is the layout.
inline constexpr std::size_t MOD0_HEADER_SIZE = 0x1C, MOD0_RECORD_SIZE = 0xC, MOD0_RECORDS = 8;

inline Layout ParseLayout(std::span<const std::uint8_t> mod0) {
    const auto word = [mod0](std::size_t at) {
        return mod0[at] | mod0[at + 1] << 8 | mod0[at + 2] << 16 | static_cast<std::uint32_t>(mod0[at + 3]) << 24;
    };
    constexpr std::uint32_t MOD0 = 0x30444F4D, LNY = 0x594E4C, OUN0 = 0x304E554F, XEN0 = 0x304E4558;
    if (mod0.size() < MOD0_HEADER_SIZE || word(0) != MOD0) return Layout::None;
    for (std::size_t i = 0; i < MOD0_RECORDS; i++) {
        const auto at = MOD0_HEADER_SIZE + i * MOD0_RECORD_SIZE;
        if (at + MOD0_RECORD_SIZE > mod0.size()) break;
        const auto magic = word(at);
        if (magic == XEN0) {
            const auto id = word(at + 4);
            return id < std::size(LAYOUTS) ? LAYOUTS[id] : Layout::None;
        }
        if (magic != OUN0 && (magic & 0xFFFFFF) != LNY) break; // no more records, this is code or data
    }
    return Layout::None;
}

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
