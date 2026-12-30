#pragma once

#include "fs.hpp"
#include "media_picture.hpp"
#include "ui/nvg_util.hpp"

#include <string>
#include <utility>
#include <vector>

namespace sphaira::ui::file_icon {

constexpr int kMaxTiles = 24;

struct Cell {
    fs::FsPath path{};
    std::string ext{};
    int image{}; // 0: not tried, or on its way; -1: there is none
    bool ellipsis{};
};

struct Mosaic {
    std::vector<Cell> cells;
    bool listed{};
};

auto IsImageExt(std::string_view ext) -> bool;
auto TypeIcon(std::string_view ext) -> ThemeEntryID;
// the file can have a picture of its own: an app, a picture, a film, a song
auto HasPicture(std::string_view ext) -> bool;
auto ChooseGrid(int n) -> std::pair<int, int>;

// the colour of an own icon of Kefir Hub: the icon colour of the theme; Onyx gives its folders a light tone of the accent.
auto TypeColour(const Theme* theme, ThemeEntryID id) -> NVGcolor;

void DrawContain(NVGcontext* vg, const Vec4& dest, int image, float rounded = 0.f);
void DrawCover(NVGcontext* vg, const Vec4& dest, int image, float rounded = 0.f); // fills dest, the longer side is cut
void DrawTypeIcon(NVGcontext* vg, const Vec4& dest, std::string_view ext);
void DrawFileThumb(NVGcontext* vg, Theme* theme, const Vec4& dest, int image, std::string_view ext);
// the icon of a file in a list row: its picture, else the icon of its type
void DrawFileRowIcon(NVGcontext* vg, const Vec4& dest, int image, std::string_view ext);
void DrawFolderShape(NVGcontext* vg, Theme* theme, const Vec4& dest);
void DrawMosaic(NVGcontext* vg, Theme* theme, const Vec4& dest, Mosaic& mosaic);

void FreeMosaic(Mosaic& mosaic);
auto ListFolderPreview(fs::Fs* fs, const fs::FsPath& dir) -> Mosaic;
// thumbs: reads the pictures, films and songs on its own thread. null: the source is too slow for films and songs, or has
// no plain files. True: a texture was made in this frame.
auto TryLoadCell(Cell& cell, media::Thumbs* thumbs) -> bool;

} // namespace sphaira::ui::file_icon
