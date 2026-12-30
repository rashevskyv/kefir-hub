#pragma once

#include <string>
#include <vector>

namespace sphaira::ui {
class Sidebar;
} // namespace sphaira::ui

namespace sphaira::bios {

// The emulators of the card on the START panel of the Emulators screen: "BIOS for <emulator>" for each one found, "Get
// RetroArch" / "Get Tico" for the missing ones. The BIOS files come from the retrobios repository one by one
// (romfs:/bios/bios.json lists them); nothing is bundled in the Hub.
void AddEmulatorOptions(ui::Sidebar& options);

// "RetroArch" and "Tico", those that are not on the card
auto NotInstalled() -> std::vector<std::string>;
auto StoreLabel(const std::string& app) -> std::string; // "Get RetroArch"
void OpenInStore(const std::string& app);

} // namespace sphaira::bios
