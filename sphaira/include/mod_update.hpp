#pragma once

#include "mod_translation.hpp"
#include "translation_news.hpp"
#include "ui/progress_box.hpp"

#include <switch.h>

#include <functional>
#include <map>
#include <optional>
#include <set>
#include <stop_token>
#include <string>
#include <vector>

namespace sphaira::mods {

// The catalogs of translations (docs/dev/TRANSLATION-SOURCES.md; the format: TRANSLATION-REPACK-META.md).
inline constexpr const char* EMURADAR_URL = "https://raw.githubusercontent.com/rashevskyv/emuradar-store/main/translations/index.json";
inline constexpr const char* SWUK_URL = "https://files.swuk.com.ua/catalog/index.json";

struct Catalogs {
    std::map<u64, std::vector<CatalogTranslation>> games; // those without a usable archive are left out
    std::string silent; // the sites that do not answer: "EmuRadar, SWUK"
};

// `also`: one more catalog, the one a passport names. Fails only when no catalog can be read.
Result ReadCatalogs(ui::ProgressBox* pbox, Catalogs& out, const std::string& also = {});

// the same without a progress box; `done` runs on the main thread, with what the sites that answered have.
// Not called after `token` is stopped. Lists that are kept call it at once, before this returns.
void ReadCatalogsInBackground(std::stop_token token, std::function<void(const Catalogs&)> done);

// both reads keep the lists of the sites until an install or a transfer (content_changes.hpp): this makes the
// next one ask the sites again at once.
void ForgetCatalogs();

// one job of the install queue, one translation after the other; the end says which were done and which failed.
// `done` runs when the job ends, also after a cancel. `fresh`: the games do not have them yet.
void UpdateTranslations(std::vector<PendingUpdate> list, std::function<void()> done = {}, bool fresh = false);

// one of them, inside a progress box. `note`: what the user has to know about it.
Result UpdateTranslation(ui::ProgressBox* pbox, const PendingUpdate& u, std::string& note);

// the passports of the mods of a game
auto Passports(u64 game) -> std::vector<Passport>;

// the games of the catalogs that are on the console (an archived game is not)
Result InstalledGames(const Catalogs& catalogs, std::vector<u64>& out, std::stop_token stop = {});

// the installed translations of the installed games that have a newer build
auto FindUpdates(const Catalogs& catalogs, std::stop_token stop = {}) -> std::vector<PendingUpdate>;

// What SWUK tells about a game besides its catalog, for the page of a translation.
struct Details {
    struct Link {
        std::string label, url;
    };
    struct Translation {
        std::string about; // which language it takes the place of, notes
        std::vector<Link> links;
        std::map<std::string, std::string> changes; // archive_sha256 of a build -> what is new in it
    };
    std::string text, developer, publisher, released, genres;
    std::vector<std::string> pictures;
    std::map<std::string, Translation> translations; // by id
};
auto ReadDetails(u64 game, std::stop_token token) -> std::optional<Details>;

// downloads a build and installs it as a mod in place of the copy the game has. The user agreed already.
// `passport`: PassportOf(copy, build); `installed`: the version of the game. While another install runs it waits in
// the install queue, and `queued` runs when it ends there.
void InstallTranslation(u64 game, const Copies& copies, const Passport& passport, const Build& build, const std::string& installed,
    std::function<void()> queued = {});

// The translations with a newer build, as the last look at the catalogs found them: content_sha256 of the installed
// ones. An update changes that, so a mark goes away by itself. `keep`: add to those known already. Main thread only.
void RememberUpdates(std::set<std::string> found, bool keep);
auto HasUpdate(const Passport& passport) -> bool;

} // namespace sphaira::mods
