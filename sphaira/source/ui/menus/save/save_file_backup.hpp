#pragma once

#include "ui/menus/save_menu.hpp"
#include "ui/progress_box.hpp"

namespace sphaira::ui::menu::save {

// Entry::sd_save: the save is a folder on the SD card that a launcher keeps for a game from a file.

// "NX2 Flow · Slot 2 · LayeredFS · Nick"
auto SdSaveLabel(const Entry& e) -> std::string;
// one key per folder: two backups that go to one folder are one target
auto SdSaveKey(const Entry& e) -> std::string;
// puts the archive into that folder: unpacked and checked beside it first, then swapped with the present one.
Result RestoreSdSave(ProgressBox* pbox, const Entry& e, const fs::FsPath& archive, bool* out_mutation_started, bool allow_empty);

} // namespace sphaira::ui::menu::save
