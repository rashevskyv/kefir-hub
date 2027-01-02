#include "translation_news.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::mods;

namespace {

auto Translation(const char* id, const char* game_version, const char* sha256) -> CatalogTranslation {
    return {.passport = {.name = id, .id = id}, .builds = {{.game_version = game_version, .version = "v1", .sha256 = sha256}}};
}

} // namespace

int main() {
    const uint64_t zelda = 0x0100ABCD00000000;
    const uint64_t mario = 0x0100ABCD00010000;

    // the user has a newer game than the translation, and asked for an update
    std::vector<InstalledGame> games{{.id = zelda, .version = "1.2.0", .mods = {{.name = "a", .id = "a", .sha256 = "old"}},
        .tabs = {{Translation("a", "1.0.0", "old")}}}};
    const std::string request = "0100ABCD00000000 a 1.2.0\n";

    auto news = FindNews(games, request, {std::to_string(zelda) + " a"});
    assert(news.updated.empty() && news.added.empty() && news.requests == request); // still waits

    // the catalog has a build for that version now: told once, and the request is gone
    games[0].tabs = {{Translation("a", "1.2.0", "new")}};
    news = FindNews(games, request, {std::to_string(zelda) + " a"});
    assert(news.updated == std::vector<uint64_t>{zelda} && news.requests.empty() && news.added.empty());

    // two requests for one game are one line of news; a line that is not ours is dropped
    news = FindNews(games, request + "0100ABCD00000000 a 1.1.0\nrubbish\n", {std::to_string(zelda) + " a"});
    assert(news.updated.size() == 1 && news.requests.empty());

    // a game with a translation it does not have: new once
    games = {{.id = mario, .version = "1.0.0", .tabs = {{Translation("b", "1.0.0", "x")}}}};
    news = FindNews(games, "", {});
    assert(news.added == std::vector<uint64_t>{mario} && news.told.contains(std::to_string(mario) + " b"));
    assert(FindNews(games, "", news.told).added.empty());

    // the same translation on one more site is not new, and stays known when only that site answers later
    games[0].tabs = {{Translation("b", "1.0.0", "x"), Translation("b2", "1.0.0", "y")}};
    auto again = FindNews(games, "", news.told);
    assert(again.added.empty());
    games[0].tabs = {{Translation("b2", "1.0.0", "y")}};
    assert(FindNews(games, "", again.told).added.empty());

    // also when the only copy there names the one that was told
    games[0].tabs = {{Translation("b3", "1.0.0", "y")}};
    games[0].tabs[0][0].same_as = {"b"};
    assert(FindNews(games, "", news.told).added.empty());

    // one made for another version of the game is not told, and not remembered: it is told when a build fits
    games = {{.id = mario, .version = "1.0.0", .tabs = {{Translation("c", "2.0.0", "z")}}}};
    news = FindNews(games, "", {});
    assert(news.added.empty() && news.told.empty());

    // one that the game has is not new, also not after the user removes it
    games = {{.id = mario, .version = "1.0.0", .mods = {{.name = "d", .id = "d", .sha256 = "q"}}, .tabs = {{Translation("d", "1.0.0", "q")}}}};
    news = FindNews(games, "", {});
    assert(news.added.empty());
    games[0].mods.clear();
    assert(FindNews(games, "", news.told).added.empty());

    // "Update all" takes the installed translations with a newer build, as a passport of that build
    games = {{.id = zelda, .version = "1.0.0", .mods = {{.name = "a", .version = "v0", .id = "a", .game_version = "1.0.0", .sha256 = "old"}},
        .tabs = {{Translation("a", "1.0.0", "new")}, {Translation("b", "1.0.0", "x")}}}};
    const auto pending = PendingUpdates(games[0]);
    assert(pending.size() == 1 && pending[0].game == zelda && pending[0].passport.sha256 == "new" && pending[0].installed == "1.0.0");
    assert(pending[0].was == "v0" && pending[0].passport.version == "v1"); // the row of the Updater: installed and newest


    // "Download all" takes the first translation that fits, for a game that has none
    bool other{};
    games = {{.id = zelda, .version = "1.0.0", .tabs = {{Translation("a", "2.0.0", "x")}, {Translation("b", "1.0.0", "y")}}}};
    const auto install = PendingInstall(games[0], &other);
    assert(install && install->passport.sha256 == "y" && install->game == zelda && !other);
    games[0].mods = {{.name = "b", .id = "b", .sha256 = "y"}};
    assert(!PendingInstall(games[0], &other) && !other);
    games[0].mods = {{.name = "own", .lang = "uk", .id = "own"}}; // a translation that no catalog has
    assert(!PendingInstall(games[0], &other) && !other);
    games[0] = {.id = zelda, .version = "1.0.0", .tabs = {{Translation("a", "2.0.0", "x")}}};
    assert(!PendingInstall(games[0], &other) && other);

    // a request made for "another version" is not answered while the site still has that archive only
    games = {{.id = zelda, .version = "1.1.5", .tabs = {{Translation("a", "1.1.5_64113", "x")}}}};
    news = FindNews(games, "0100ABCD00000000 a 1.1.5\n", {});
    assert(news.updated.empty() && !news.requests.empty());

    // nor is one for a game between two archives
    games[0].tabs = {{Translation("a", "1.0.0", "x")}};
    games[0].tabs[0][0].builds.push_back({.game_version = "2.0.0", .version = "v2", .sha256 = "y"});
    news = FindNews(games, "0100ABCD00000000 a 1.1.5\n", {});
    assert(news.updated.empty() && !news.requests.empty());

    std::printf("translation news: ok\n");
}
