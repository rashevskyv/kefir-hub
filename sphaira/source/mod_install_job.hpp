#pragma once

// The steps of one mod install (mod_install.cpp), shared with the mods that come inside a package (pack_extras.cpp).

#include "folder_sync.hpp"
#include "fs.hpp"
#include "mod_install_plan.hpp"
#include "mod_loader_store.hpp"
#include "ui/progress_box.hpp"

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace sphaira::mods {

struct Job {
    fs::FsPath source;
    bool archive{};
    std::string inner; // the folder inside the archive to install from

    std::vector<Variant> variants;
    std::vector<u64> installed;
    std::vector<std::string> sync_files; // the folder sync entries the source brings (config/kefir/folder_sync.d)
    Variant variant;
    u64 game{};
    std::string name;
    bool replace{};
    bool update{};   // same name: the files go into the folders the mod already has; nothing is deleted
    bool keep_off{}; // the mod being replaced or updated was off: so is the result
    bool left_off{}; // installed, but it could not be switched on
    bool switched_off{}; // an update turned the mod off to write into it: when it fails, the mod stays off

    size_t files{}, cheats{}, skipped{};
    double wall_seconds{};
    ui::ProgressBox::Stats stats{};
    std::vector<std::string> turned_off;
    std::string note; // one more line for the summary
    std::optional<LoaderMod> loader; // Switch 2: the game loader chosen instead of kaiHEN
    // the files do not come from the card: this gets them (Console Transfer). Source entry -> where it goes.
    std::function<Result(ui::ProgressBox*, const std::map<std::string, std::string>&)> fetch;
    std::string passport_file; // translation.json to put into the mod: an archive of a catalog may have none
    // the source is not on the card yet: this downloads it to `source` and picks the variant. Deleted after the install.
    std::function<Result(ui::ProgressBox*, Job&)> prepare;
};
using JobPtr = std::shared_ptr<Job>;

// fills job.variants and job.installed.
Result Scan(ui::ProgressBox* pbox, Job& job);
// writes the chosen variant and turns it into a mod.
Result WriteMod(ui::ProgressBox* pbox, Job& job);
// switches an installed mod on: other translations off, the language it replaces forced.
Result SwitchOn(Job& job);
// the mod of that name already in the target; the value says whether it is off.
auto Existing(const Job& job) -> std::optional<bool>;
// the names of the mods in the game: a new name is chosen next to them.
auto TakenNames(u64 game) -> std::vector<std::string>;
// copies source entries to their places on the card.
Result CopyFiles(ui::ProgressBox* pbox, fs::FsNativeSd& fs, const Job& job, const std::map<std::string, std::string>& places);
// the installed game, then the name, then the install.
void ChooseGame(JobPtr job);
void AskName(JobPtr job, const std::string& again = {});
void Install(JobPtr job);

// ---- translations (mod_install_translation.cpp) ----
// fills the passports of job.variants. One that cannot be read: a mod like any other.
Result ReadPassports(ui::ProgressBox* pbox, Job& job);
// the same translation in the game, maybe in another version and under another name.
auto FindTranslation(u64 game, const Passport& passport) -> std::optional<Mod>;
// the same, from any of its sites
auto FindTranslation(u64 game, const Copies& copies) -> std::optional<Mod>;
// the name of the mod and what it replaces: the new version goes in place of `old`, which gives its name and stays off
// when it was off. An unnamed mod gets a name first: this changes the card, so call it after the user agreed.
Result SetPlace(Job& job, const std::optional<Mod>& old, const Passport& passport);
// the version the game shows, with its update; empty: it cannot be read.
auto InstalledVersion(u64 game) -> std::string;
// "Made for game version...", the installed one, and a warning when they differ. Every line ends in "\n".
struct VersionText {
    std::string text;
    bool warning{};
};
auto DescribeVersion(const std::string& made_for, const std::string& installed) -> VersionText;
// "Ukrainian v1.0.0" and the name of the game under it.
auto TranslationTitle(u64 game, const Passport& passport) -> std::string;
// the other translations that its install switches off; the language it forces, when that is not forced already.
auto TurnsOff(u64 game, const Passport& passport, const std::optional<Mod>& old) -> std::vector<std::string>;
auto ForcesLanguage(u64 game, const Passport& passport, const std::optional<Mod>& old) -> std::string;
// the versions, what the install replaces and turns off, the language it forces.
auto DescribeInstall(u64 game, const Passport& passport, const std::optional<Mod>& old, const std::string& installed,
    bool changes_program) -> VersionText;
// one question instead of the name: what it is, whether it fits the game, what it replaces.
void AskTranslation(JobPtr job);
#ifdef __SWITCH2__
// the tick list of places (mod_install_targets.cpp); false: the card has no loader, nothing to tick.
auto ChooseTargets(JobPtr job) -> bool;
#endif

} // namespace sphaira::mods
