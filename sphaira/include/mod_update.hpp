#pragma once

#include "mod_translation.hpp"
#include "ui/progress_box.hpp"

#include <switch.h>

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
// `passport`: PassportOf(copy, build); `installed`: the version of the game.
void InstallTranslation(u64 game, const Copies& copies, const Passport& passport, const Build& build, const std::string& installed);

// The translations with a newer build, as the last look at the catalogs found them: content_sha256 of the installed
// ones. An update changes that, so a mark goes away by itself. `keep`: add to those known already. Main thread only.
void RememberUpdates(std::set<std::string> found, bool keep);
auto HasUpdate(const Passport& passport) -> bool;

} // namespace sphaira::mods
