// The save-type badges of a save tile and of its list row, as the capsules of the games.

#include "ui/menus/save/save_badges.hpp"
#include "ui/badge_capsule.hpp"
#include "ui/menus/save_list_info.hpp"
#include "ui/menus/grid_menu_base.hpp"

#include <algorithm>
#include <cstring>

namespace sphaira::ui::menu::save {
namespace {

// a game from a file has no save types: its badge tells it from the installed game with the same picture
auto CollectLabels(const Entry& entry, std::array<const char*, kMaxSaveBadges>& labels) -> size_t {
    if (entry.file_game) {
        labels[0] = "File";
        return 1;
    }
    return CollectSaveBadgeLabels(entry.save_types_mask, labels);
}

auto SaveBadgeInk(const char* label) -> gfx::CapsuleInk {
    const auto rgb = [](int r, int g, int b) { return nvgRGB(r, g, b); };
    if (!std::strcmp(label, "File")) {
        return {rgb(24, 92, 52), rgb(94, 232, 146), rgb(230, 255, 240)};
    }
    if (!std::strcmp(label, "Acc")) {
        return {rgb(46, 60, 152), rgb(163, 180, 255), rgb(238, 241, 255)};
    }
    if (!std::strcmp(label, "Device")) {
        return {rgb(8, 92, 106), rgb(62, 230, 255), rgb(228, 253, 255)};
    }
    if (!std::strcmp(label, "BCAT")) {
        return {rgb(96, 44, 144), rgb(216, 166, 255), rgb(248, 239, 255)};
    }
    if (!std::strcmp(label, "Cache")) {
        return {rgb(142, 72, 10), rgb(255, 174, 87), rgb(255, 243, 226)};
    }
    if (!std::strcmp(label, "Temp")) {
        return {rgb(74, 82, 108), rgb(196, 208, 238), rgb(242, 244, 251)};
    }
    if (!std::strcmp(label, "Sys")) {
        return {rgb(146, 34, 40), rgb(255, 144, 144), rgb(255, 236, 236)};
    }
    if (!std::strcmp(label, "SysBCAT")) {
        return {rgb(120, 32, 84), rgb(255, 140, 200), rgb(255, 232, 244)};
    }
    return {rgb(70, 70, 74), rgb(150, 150, 155), rgb(205, 205, 210)};
}

constexpr float LIST_BADGE_GAP = 4.f;

// the widths of the capsules of a row; returns the width of the whole line
auto ListBadgeWidths(NVGcontext* vg, const std::array<const char*, kMaxSaveBadges>& labels, size_t count,
    float (&widths)[kMaxSaveBadges]) -> float
{
    float total = 0.f;
    for (size_t i = 0; i < count; i++) {
        widths[i] = gfx::capsuleTextWidth(vg, gfx::listCapsuleFont(), labels[i]) + gfx::CAPSULE_DOT_W;
        total += widths[i] + (i ? LIST_BADGE_GAP : 0.f);
    }
    return total;
}

} // namespace

void DrawSaveBadges(NVGcontext* vg, Theme*, const Vec4& image, const Entry& entry) {
    std::array<const char*, kMaxSaveBadges> labels{};
    const auto count = CollectLabels(entry, labels);
    if (!count) {
        return;
    }

    const auto [h, font, margin, gap, compact] = gfx::coverCapsules(image.w, image.h, count);
    float y = image.y + margin;
    for (size_t i = 0; i < count; i++) {
        const float width = std::min(gfx::capsuleTextWidth(vg, font, labels[i]) + (compact ? 8.f : gfx::CAPSULE_DOT_W),
            image.w - margin * 2.f);
        gfx::drawCapsule(vg, image.x + margin, y, width, h, font, SaveBadgeInk(labels[i]), labels[i], !compact);
        y += h + gap;
    }
}

auto MeasureSaveListBadges(NVGcontext* vg, const Entry& entry) -> float {
    std::array<const char*, kMaxSaveBadges> labels{};
    const auto count = CollectLabels(entry, labels);
    float widths[kMaxSaveBadges]{};
    return ListBadgeWidths(vg, labels, count, widths);
}

void DrawSaveListBadges(NVGcontext* vg, const Vec4& row, const Entry& entry, bool has_size) {
    std::array<const char*, kMaxSaveBadges> labels{};
    const auto count = CollectLabels(entry, labels);
    if (!count) {
        return;
    }
    float widths[kMaxSaveBadges]{};
    const float total = ListBadgeWidths(vg, labels, count, widths);

    float x_right = row.x + row.w - 15.f;
    if (has_size) {
        float bounds[4]{};
        gfx::fontSize(vg, 18.f);
        gfx::textBounds(vg, 0, 0, bounds, grid::LIST_INFO_VALUE_SAMPLE);
        x_right -= (bounds[2] - bounds[0]) + grid::LIST_INFO_COL_GAP;
    }

    const float h = gfx::listCapsuleHeight();
    const float y = row.y + (row.h - h) / 2.f;
    float x = x_right - total;
    for (size_t i = 0; i < count; i++) {
        gfx::drawCapsule(vg, x, y, widths[i], h, gfx::listCapsuleFont(), SaveBadgeInk(labels[i]), labels[i], true);
        x += widths[i] + LIST_BADGE_GAP;
    }
}

} // namespace sphaira::ui::menu::save
