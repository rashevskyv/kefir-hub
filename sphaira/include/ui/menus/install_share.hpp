#pragma once

#include "ui/menus/menu_base.hpp"
#include "ui/list.hpp"
#include "ui/scrolling_text.hpp"
#include "ui/sidebar.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace sphaira {
struct OwoConfig;
}

namespace sphaira::ui::menu {

// fills the config of the Hub's own HOME icon; false: an error box was shown.
auto MakeHubForwarderConfig(OwoConfig& config) -> bool;

struct ConsoleTransferItem {
    std::string label;
    std::string description;
    std::function<void()> action;
};

// the rows of Console Transfer, and the actions of Install & Share as rows (the L button reuses them)
auto ConsoleTransferItems() -> std::vector<ConsoleTransferItem>;
auto InstallShareItems() -> std::vector<ConsoleTransferItem>;
// MTP on when off, off when on, with a notification
void ToggleMtp();

struct ConsoleTransferMenu final : MenuBase {
    ConsoleTransferMenu();
    ~ConsoleTransferMenu() = default;

    auto GetShortTitle() const -> const char* override { return "Console Transfer"; }
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;
    void OnFocusGained() override;

private:
    void SetIndex(s64 index);
    void OnSelect();

private:
    std::vector<ConsoleTransferItem> m_items;
    s64 m_index{};
    std::unique_ptr<List> m_list;
    ScrollingText m_scroll;
};

// Appends the "Install & Share" group (Web Server, MTP, PC Install over USB)
// to the given sidebar, preceded by a section header. Shared between the
// Tools and Homebrew menus so both can reach the web server / installer from
// their START menu.
void AddInstallShareOptions(Sidebar* sidebar);

// Appends a "Settings" shortcut that opens the Kefir Hub application settings,
// preceded by a section header.
void AddSettingsOption(Sidebar* sidebar);

// Starts the Console Transfer share server for user backups (/config/kefir/account_backups).
void StartConsoleTransferShareUserBackups();

// Starts the Console Transfer share server for profiles & play hours packs (/config/kefir/nand_transfer).
void StartConsoleTransferShareNandBackups();

// what the search for the sending console takes as an offer.
enum class ConsoleShare {
    Anything, // a console with its share server on
    Games,    // one that offers installed games, or files (Receive games takes both)
};

// Finds the sending console on the network (console_finder.cpp), or asks for its address, and invokes
// on_connected with its base URL (e.g. "http://192.168.1.50" or "http://192.168.1.50:8080").
void ConnectConsoleTransfer(std::function<void(const std::string& base_url)> on_connected, ConsoleShare kind = ConsoleShare::Anything);

} // namespace sphaira::ui::menu
