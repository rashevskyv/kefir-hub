#pragma once

#include "fs.hpp"
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace sphaira::ui::menu::game {

struct GameSaveRow {
    FsSaveDataInfo info{};
    std::string account{};
    FsSaveDataExtraData extra{};
    Result extra_rc{0};
    bool has_extra{false};
    bool missing{false}; // a user without a save yet: info holds only the game and the user
};

auto GetSaveSpaceLabel(u8 space_id) -> std::string;
auto FormatSaveInfoMessage(const GameSaveRow& row) -> std::string;

void LoadGameSaves(u64 app_id, std::vector<GameSaveRow>& out_saves, u64& out_allocated_size);

void PromptCreateSaveSlot(
    u64 app_id,
    const std::string& game_name,
    const std::vector<GameSaveRow>& current_saves,
    std::function<void()> on_refresh,
    std::optional<AccountUid> user = std::nullopt // nullopt: ask which user
);

void PromptIncreaseSaveSize(
    const std::string& game_name,
    const GameSaveRow& row,
    std::function<void()> on_refresh
);

} // namespace sphaira::ui::menu::game
