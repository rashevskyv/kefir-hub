#pragma once

#include <cstddef>
#include <cstdint>

namespace sphaira::ui::menu::dbi {

// One game = its base, its update and its DLC. The install order keeps them together:
// base (rank 0), then the update (1), then the DLC (2), game by game in queue order.
// A file without a title id is a group of its own.
struct GroupKey {
    uint64_t group{};
    int rank{};
};

constexpr GroupKey GroupKeyOf(uint64_t id, size_t index) {
    if (!id) return {~0ULL - index, 0};
    if ((id & 0xFFF) == 0) return {id, 0};                    // base game
    if ((id & 0xFFF) == 0x800) return {id & ~0xFFFULL, 1};    // update
    return {(id & ~0xFFFULL) - 0x1000, 2};                    // DLC
}

// a comes before b in the install order of one game.
constexpr bool GroupKeyBefore(const GroupKey& a, size_t ai, const GroupKey& b, size_t bi) {
    return a.rank != b.rank ? a.rank < b.rank : ai < bi;
}

} // namespace sphaira::ui::menu::dbi
