// Switch 2, Saves screen: tiles of the games that run from files. Their saves are folders on the card that a
// launcher keeps, not console saves: the tile shows their size. Its actions are in save_file_backup.cpp.

#include "ui/menus/save_menu.hpp"
#include "ui/menus/nup_games_internal.hpp"
#include "i18n.hpp"

#include <algorithm>
#include <cstdio>
#include <unordered_set>

namespace sphaira::ui::menu::save {

struct Menu::FileGames {
    nup_games::Donor donor;
    std::vector<nup_games::Game> games;
    std::vector<u64> save_bytes; // parallel to games
};

void Menu::AddFileGames(bool reread) {
    if (reread || !m_file_games) {
        m_file_games = std::make_shared<FileGames>();
        m_file_games->donor = nup_games::ReadDonor();
        m_file_games->games = nup_games::LoadGames(m_file_games->donor);
        for (const auto& g : m_file_games->games) {
            u64 bytes{};
            for (const auto& f : nup_games::SaveFolders(g.info.title_id)) {
                bytes += f.bytes;
            }
            m_file_games->save_bytes.push_back(bytes);
        }
    }

    auto& games = m_file_games->games;
    std::unordered_set<u64> added;
    for (size_t i = 0; i < games.size(); i++) {
        auto& g = games[i];
        const auto id = g.info.title_id;
        // the saves are found by the id. An update in a file of its own is not a game when the base is there too
        const bool update_only = !g.switch1 && !g.info.has_base && std::ranges::any_of(games, [id](const auto& o) {
            return o.info.title_id == id && o.info.has_base;
        });
        if (!id || update_only || !added.insert(id).second) {
            continue;
        }
        g.icon_tried = false; // the picture of the last tile went with it
        Entry e{};
        e.application_id = id;
        e.save_data_type = FsSaveDataType_Account;
        e.status = title::NacpLoadStatus::Loaded;
        e.file_game = {m_file_games, &g}; // keeps the whole list
        e.sort_size = m_file_games->save_bytes[i];
        std::snprintf(e.lang.name, sizeof(e.lang.name), "%s", g.name.c_str());
        std::snprintf(e.lang.author, sizeof(e.lang.author), "%s", "Game from a file"_i18n.c_str());
        m_entries.emplace_back(std::move(e));
    }
}

void Menu::OpenFileGame(const Entry& e) {
    if (e.file_game) {
        auto game = *e.file_game;
        game.image = e.image; // the tile owns the picture and stays under the card
        nup_games::ShowInfo(game, m_file_games->donor, [game]() { nup_games::ChooseLauncher(game, {}); }, true);
    }
}

} // namespace sphaira::ui::menu::save
