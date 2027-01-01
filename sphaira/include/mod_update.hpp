#pragma once

#include "mod_translation.hpp"
#include "ui/progress_box.hpp"

#include <switch.h>

#include <map>
#include <set>
#include <string>
#include <vector>

namespace sphaira::mods {

// The catalog of translations (docs/dev/TRANSLATION-REPACK-META.md). Translations without a usable archive are left out.
using Catalog = std::map<u64, std::vector<CatalogTranslation>>;
inline constexpr const char* CATALOG_URL = "https://files.swuk.com.ua/catalog/index.json";

Result ReadCatalog(ui::ProgressBox* pbox, const std::string& url, Catalog& out);

// what a translation is, its version for this game and what its install replaces; then downloads and installs it.
// `installed`: the version of the game.
void OfferTranslation(u64 game, const CatalogTranslation& translation, const std::string& installed);

// "Check for a new version" of a translation the game has: looks it up in the catalog its passport names.
void CheckForUpdate(u64 game, const Passport& passport);

// The translations with a newer build, as the last look at the catalog found them: content_sha256 of the installed
// ones. An update changes that, so a mark goes away by itself. Main thread only.
void RememberUpdates(const std::set<std::string>& found);
auto HasUpdate(const Passport& passport) -> bool;

} // namespace sphaira::mods
