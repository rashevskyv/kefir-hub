#pragma once

// What the Hub tells the user about translations when it starts: a translation the user asked to update is updated,
// or an installed game has a translation it did not have before. Each is told once.
// Pure: tests/test_translation_news.cpp.

#include "mod_translation.hpp"

#include <cstdint>
#include <cstdlib>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::mods {

// "Request an update" writes here, one line a request: "<game, 16 hex> <translation id> <game version>"
inline constexpr const char* TRANSLATION_REQUESTS = "/config/kefir/translation_requests.txt";
// what the user was told already, one line a translation: "<game, decimal> <translation id>"
inline constexpr const char* TRANSLATION_TOLD = "/config/kefir/translation_told.txt";

struct InstalledGame {
    uint64_t id{};
    std::string version{};
    std::vector<Passport> mods{}; // the passports of the mods of the game
    std::vector<Copies> tabs{};   // the translations the catalogs have for it
};

// an installed translation that has a newer build
struct PendingUpdate {
    uint64_t game{};
    Copies copies;
    Passport passport; // of the new build
    Build build;
    std::string installed; // the version of the game
    std::string was;       // the version of the installed translation
};

inline auto PendingUpdates(const InstalledGame& g) -> std::vector<PendingUpdate> {
    std::vector<PendingUpdate> out;
    for (const auto& copies : g.tabs) {
        if (const auto offer = MakeOffer(copies, g.mods, g.version); offer.mark == Mark::Update) {
            out.push_back({g.id, copies, PassportOf(copies[offer.copy], *offer.build), *offer.build, g.version, offer.mod->version});
        }
    }
    return out;
}

// "Download all": the translation for a game that has none: the first tab that fits, as SortTabs left them.
// `other`: the game gets nothing, because its translations are made for other versions of it.
inline auto PendingInstall(const InstalledGame& g, bool* other = nullptr) -> std::optional<PendingUpdate> {
    // one from elsewhere counts too: two translations of one game switch each other off
    if (std::ranges::any_of(g.mods, [](const auto& m) { return !m.lang.empty(); })) {
        return std::nullopt;
    }
    std::optional<PendingUpdate> out;
    for (const auto& copies : g.tabs) {
        const auto offer = MakeOffer(copies, g.mods, g.version);
        if (offer.mod) {
            return std::nullopt;
        }
        if (!out && offer.mark == Mark::None) {
            out = PendingUpdate{g.id, copies, PassportOf(copies[offer.copy], *offer.build), *offer.build, g.version, {}};
        }
    }
    if (!out && other) {
        *other = !g.tabs.empty();
    }
    return out;
}

struct News {
    std::vector<uint64_t> updated{}; // games with an update that was asked for
    std::vector<uint64_t> added{};   // games with a translation that was not there before
    std::string requests{};          // the requests that still wait
    std::set<std::string> told{};    // all that was told, with the news of now
};

inline auto FindNews(const std::vector<InstalledGame>& games, std::string_view requests, std::set<std::string> told) -> News {
    News out;
    out.told = std::move(told);
    const auto key = [](uint64_t game, const std::string& id) { return std::to_string(game) + " " + id; };
    const auto remember = [&out, &key](uint64_t game, const Copies& copies) {
        for (const auto& c : copies) {
            out.told.insert(key(game, c.passport.id));
        }
    };

    size_t pos{};
    while (pos < requests.size()) {
        auto end = requests.find('\n', pos);
        end = end == requests.npos ? requests.size() : end;
        const auto line = requests.substr(pos, end - pos);
        pos = end + 1;
        const auto first = line.find(' ');
        const auto second = first == line.npos ? line.npos : line.find(' ', first + 1);
        if (second == line.npos) {
            continue; // not a line of ours
        }
        const auto game = std::strtoull(std::string{line.substr(0, first)}.c_str(), nullptr, 16);
        const auto id = line.substr(first + 1, second - first - 1);
        const auto version = line.substr(second + 1);
        bool done{};
        for (const auto& g : games) {
            if (g.id != game) {
                continue;
            }
            for (const auto& copies : g.tabs) {
                // answered when the translation is no longer behind the game version the request was made for
                if (Has(copies, id) && !IsBehind(copies, version)) {
                    if (std::ranges::find(out.updated, game) == out.updated.end()) {
                        out.updated.push_back(game);
                    }
                    remember(game, copies); // not "a new translation" too
                    done = true;
                    break;
                }
            }
        }
        if (!done) {
            out.requests += std::string{line} + "\n";
        }
    }

    for (const auto& g : games) {
        bool news{};
        for (const auto& copies : g.tabs) {
            // a copy may name the other one: the catalog that was told may not answer today
            const auto known = [&](const auto& c) {
                return out.told.contains(key(g.id, c.passport.id)) ||
                    std::ranges::any_of(c.same_as, [&](const auto& id) { return out.told.contains(key(g.id, id)); });
            };
            if (std::ranges::any_of(copies, known)) { // one site more is not a new translation
                remember(g.id, copies); // also the id of the new site: it may be the only one that answers next time
                continue;
            }
            const auto offer = MakeOffer(copies, g.mods, g.version);
            if (!offer.mod && offer.mark == Mark::OtherVersion) {
                continue; // not for this game version: told when one fits
            }
            remember(g.id, copies); // an installed one too: it is not new after the user removes it
            news |= !offer.mod;
        }
        if (news) {
            out.added.push_back(g.id);
        }
    }
    return out;
}

} // namespace sphaira::mods
