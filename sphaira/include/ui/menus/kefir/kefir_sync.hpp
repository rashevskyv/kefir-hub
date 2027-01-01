#pragma once

// Folder sync of the Updater's Apps tab: the GitHub folders the user added, checked and copied to the card.
// The pure part is folder_sync.hpp; this is the card, the network and the keyboard.

#include "folder_sync.hpp"
#include "fs.hpp"

#include <functional>
#include <string>
#include <vector>

namespace sphaira::ui {
struct ProgressBox;
}

namespace sphaira::ui::menu::kefir {

auto SyncLoad() -> std::vector<folder_sync::Entry>;               // the list file; a broken entry is skipped
auto SyncRead(const std::string& path) -> std::vector<folder_sync::Entry>; // any file of entries, checked the same way
auto SyncAdd(const std::vector<folder_sync::Entry>& added) -> bool; // into the list; false: it could not be saved
void SyncImport();                                                // takes the files mods left in DROP_DIR
auto SyncInstalledCommit(const folder_sync::Entry& e) -> std::string; // the commit of the last full sync; empty: never, or the last one stopped
auto SyncCachePath(size_t index) -> std::string;                  // where the check of entry `index` is saved
auto SyncLatestCommit(const std::string& cache_path) -> std::string; // from that file; empty: no answer
auto SyncRun(ProgressBox* pbox, const folder_sync::Entry& e, const std::string& commit) -> Result; // copy what changed

void SyncAdd(const std::function<void()>& done);    // asks for a link and a folder, saves, calls done
void SyncRename(const folder_sync::Entry& entry, const std::function<void()>& done); // asks the new name
void SyncEdit(const folder_sync::Entry& entry, const std::function<void()>& done);   // asks: the link or the card folder
void SyncRemove(const folder_sync::Entry& entry, const std::function<void()>& done); // asks to confirm; the files stay

} // namespace sphaira::ui::menu::kefir
