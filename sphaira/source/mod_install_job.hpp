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
    std::optional<LoaderMod> loader; // Switch 2: the game loader chosen instead of kaiHEN
    // the files do not come from the card: this gets them (Console Transfer). Source entry -> where it goes.
    std::function<Result(ui::ProgressBox*, const std::map<std::string, std::string>&)> fetch;
};
using JobPtr = std::shared_ptr<Job>;

// fills job.variants and job.installed.
Result Scan(ui::ProgressBox* pbox, Job& job);
// writes the chosen variant and turns it into a mod.
Result WriteMod(ui::ProgressBox* pbox, Job& job);
// the mod of that name already in the target; the value says whether it is off.
auto Existing(const Job& job) -> std::optional<bool>;
// copies source entries to their places on the card.
Result CopyFiles(ui::ProgressBox* pbox, fs::FsNativeSd& fs, const Job& job, const std::map<std::string, std::string>& places);
// the installed game, then the name, then the install.
void ChooseGame(JobPtr job);
void AskName(JobPtr job, const std::string& again = {});
#ifdef __SWITCH2__
// the tick list of places (mod_install_targets.cpp); false: the card has no loader, nothing to tick.
auto ChooseTargets(JobPtr job) -> bool;
#endif

} // namespace sphaira::mods
