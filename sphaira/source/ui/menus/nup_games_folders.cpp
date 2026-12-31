// Switch 2: the user's own folders of games, "[game_folders] path_N" in the Hub's config.

#include "ui/menus/nup_games.hpp"
#include "app.hpp"
#include "nup_launch.hpp"

#include <minIni.h>

#include <cstdio>

namespace sphaira::ui::menu::nup_games {
namespace {

constexpr const char* SECTION = "game_folders";

} // namespace

auto GameFolders() -> std::vector<std::string> {
    std::vector<std::string> out;
    ini_browse([](const mTCHAR* section, const mTCHAR*, const mTCHAR* value, void* user) -> int {
        if (section && value && path::EqualsIC(section, SECTION)) {
            nup_launch::SetFolder(*static_cast<std::vector<std::string>*>(user), value, true);
        }
        return 1;
    }, &out, App::CONFIG_PATH);
    return out;
}

bool SetGameFolder(const std::string& folder, bool add) {
    auto list = GameFolders();
    if (!nup_launch::SetFolder(list, folder, add) || !ini_puts(SECTION, nullptr, nullptr, App::CONFIG_PATH)) {
        return false;
    }
    for (std::size_t i = 0; i < list.size(); i++) {
        char key[32];
        std::snprintf(key, sizeof(key), "path_%zu", i);
        if (!ini_puts(SECTION, key, list[i].c_str(), App::CONFIG_PATH)) {
            return false;
        }
    }
    return true;
}

} // namespace sphaira::ui::menu::nup_games
