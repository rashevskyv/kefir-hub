#pragma once

#include "fs.hpp"
#include "ui/nvg_util.hpp"

#include <string>

namespace sphaira::ui { class Sidebar; }
namespace sphaira::ui::menu::filebrowser { struct FsEntry; }

// The own icon of a folder, chosen by the user: folders in the file manager, systems and folders of games in Emulators.
// See folder_icon_index.hpp. Main thread only.
namespace sphaira::ui::folder_icon {

// The key of a folder. Empty: it cannot have an own icon (the root, inside an archive, the Album).
auto KeyOf(const menu::filebrowser::FsEntry& source, const fs::FsPath& path) -> std::string;
auto SdKey(const std::string& path) -> std::string;
auto PlatformKey(const std::string& console) -> std::string; // the system itself, whatever emulator runs its games

auto Any() -> bool; // someone has one: else a list needs no keys
auto Has(const std::string& key) -> bool;
constexpr int COMES = -1;
auto Get(const std::string& key) -> int; // the texture; 0: no own icon; COMES: there is one, it is read in a later frame

void Moved(const std::string& from, const std::string& to); // a rename or a move: the folders below come along
void Deleted(const std::string& key);

// "Change icon" and, when there is one, "Remove icon". name: to look for on SteamGridDB
void AddOptions(Sidebar* options, const std::string& key, const std::string& name);

// a square picture in the middle of dest with the small sign of a folder. row: a list row, the sign stands over the corner
void Draw(NVGcontext* vg, const Theme* theme, const Vec4& dest, int image, bool row);

} // namespace sphaira::ui::folder_icon
