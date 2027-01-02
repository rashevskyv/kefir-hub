#pragma once

// Switch 2, games from files: the game record, the "Games from files" tab and the drawing / info helpers.
// The Games screen (games_menu.cpp) and the Saves screen use them.

#include "ui/menus/menu_base.hpp"
#include "ui/scrolling_text.hpp"
#include "ui/sidebar.hpp"
#include "fs.hpp"
#include "nup_preview.hpp"
#include "nup_saves.hpp"
#include "nup_split_reader.hpp"
#include "mod_loader_store.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui::menu::nup_games {

struct Game {
    std::string path;
    std::string name;
    s64 size{};
    nup_preview::Preview info{};
    nup_preview::Fit fit{nup_preview::Fit::Unknown};
    int image{};
    bool icon_tried{};
    bool update_beside{};               // another NUP of the same game holds an update
    std::vector<sphaira::mods::LoaderMod> mods; // what every loader holds for the game
    u32 parts{1};                       // the file and the later parts of a split dump
    bool switch1{};                     // a Switch 1 NSP / NSZ / XCI (info holds only the title id): NX2 Flow or BreRun's library runs it
    bool selected{};                    // ticked in the list (X / Y)
    u64 dump_id{};                      // Switch 1: the title id of what the file holds (0: unknown)
    bool part{};                        // Switch 1: the file's name says it is no game of its own
    std::vector<std::string> extras;    // Switch 1: the update and DLC files of the game beside its own
};

// a list row is taller than the other lists: a bigger icon and room for the pills
inline constexpr float LIST_ROW_H = 104.f;

struct RowText {
    ScrollingText name;
    ScrollingText path;
};

// one list row; the caller has drawn the background / outline
void DrawListRow(NVGcontext* vg, Theme* theme, const Vec4& v, bool selected, const Game& g, RowText& text);

// pills on a tile's icon: Base / DLC / Update / LayeredFS on top, RM / SR under them
void DrawTilePills(NVGcontext* vg, const Vec4& icon, const Game& g);

// a green or red dot in the icon's corner: does the game fit in the donor's memory
void DrawFitDot(NVGcontext* vg, const Vec4& icon, const Game& g);

// the pills (what the file holds, the fit) of a list row of the usual height, left of the size column.
// Returns their width; `draw` false only measures.
auto ListPills(NVGcontext* vg, const Vec4& row, const Game& g, bool draw) -> float;

// the game the Hub runs inside; id 0 when the Hub is not an application. A game from a file runs in that
// process, so it gets the donor's main.npdm and with it the donor's RM and SR.
struct Donor {
    u64 id{};
    std::string name;
    npdm::Memory limits{};
    std::string memory; // "RM 3072 MiB · SR 512 MiB"
};
auto ReadDonor() -> Donor;

// every game file of the card by name, with its size, parts, mods and fit. Reads the card
auto LoadGames(const Donor& donor) -> std::vector<Game>;

// the icon as an image (0: none). Reads the card: one per frame
auto LoadIcon(NVGcontext* vg, const Game& g) -> int;

// the file of a dump and the later parts of a split one (a NUP: the files of its name that are no NUP)
auto DumpFiles(fs::FsNativeSd& sd, const std::string& path) -> std::vector<std::string>;
// the row of a Switch 1 dump. `part`: its name says it is no game of its own
auto Switch1Row(fs::FsNativeSd& sd, const std::string& path, s64 size, bool part) -> Game;
// update and DLC files go under their game in the same folder
void GroupSwitch1(std::vector<Game>& games);
// a file of the list is not on the card any more: unpacked, moved or deleted
auto ListStale(const std::vector<Game>& games) -> bool;
// the NSZ files of a game, and their unpacking to NSP
auto NszFiles(const Game& game) -> std::vector<std::string>;
void UnpackNsz(std::vector<std::string> files, std::function<void()> changed = {});
// the file actions on the ticked games, for the Options sidebar
void AddFileOptions(Sidebar& options, const std::vector<Game>& rows);
// the title id in a dump's meta, read with the console keys (0: unreadable)
auto ReadDumpId(const std::string& path) -> u64;

// a folder with a save of a game from a file (nup_saves.hpp)
struct SaveFolder {
    nup_saves::Place place;
    u64 bytes{};
    u32 files{};
};
// "NX2 Flow · Slot 2 · LayeredFS · Nick"
auto PlaceLabel(const nup_saves::Place& place) -> std::string;
// `last_run`: the time of the newest launcher log of the game (0: never)
auto SaveFolders(u64 title_id, u64* last_run = nullptr) -> std::vector<SaveFolder>;

// the "Games from files" tab over `games`, which the caller keeps (with the images) longer than the tab.
// `loading`: the caller is still listing them; `games` and `donor` are filled in when it turns false
auto MakeTab(std::vector<Game>& games, const Donor& donor, const bool& loading) -> std::unique_ptr<MenuBase>;
// `tab` from MakeTab: lists the files again after an install or a transfer; true when it did
auto PollTab(MenuBase& tab) -> bool;

// the game's NACP; empty when it cannot be read
auto ReadNacp(const Game& game) -> std::vector<u8>;
// the base game, updates and DLC of a Switch 1 dump, from its own file and those of the same game beside it:
// fills the game's parts, versions and publisher (and the title id, when the file name has none)
void ReadSwitch1Content(Game& game);

// the folders where the launchers on this console will look for the game's save: the one a user has, or the
// one the whole console shares. They may not exist yet.
auto DefaultSaves(const Game& game, bool device) -> std::vector<nup_saves::Place>;

// the popup with the launchers that can start the game, and "Details" when `details` is set
void ChooseLauncher(const Game& game, std::function<void()> details);

// A on a game: NX2 Flow starts it at once; what it needs first is downloaded and prepared. A game NX2 Flow
// cannot read gets the launcher popup instead
void StartGame(const Game& game, std::function<void()> details = {});

// the full-screen card of a game, laid out like the installed games' Game Details; A runs `start`.
// `saves`: it opens on the Saves tab
void ShowInfo(const Game& g, const Donor& donor, std::function<void()> start, bool saves = false);

} // namespace sphaira::ui::menu::nup_games
