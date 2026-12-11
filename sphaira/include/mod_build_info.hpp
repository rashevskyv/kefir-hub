#pragma once

// How Kefir's fs.mitm built the game's LayeredFS at the last start of the game. With the
// low-memory builder switched on (enable_incremental_romfs_build in system_settings.ini,
// Kefirosphere patch core 0039) it writes "key=value" lines to
// /atmosphere/contents/<id>/romfs_build_info.txt. The file is not a mod and the Hub never
// changes it. Pure logic, host-tested in tests/test_mod_build_info.cpp.

#include "mod_loaders.hpp"

#include <cstdint>
#include <cstdlib>
#include <optional>
#include <string_view>

namespace sphaira::mods {

inline constexpr const char* BUILD_INFO_FILE = "romfs_build_info.txt";
inline constexpr const char* LOW_MEMORY_KEY = "enable_incremental_romfs_build"; // section [atmosphere]

enum class Builder : uint8_t {
    LowMemory, // the new builder: memory follows the number of mod files
    Classic,   // the old one. Also the normal answer for a romfs.bin mod
    None,      // both failed: the game ran without its mods
};

struct BuildInfo {
    Builder builder{};
    uint32_t ms{}; // how long the build took
};

// nullopt: not the file, or a builder this Hub does not know.
inline auto ParseBuildInfo(std::string_view text) -> std::optional<BuildInfo> {
    const auto builder = detail::Value(text, "builder");
    if (!builder) {
        return std::nullopt;
    }
    BuildInfo out;
    if (*builder == "incremental") {
        out.builder = Builder::LowMemory;
    } else if (*builder == "classic") {
        out.builder = Builder::Classic;
    } else if (*builder == "passthrough") {
        out.builder = Builder::None;
    } else {
        return std::nullopt;
    }
    out.ms = static_cast<uint32_t>(std::strtoul(detail::Value(text, "build_ms").value_or("0").c_str(), nullptr, 10));
    return out;
}

} // namespace sphaira::mods
