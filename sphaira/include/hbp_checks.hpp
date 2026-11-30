#pragma once

// Pure checks before a game compress (game_compress.cpp): room on the game's storage and whether an engine
// error is about the console keys. libnx-free; host test tests/test_hbp_checks.cpp.

#include <algorithm>
#include <cstdint>
#include <string_view>

namespace sphaira::hbp {

// what the engine always leaves free (cmake/hbp core/common.h RoomToKeep, roomToKeepOn): 2% of the storage,
// at least 64 MiB. The engine stops a write that would go below it; checking first saves the wasted time.
constexpr std::int64_t RoomToKeep = 64LL << 20;
constexpr std::int64_t RoomToKeepOn(std::int64_t total) { return std::max(RoomToKeep, total / 50); }

// free bytes a compress needs on the game's storage: the new copy goes beside the old one until it is checked
// (as the engine's own app asks, app_work.cpp needRoom(storage, outputBytes)).
constexpr std::int64_t RoomNeeded(std::int64_t after, std::int64_t total) { return after + RoomToKeepOn(total); }

// the engine's messages about missing or wrong console keys (v1.5.6: core/crypto.cpp, nca.cpp, title.cpp) and
// the bridge's own "prod.keys not found". A missing title key ("... to title.keys beside your keys") is not one:
// dumping the console keys does not bring it.
inline bool IsKeysProblem(std::string_view error) {
    if (error.find("title.keys") != std::string_view::npos) {
        return false;
    }
    return error.find("prod.keys") != std::string_view::npos || error.find("is not in your keys") != std::string_view::npos ||
           error.find("header_key may be wrong") != std::string_view::npos;
}

} // namespace sphaira::hbp
