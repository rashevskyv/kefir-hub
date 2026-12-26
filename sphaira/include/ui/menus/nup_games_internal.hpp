#pragma once

// Switch 2 NUP tab: the game record and the drawing / info helpers that nup_games.cpp uses.

#include "ui/menus/menu_base.hpp"
#include "ui/scrolling_text.hpp"
#include "nup_preview.hpp"
#include "nup_split_reader.hpp"
#include "mod_loader_store.hpp"

#include <functional>
#include <string>
#include <vector>

namespace fs { struct FsNativeSd; }

namespace sphaira::ui::menu::nup_games {

auto SplitReader(fs::FsNativeSd& sd, const std::string& path, s64 size) -> nup_split::Reader;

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

// the game the Hub runs inside; id 0 when the Hub is not an application
struct Donor {
    u64 id{};
    std::string name;
    std::string memory; // "RM 3072 MiB · SR 512 MiB"
};

// the icon (JPEG) of a Switch 1 dump, from inside it; empty when it cannot be read
auto ReadSwitch1Icon(const std::string& path) -> std::vector<u8>;

// the popup with the launchers that can start the game, and "Details" when `details` is set
void ChooseLauncher(const Game& game, std::function<void()> details);

// the full-screen card of a game, laid out like the installed games' Game Details; A runs `start`
void ShowInfo(const Game& g, const Donor& donor, std::function<void()> start);

} // namespace sphaira::ui::menu::nup_games
