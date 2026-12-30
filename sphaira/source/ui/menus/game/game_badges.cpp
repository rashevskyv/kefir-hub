// The badges of a game: on its cover and in its list row.

#include "ui/menus/game/game_internal.hpp"

#include "openpak_apply.hpp"
#include "openpak_titles.hpp"
#include "ui/badge_capsule.hpp"
#include "ui/menus/game_list_info.hpp"
#include "ui/menus/grid_menu_base.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace sphaira::ui::menu::game {

// the same word as the LayeredFS badge; the colours tell them apart by address and draw it grey.
static constexpr char LAYEREDFS_OFF[] = "LayeredFS";

auto CollectEntryBadgeLabels(const Entry& e, bool include_storage,
    std::array<const char*, kMaxGameBadges>& out) -> std::size_t
{
    auto n = CollectGameBadgeLabels(
        e.sd_size != 0 || e.ModsBytes(), e.nand_size != 0, e.on_gamecard || e.card_title,
        // the card's own base and add-on are the GC badge: Base, Update and DLC are what is installed
        e.installed_flags & title::ContentFlag_Application,
        e.installed_flags & (title::ContentFlag_Patch | title::ContentFlag_DataPatch),
        e.installed_flags & title::ContentFlag_AddOnContent,
        e.layeredfs,
        include_storage, out);
    if (e.mods_off) {
        for (std::size_t i = 0; i < n; i++) {
            if (!std::strcmp(out[i], LAYEREDFS_OFF)) {
                out[i] = LAYEREDFS_OFF;
            }
        }
    }
    if (e.installed && (e.content_flags & title::ContentFlag_Application) && n < kMaxGameBadges) {
        if (const auto badge = openpak::TitleBadge(e.app_id)) {
            out[n++] = badge;
        }
    }
    return n;
}

auto GameBadgeColour(const char* label) -> NVGcolor {
    if (label == openpak::kBadgeLive) {
        return nvgRGBA(0, 150, 90, 255);
    }
    if (label == openpak::kBadgeBeta) {
        return nvgRGBA(170, 120, 0, 255);
    }
    if (label == openpak::kBadgeAlpha) {
        return nvgRGBA(120, 80, 160, 255);
    }
    if (label == LAYEREDFS_OFF) {
        return nvgRGBA(105, 105, 105, 255);
    }
    if (!std::strcmp(label, "SD")) {
        return nvgRGBA(0, 128, 160, 255);
    }
    if (!std::strcmp(label, "NAND")) {
        return nvgRGBA(90, 100, 130, 255);
    }
    if (!std::strcmp(label, "GC")) {
        return nvgRGBA(40, 140, 230, 255);
    }
    if (!std::strcmp(label, "Base")) {
        return nvgRGBA(0, 78, 190, 255);
    }
    if (!std::strcmp(label, "DLC")) {
        return nvgRGBA(112, 35, 175, 255);
    }
    if (!std::strcmp(label, "Update")) {
        return nvgRGBA(190, 76, 0, 255);
    }
    if (!std::strcmp(label, "LayeredFS")) {
        return nvgRGBA(0, 112, 58, 255);
    }
    return nvgRGBA(180, 24, 24, 255);
}

auto GameBadgeInk(const char* label) -> gfx::CapsuleInk {
    const auto rgb = [](int r, int g, int b) { return nvgRGB(r, g, b); };
    if (label == openpak::kBadgeLive) {
        return {rgb(0, 96, 64), rgb(70, 230, 160), rgb(228, 255, 242)};
    }
    if (label == openpak::kBadgeBeta) {
        return {rgb(112, 80, 8), rgb(255, 200, 70), rgb(255, 246, 222)};
    }
    if (label == openpak::kBadgeAlpha) {
        return {rgb(78, 52, 110), rgb(196, 160, 240), rgb(245, 238, 255)};
    }
    if (label == LAYEREDFS_OFF) {
        return {rgb(70, 70, 74), rgb(150, 150, 155), rgb(205, 205, 210)};
    }
    if (!std::strcmp(label, "SD")) {
        return {rgb(8, 92, 106), rgb(62, 230, 255), rgb(228, 253, 255)};
    }
    if (!std::strcmp(label, "NAND")) {
        return {rgb(74, 82, 108), rgb(196, 208, 238), rgb(242, 244, 251)};
    }
    if (!std::strcmp(label, "GC")) {
        return {rgb(20, 88, 156), rgb(102, 194, 255), rgb(230, 244, 255)};
    }
    if (!std::strcmp(label, "Base")) {
        return {rgb(46, 60, 152), rgb(163, 180, 255), rgb(238, 241, 255)};
    }
    if (!std::strcmp(label, "DLC")) {
        return {rgb(96, 44, 144), rgb(216, 166, 255), rgb(248, 239, 255)};
    }
    if (!std::strcmp(label, "Update")) {
        return {rgb(142, 72, 10), rgb(255, 174, 87), rgb(255, 243, 226)};
    }
    if (!std::strcmp(label, "LayeredFS")) {
        return {rgb(24, 92, 52), rgb(94, 232, 146), rgb(230, 255, 240)};
    }
    return {rgb(146, 34, 40), rgb(255, 144, 144), rgb(255, 236, 236)};
}

void DrawGameCardOutline(NVGcontext* vg, const Vec4& v) {
    nvgBeginPath(vg);
    nvgStrokeWidth(vg, 3.f);
    nvgStrokeColor(vg, nvgRGBA(40, 140, 230, 255));
    nvgRoundedRect(vg, v.x, v.y, v.w, v.h, 5.f);
    nvgStroke(vg);
}

namespace {

auto IsMinus(const char* label) -> bool {
    return !std::strcmp(label, "-");
}

} // namespace

void DrawGameBadges(NVGcontext* vg, Theme*, const Vec4& image, const Entry& entry, float foot) {
    std::array<const char*, kMaxGameBadges> labels{};
    const auto count = CollectEntryBadgeLabels(entry, false, labels);
    if (entry.CardMissing()) { // its card is out: a dimmed cover, as the home menu shows it
        gfx::drawRect(vg, image, nvgRGBA(0, 0, 0, 150), 0.f);
    }
    if (!count) {
        return;
    }

    const bool compact = image.w < 80.f;
    const bool small = image.w < 130.f;
    const bool onyx = gfx::isOnyx();
    float h = compact ? 12.f : onyx ? (small ? 17.f : 19.f) : (small ? 15.f : 16.f);
    float font = compact ? 8.f : onyx ? (small ? 11.5f : 12.5f) : (small ? 10.5f : 11.5f);
    const float margin = compact ? 2.f : 5.f;
    const float gap = compact ? 1.f : 3.f;
    // each badge has its own line and the width of its own text; only GC and Base share a line
    const auto pairs = [&labels](size_t i) { // Base follows GC in the list of labels
        return i && !std::strcmp(labels[i], "Base") && !std::strcmp(labels[i - 1], "GC");
    };
    size_t lines = count;
    for (size_t i = 0; i < count; i++) {
        lines -= pairs(i);
    }
    // many badges and the band at the foot: they still fit on the cover
    while (h > 9.f && (h + gap) * lines > image.h - foot - margin * 2.f) {
        h -= 1.f;
        font -= 0.5f;
    }

    float x = image.x + margin;
    float y = image.y + margin - h - gap;
    for (size_t i = 0; i < count; i++) {
        const bool dot = !compact && !IsMinus(labels[i]);
        float width = IsMinus(labels[i]) ? h + 4.f
            : gfx::capsuleTextWidth(vg, font, labels[i]) + (compact ? 8.f : gfx::CAPSULE_DOT_W);
        width = std::min(width, image.w - margin * 2.f);
        if (!pairs(i) || x + width > image.x + image.w - margin) {
            x = image.x + margin;
            y += h + gap;
        }
        gfx::drawCapsule(vg, x, y, width, h, font, GameBadgeInk(labels[i]), labels[i], dot);
        x += width + gap;
    }
}

constexpr float LIST_BADGE_GAP = 4.f;
constexpr float LIST_TITLE_ID_FONT = 12.f;

namespace {

auto ListBadgeFont() -> float {
    return gfx::isOnyx() ? 12.f : 11.f;
}

// the widths of the capsules of a row; returns the width of the whole line
auto ListBadgeWidths(NVGcontext* vg, const std::array<const char*, kMaxGameBadges>& labels, std::size_t count,
    float (&widths)[kMaxGameBadges]) -> float
{
    float total = 0.f;
    for (size_t i = 0; i < count; i++) {
        widths[i] = IsMinus(labels[i]) ? 22.f
            : gfx::capsuleTextWidth(vg, ListBadgeFont(), labels[i]) + gfx::CAPSULE_DOT_W;
        total += widths[i] + (i ? LIST_BADGE_GAP : 0.f);
    }
    return total;
}

} // namespace

auto MeasureListBadges(NVGcontext* vg, const Entry& e) -> float {
    std::array<const char*, kMaxGameBadges> labels{};
    const auto count = CollectEntryBadgeLabels(e, true, labels);
    float widths[kMaxGameBadges]{};
    const float total = ListBadgeWidths(vg, labels, count, widths);

    char title_id[17];
    std::snprintf(title_id, sizeof(title_id), "%016lX", e.app_id);
    float bounds[4]{};
    gfx::fontSize(vg, LIST_TITLE_ID_FONT);
    gfx::textBounds(vg, 0, 0, bounds, title_id);
    return std::max(total, bounds[2] - bounds[0]);
}

void DrawListBadges(NVGcontext* vg, Theme* theme, const Vec4& row, const Entry& e, bool has_size) {
    std::array<const char*, kMaxGameBadges> labels{};
    const auto count = CollectEntryBadgeLabels(e, true, labels);
    float widths[kMaxGameBadges]{};
    const float total = ListBadgeWidths(vg, labels, count, widths);

    float x_right = row.x + row.w - 15.f;
    if (has_size) {
        float bounds[4]{};
        gfx::fontSize(vg, 18.f);
        gfx::textBounds(vg, 0, 0, bounds, grid::LIST_INFO_VALUE_SAMPLE);
        x_right -= (bounds[2] - bounds[0]) + grid::LIST_INFO_COL_GAP;
    }

    // same two lines as the name and the publisher on the left of the row
    char title_id[17];
    std::snprintf(title_id, sizeof(title_id), "%016lX", e.app_id);
    gfx::drawText(vg, x_right, row.y + row.h / 2.f + 12.f, LIST_TITLE_ID_FONT, theme->GetColour(ThemeEntryID_TEXT_INFO), title_id, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);

    const float h = gfx::isOnyx() ? 18.f : 15.f;
    const float y = row.y + row.h / 2.f - 11.f - h / 2.f;
    float x = x_right - total;
    for (size_t i = 0; i < count; i++) {
        gfx::drawCapsule(vg, x, y, widths[i], h, ListBadgeFont(), GameBadgeInk(labels[i]), labels[i], !IsMinus(labels[i]));
        x += widths[i] + LIST_BADGE_GAP;
    }
}

} // namespace sphaira::ui::menu::game
