#pragma once

// What an NSP / NSZ carries next to its titles (docs/dev/NSP-EXTRAS-DESIGN.md). Two kinds of translation packs:
// kefir_lang.json - the translation is inside the titles, only the game's language is forced;
// kefir_pack.json - the titles are clean and the translation is a mod archive in the package.

#include "forced_language.hpp"
#include "fs.hpp"
#include "pack_manifest.hpp"
#include "ui/install_progress.hpp"
#include "yati/container/base.hpp"

#include <map>
#include <optional>
#include <span>
#include <string>

namespace sphaira::pack_extras {

// One package being installed. yati gives it the entries that are not titles, in any order.
struct Collector {
    ~Collector(); // the copies nobody took over are deleted

    static auto IsExtra(std::string_view name) -> bool;
    // reads the entry, or copies a mod archive to the card. Fails only when the source does or on cancel:
    // a full card must not stop the game's install.
    Result Take(ui::InstallProgress* progress, yati::source::Base* source, const yati::container::CollectionEntry& entry);
    // the titles are in: forces the language and installs the mods, as part of this install. Its thread.
    Result Finish(ui::InstallProgress* progress, std::span<const u64> app_ids);

    std::optional<Manifest> manifest;

private:
    Result CopyMod(ui::InstallProgress* progress, yati::source::Base* source, const yati::container::CollectionEntry& entry);

    std::optional<forced_language::PackInfo> m_language;
    bool m_lost{}; // a mod could not be copied to the card
    std::map<std::string, fs::FsPath> m_files; // name in the package, lower case -> the copy on the card
};

// Once per frame from the App loop: when the installs are over, asks about the mods left off because of a conflict.
void Poll();

// true if a package failed on its mod since the last call. The call clears it.
auto TakeModFailed() -> bool;

// the package on the memory card holds a mod: reads only its header.
auto HasMods(const fs::FsPath& path) -> bool;
// "Install the mod from this package": the titles in it are not touched.
void StartInstall(const fs::FsPath& path);

} // namespace sphaira::pack_extras
