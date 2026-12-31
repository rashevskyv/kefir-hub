#include "ui/file_icon.hpp"

#include "app.hpp"
#include "image.hpp"
#include "nro.hpp"
#include "nup_launch.hpp"
#include "path_util.hpp"

#include <algorithm>
#include <cstring>

namespace sphaira::ui::file_icon {
namespace {

constexpr std::string_view IMAGE_EXT[] = {"png", "jpg", "jpeg", "bmp", "gif"};
constexpr std::string_view AUDIO_EXT[] = {
    "mp3", "ogg", "flac", "wav", "aac", "ac3", "aif", "asf", "bfwav", "bfsar", "bfstm",
};
constexpr std::string_view VIDEO_EXT[] = {
    "mp4", "mkv", "m3u", "m3u8", "hls", "vob", "avi", "dv", "flv", "m2ts",
    "m2v", "mov", "mpeg", "mpg", "mts", "swf", "ts", "wma", "wmv",
};
constexpr std::string_view INSTALL_EXT[] = {"nsp", "xci", "nsz", "xcz"};
constexpr std::string_view ZIP_EXT[] = {"zip", "rar", "r00", "7z", "001", "tar", "gz", "tgz", "xz", "txz", "bz2", "tbz2"};

auto ExtOf(const char* name) -> std::string {
    if (const auto ext = std::strrchr(name, '.')) {
        return ext + 1;
    }
    return {};
}

} // namespace

auto IsImageExt(std::string_view ext) -> bool {
    return path::IsAnyOfIC(ext, IMAGE_EXT);
}

auto HasPicture(std::string_view ext) -> bool {
    return IsImageExt(ext) || path::EqualsIC(ext, "nro") || media::IsVideo(ext) || media::IsMusic(ext);
}

auto TypeIcon(std::string_view ext) -> ThemeEntryID {
    if (path::IsAnyOfIC(ext, IMAGE_EXT)) {
        return ThemeEntryID_ICON_IMAGE;
    }
    if (path::IsAnyOfIC(ext, AUDIO_EXT) || media::IsMusic(ext)) {
        return ThemeEntryID_ICON_AUDIO;
    }
    if (path::IsAnyOfIC(ext, VIDEO_EXT) || media::IsVideo(ext)) {
        return ThemeEntryID_ICON_VIDEO;
    }
    if (path::IsAnyOfIC(ext, INSTALL_EXT) || path::EqualsIC(ext, "nro")) {
        return ThemeEntryID_ICON_NRO;
    }
    if (path::IsAnyOfIC(ext, ZIP_EXT)) {
        return ThemeEntryID_ICON_ZIP;
    }
    return ThemeEntryID_ICON_FILE;
}

auto ChooseGrid(int n) -> std::pair<int, int> {
    if (n <= 0) {
        return {1, 1};
    }
    n = std::min(n, kMaxTiles);
    if (n == 1) {
        return {1, 1};
    }
    if (n == 2) {
        return {2, 1};
    }
    if (n == 4) {
        return {2, 2};
    }
    if (n <= 3) {
        return {n, 1};
    }
    if (n <= 12) {
        return {3, (n + 2) / 3};
    }
    return {6, (n + 5) / 6};
}

namespace {

// the place of the picture around the middle of dest: all of it in sight, or dest full of it
auto Place(NVGcontext* vg, const Vec4& dest, int image, bool fill) -> Vec4 {
    int iw{}, ih{};
    nvgImageSize(vg, image, &iw, &ih);
    if (iw <= 0 || ih <= 0) {
        return dest;
    }
    const float across = dest.w / static_cast<float>(iw), down = dest.h / static_cast<float>(ih);
    const float scale = fill ? std::max(across, down) : std::min(across, down);
    const float dw = static_cast<float>(iw) * scale;
    const float dh = static_cast<float>(ih) * scale;
    return {dest.x + (dest.w - dw) / 2.f, dest.y + (dest.h - dh) / 2.f, dw, dh};
}

// a film or a song that shows its picture keeps a small sign of what it is
void DrawKindMark(NVGcontext* vg, float x, float y, float r, std::string_view ext) {
    const bool film = media::IsVideo(ext);
    if (!film && !media::IsMusic(ext)) {
        return;
    }
    const auto white = nvgRGB(255, 255, 255);
    nvgBeginPath(vg);
    nvgCircle(vg, x, y, r);
    nvgFillColor(vg, nvgRGBA(0, 0, 0, 187));
    nvgFill(vg);
    if (film) {
        gfx::drawTriangle(vg, x - r * 0.32f, y - r * 0.48f, x - r * 0.32f, y + r * 0.48f, x + r * 0.52f, y, white);
        return;
    }
    nvgBeginPath(vg);
    nvgEllipse(vg, x - r * 0.2f, y + r * 0.36f, r * 0.26f, r * 0.2f);
    nvgRect(vg, x - r * 0.06f, y - r * 0.5f, r * 0.13f, r * 0.86f);
    nvgFillColor(vg, white);
    nvgFill(vg);
    nvgBeginPath(vg);
    nvgMoveTo(vg, x, y - r * 0.52f);
    nvgLineTo(vg, x, y - r * 0.24f);
    nvgLineTo(vg, x + r * 0.48f, y + r * 0.02f);
    nvgLineTo(vg, x + r * 0.48f, y - r * 0.26f);
    nvgClosePath(vg);
    nvgFillColor(vg, white);
    nvgFill(vg);
}

} // namespace

void DrawContain(NVGcontext* vg, const Vec4& dest, int image, float rounded) {
    if (image > 0 && dest.w > 0.f && dest.h > 0.f) {
        gfx::drawImage(vg, Place(vg, dest, image, false), image, rounded);
    }
}

void DrawCover(NVGcontext* vg, const Vec4& dest, int image, float rounded) {
    if (image <= 0) {
        return;
    }
    const auto from = Place(vg, dest, image, true);
    nvgBeginPath(vg);
    nvgRoundedRect(vg, dest.x, dest.y, dest.w, dest.h, rounded);
    nvgFillPaint(vg, nvgImagePattern(vg, from.x, from.y, from.w, from.h, 0.f, image, 1.f));
    nvgFill(vg);
}

void DrawTypeIcon(NVGcontext* vg, const Vec4& dest, std::string_view ext) {
    const float pad = std::max(2.f, std::min(dest.w, dest.h) * 0.08f);
    DrawElementContain({dest.x + pad, dest.y + pad, dest.w - pad * 2.f, dest.h - pad * 2.f}, TypeIcon(ext));
}

void DrawFileThumb(NVGcontext* vg, Theme* theme, const Vec4& dest, int image, std::string_view ext) {
    if (!theme->onyx || image > 0) { // in Onyx a type icon stands on the card itself
        gfx::drawRect(vg, dest, theme->GetColour(ThemeEntryID_BACKGROUND), 5.f);
    }
    if (image > 0) {
        const auto picture = Place(vg, dest, image, false);
        gfx::drawImage(vg, picture, image, 4.f);
        DrawKindMark(vg, picture.x + 20.f, picture.y + picture.h - 20.f, 14.f, ext);
    } else {
        DrawTypeIcon(vg, dest, ext);
    }
}

void DrawFileRowIcon(NVGcontext* vg, const Vec4& dest, int image, std::string_view ext) {
    if (image > 0) {
        DrawCover(vg, dest, image, 5.f);
        DrawKindMark(vg, dest.x + dest.w - 9.f, dest.y + dest.h - 9.f, 11.f, ext);
    } else {
        DrawElement(dest, TypeIcon(ext));
    }
}

auto TypeColour(const Theme* theme, ThemeEntryID id) -> NVGcolor {
    if (theme->onyx && id == ThemeEntryID_ICON_FOLDER) {
        return nvgLerpRGBA(theme->GetColour(ThemeEntryID_HIGHLIGHT_1), nvgRGB(255, 255, 255), 0.42f);
    }
    return theme->GetColour(theme->elements[ThemeEntryID_ICON_COLOUR].type == ElementType::Colour ? ThemeEntryID_ICON_COLOUR : ThemeEntryID_TEXT);
}

void DrawFolderShape(NVGcontext* vg, Theme* theme, const Vec4& dest) {
    const float pad = std::min(dest.w, dest.h) * 0.08f;
    DrawElementContain({dest.x + pad, dest.y + pad, dest.w - pad * 2.f, dest.h - pad * 2.f}, ThemeEntryID_ICON_FOLDER);
}

namespace {

// the see-through folder behind the previews, returns the room for them.
auto DrawFolderBack(NVGcontext* vg, const Theme* theme, const Vec4& dest) -> Vec4 {
    const Vec4 b{dest.x + 3.f, dest.y + 3.f, dest.w - 6.f, dest.h - 6.f};
    const float r = std::max(3.f, std::min(b.w, b.h) * 0.08f);
    const float tab_h = b.h * 0.11f, tab_x = b.x + b.w * 0.36f, top = b.y + tab_h;
    const float right = b.x + b.w, bottom = b.y + b.h;
    auto colour = TypeColour(theme, ThemeEntryID_ICON_FOLDER);
    colour.a *= 0.35f;

    nvgBeginPath(vg);
    nvgMoveTo(vg, b.x, b.y + b.h / 2.f);
    nvgArcTo(vg, b.x, b.y, tab_x, b.y, r);
    nvgArcTo(vg, tab_x, b.y, tab_x + tab_h, top, r * 0.7f);
    nvgArcTo(vg, tab_x + tab_h, top, right, top, r * 0.7f);
    nvgArcTo(vg, right, top, right, bottom, r);
    nvgArcTo(vg, right, bottom, b.x, bottom, r);
    nvgArcTo(vg, b.x, bottom, b.x, b.y, r);
    nvgClosePath(vg);
    nvgFillColor(vg, colour);
    nvgFill(vg);

    const float pad = std::max(4.f, r * 0.8f);
    return {b.x + pad, top + pad, b.w - pad * 2.f, b.h - tab_h - pad * 2.f};
}

} // namespace

void DrawMosaic(NVGcontext* vg, Theme* theme, const Vec4& dest, Mosaic& mosaic) {
    const int n = static_cast<int>(mosaic.cells.size());
    if (n > 0 && dest.w > 24.f && dest.h > 24.f) {
        const auto pocket = DrawFolderBack(vg, theme, dest);
        const auto [cols, rows] = ChooseGrid(n);
        const float gap = 2.f;
        const float cell_w = (pocket.w - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);
        const float cell_h = (pocket.h - gap * static_cast<float>(rows - 1)) / static_cast<float>(rows);

        nvgSave(vg);
        nvgIntersectScissor(vg, pocket.x, pocket.y, pocket.w, pocket.h);
        for (int i = 0; i < n && i < cols * rows; i++) {
            const int c = i % cols;
            const int r = i / cols;
            const Vec4 cell{
                pocket.x + static_cast<float>(c) * (cell_w + gap),
                pocket.y + static_cast<float>(r) * (cell_h + gap),
                cell_w, cell_h
            };
            auto& e = mosaic.cells[static_cast<size_t>(i)];
            if (e.ellipsis) {
                gfx::drawText(vg, cell.x + cell.w / 2.f, cell.y + cell.h / 2.f, std::max(10.f, cell.h * 0.45f),
                    theme->GetColour(ThemeEntryID_TEXT_INFO), "…", NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
                continue;
            }
            if (e.image > 0) {
                DrawContain(vg, cell, e.image, 2.f);
            } else {
                DrawTypeIcon(vg, cell, e.ext);
            }
        }
        nvgRestore(vg);
    } else {
        DrawFolderShape(vg, theme, dest);
    }
}

void FreeMosaic(Mosaic& mosaic) {
    auto* vg = App::GetVg();
    for (auto& cell : mosaic.cells) {
        if (cell.image > 0 && vg) {
            nvgDeleteImage(vg, cell.image);
        }
        cell.image = 0;
    }
    mosaic.cells.clear();
    mosaic.listed = false;
}

auto ListFolderPreview(fs::Fs* fs, const fs::FsPath& dir) -> Mosaic {
    Mosaic out;
    out.listed = true;
    if (!fs) {
        return out;
    }
    fs::Dir d;
    if (R_FAILED(fs->OpenDirectory(dir, FsDirOpenMode_ReadFiles | FsDirOpenMode_ReadDirs, &d))) {
        return out;
    }
    std::vector<FsDirectoryEntry> ents;
    if (R_FAILED(d.ReadAll(ents))) {
        return out;
    }

    std::vector<const FsDirectoryEntry*> images;
    std::vector<const FsDirectoryEntry*> others;
    int total_files{};
    for (const auto& e : ents) {
        if (e.type != FsDirEntryType_File || e.name[0] == '.') {
            continue;
        }
        total_files++;
        const auto ext = ExtOf(e.name);
        if (HasPicture(ext) || nup_launch::HasGameIcon(e.name)) {
            images.push_back(&e);
        } else {
            others.push_back(&e);
        }
    }

    std::vector<const FsDirectoryEntry*> ordered;
    ordered.reserve(images.size() + others.size());
    ordered.insert(ordered.end(), images.begin(), images.end());
    ordered.insert(ordered.end(), others.begin(), others.end());

    const bool more = total_files > kMaxTiles;
    const int take = more ? kMaxTiles - 1 : std::min(total_files, kMaxTiles);
    for (int i = 0; i < take && static_cast<size_t>(i) < ordered.size(); i++) {
        Cell cell;
        cell.path = fs::AppendPath(dir, ordered[static_cast<size_t>(i)]->name);
        cell.ext = ExtOf(ordered[static_cast<size_t>(i)]->name);
        out.cells.push_back(std::move(cell));
    }
    if (more) {
        Cell extra;
        extra.ellipsis = true;
        out.cells.push_back(std::move(extra));
    }
    return out;
}

auto TryLoadCell(Cell& cell, media::Thumbs* thumbs) -> bool {
    if (cell.ellipsis || cell.image != 0) {
        return false;
    }
    const auto finish = [&cell](const ImageResult& img) {
        const auto image = img.data.empty() ? 0 : nvgCreateImageRGBA(App::GetVg(), img.w, img.h, 0, img.data.data());
        cell.image = image > 0 ? image : -1;
        return image > 0;
    };
    if (path::EqualsIC(cell.ext, "nro")) {
        const auto icon = nro_get_icon(cell.path);
        return finish(icon.empty() ? ImageResult{} : ImageLoadFromMemory(icon));
    }
    if (!HasPicture(cell.ext) && !nup_launch::HasGameIcon(cell.path.s)) {
        return finish({});
    }
    if (thumbs) {
        ImageResult img{};
        return thumbs->Take(cell.path, img) != media::Thumbs::State::Loading && finish(img);
    }
    if (!IsImageExt(cell.ext)) {
        return finish({});
    }
    const bool jpeg = path::EqualsIC(cell.ext, "jpg") || path::EqualsIC(cell.ext, "jpeg");
    return finish(media::LoadPicture(cell.path, 160, jpeg ? ImageFlag_JPEG : ImageFlag_None));
}

} // namespace sphaira::ui::file_icon
