#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace sphaira::ui::menu::game {

inline constexpr std::size_t kMaxGameBadges = 8;

// Same labels the cover pills use (GC / Base / DLC / Update / LayeredFS / "-").
// List rows also pass include_storage so SD and NAND show as pills, not [S|N].
inline auto CollectGameBadgeLabels(
    bool on_sd, bool on_nand, bool on_gamecard,
    bool has_base, bool has_update, bool has_dlc, bool layeredfs,
    bool include_storage,
    std::array<const char*, kMaxGameBadges>& out) -> std::size_t
{
    std::size_t n = 0;
    if (include_storage) {
        if (on_sd) {
            out[n++] = "SD";
        }
        if (on_nand) {
            out[n++] = "NAND";
        }
    }
    if (on_gamecard) {
        out[n++] = "GC";
    }
    if (has_base) {
        out[n++] = "Base";
    }
    if (has_dlc) {
        out[n++] = "DLC";
    }
    if (has_update) {
        out[n++] = "Update";
    }
    if (layeredfs) {
        out[n++] = "LayeredFS";
    }
    if (!has_base) {
        out[n++] = "-";
    }
    return n;
}

// The size of a game on a cover and in the list: a pill for every storage that holds a part of
// it, then the total. A part on the game card counts under GC, so an update on the SD card
// never passes the card's size off as SD. Nothing known yet: no pills, 0 bytes.
struct GameSizeLine {
    std::array<const char*, 3> storage{};
    std::size_t count{};
    std::uint64_t bytes{};
};

inline auto CollectGameSizeLine(std::uint64_t sd, std::uint64_t nand, std::uint64_t gc) -> GameSizeLine {
    GameSizeLine out{};
    if (sd) {
        out.storage[out.count++] = "SD";
    }
    if (nand) {
        out.storage[out.count++] = "NAND";
    }
    if (gc) {
        out.storage[out.count++] = "GC";
    }
    out.bytes = sd + nand + gc;
    return out;
}

} // namespace sphaira::ui::menu::game
