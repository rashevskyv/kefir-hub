#pragma once

// Merges the files that several mods of a game hold, on the memory card: finds them,
// merges the archives and size tables among them against the game's own file, and writes
// the result to <title folder>/enabled_!merged (mod_merge_plan.hpp). Not on Switch 2.

#include "mod_merge_plan.hpp"
#include "fs.hpp"

#include <switch.h>

#include <string>
#include <vector>

namespace sphaira::ui { struct ProgressBox; }

namespace sphaira::mods::merge {

struct Status {
    Kind kind{};
    Manifest manifest; // On: what was merged
    // Pending: the last merge did not end (cancelled, failed, or Kefir Hub closed in it). It is
    // not started again by itself: a merge that ends Kefir Hub would do so at every visit.
    bool stopped{};
};

// what the title folder says. A merged folder that no longer fits the mods that are on, or the
// game's version, is emptied first (Pending). With fewer than two mods on together the state is
// None and the merged files go; the user's answer stays while the game has a mod (`any_mods`).
auto Refresh(u64 app_id, bool any_mods) -> Status;

// how many files of several mods look like something Run can merge. Writes nothing.
Result Check(ui::ProgressBox* pbox, u64 app_id, u32& out);

// the user agreed: merges and writes enabled_!merged anew (also when nothing could be merged:
// the folder then only keeps the answer). `no_game`: the game's own files could not be read
// (prod.keys), so nothing tells which mod changed what.
Result Run(ui::ProgressBox* pbox, u64 app_id, Manifest& out, bool& no_game);

// the user said no: removes the merged files and keeps that answer.
Result SetOff(u64 app_id);

// the mods of the title folder are about to change: the merged files go (all at once, by one
// rename), the answer stays. Only a folder Kefir Hub made (it has the manifest) is touched.
// Fails while the game holds a file, and then nothing has changed.
Result Invalidate(fs::Fs& fs, const fs::FsPath& title_folder);

// enabled_!merged or disabled_!merged of the title folder is one Kefir Hub made.
auto IsOurs(fs::Fs& fs, const fs::FsPath& title_folder, bool enabled) -> bool;

} // namespace sphaira::mods::merge
