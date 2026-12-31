#pragma once

// The pure decisions of the Homebrew download tiles.
// libnx-free, so tests/test_homebrew_tiles.cpp runs it on the host.

#include "ui/menus/kefir/kefir_apps_state.hpp"

#include <algorithm>
#include <cstdint>
#include <string_view>

namespace sphaira::ui::menu::homebrew {

// this scanned app is the app of the tile: the same file, or the same name in another folder
inline auto IsTileApp(const kefir::GithubApp& app, std::string_view path, std::string_view name) -> bool {
    return kefir::SamePath(path, app.nro_path) || kefir::SamePath(name, app.name);
}

// a body this small is not the app (a redirect answer): no progress yet
inline constexpr std::int64_t TILE_MIN_TOTAL = 64 * 1024;

// how much of the icon has colour while the download runs; 1.0 is only for a finished one
inline auto TileProgress(std::int64_t now, std::int64_t total) -> float {
    if (total < TILE_MIN_TOTAL || now <= 0) {
        return 0.f;
    }
    return std::min(0.99f, static_cast<float>(static_cast<double>(now) / static_cast<double>(total)));
}

// one frame of the shown progress towards the real one; reaches the target, never passes it.
// ticks: the length of the frame in 1/60 s
inline auto TileEase(float shown, float target, float ticks = 1.f) -> float {
    if (target <= shown) {
        return target;
    }
    return std::min(target, shown + std::max(0.01f, (target - shown) * 0.2f) * ticks);
}

// the menu ran a frame in the last half second: the user still looks at it
inline constexpr std::uint64_t TILE_SEEN_NS = 500'000'000ULL;

inline auto TileMayLaunch(std::uint64_t now_ns, std::uint64_t last_frame_ns) -> bool {
    return last_frame_ns && now_ns >= last_frame_ns && now_ns - last_frame_ns <= TILE_SEEN_NS;
}

// the downloaded file is a whole nro: it has its name block and it is as long as its headers say
inline auto IsWholeNro(bool has_nacp, std::int64_t file_size, std::int64_t header_size) -> bool {
    return has_nacp && header_size > 0 && file_size >= header_size;
}

// one RGBA pixel of the grey picture: luminance with a lower contrast
inline void GreyPixel(std::uint8_t* p) {
    const int l = (p[0] * 77 + p[1] * 150 + p[2] * 29) >> 8;
    p[0] = p[1] = p[2] = static_cast<std::uint8_t>(128 + (l - 128) * 3 / 4);
}

} // namespace sphaira::ui::menu::homebrew
