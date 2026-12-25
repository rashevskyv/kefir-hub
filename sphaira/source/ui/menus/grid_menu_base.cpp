#include "app.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"
#include "i18n.hpp"

#include <string_view>
#include <utility>

namespace sphaira::ui::menu::grid {
namespace {

// callers build the right column as "[flags]  value" (see FormatListInfo in
// the save menu). Split it back apart so each half gets its own column;
// a string with no "]  " is all label if it is bracketed, all value otherwise.
auto SplitListInfo(std::string_view info) -> std::pair<std::string, std::string> {
    if (const auto sep = info.find("]  "); sep != info.npos) {
        return {std::string{info.substr(0, sep + 1)}, std::string{info.substr(sep + 3)}};
    }

    if (info.starts_with('[')) {
        return {std::string{info}, {}};
    }

    return {{}, std::string{info}};
}

// an icon that has just been loaded comes in over the default one (Onyx theme, see gfx::imageFade)
void DrawIcon(NVGcontext* vg, const Vec4& v, int image, float radius) {
    const float fade = gfx::imageFade(image);
    if (!image || fade < 1.f) {
        gfx::drawImage(vg, v, App::GetDefaultImage(), radius);
    }
    if (image) {
        const motion::Fade scope{vg, fade};
        gfx::drawImage(vg, v, image, radius);
    }
}

} // namespace

auto FormatBytes(u64 bytes) -> std::string {
    char out[32];
    if (bytes >= 1024ULL * 1024ULL * 1024ULL) {
        std::snprintf(out, sizeof(out), "%.2f GB", static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0));
    } else if (bytes >= 1024ULL * 1024ULL) {
        std::snprintf(out, sizeof(out), "%.2f MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
    } else if (bytes >= 1024ULL) {
        std::snprintf(out, sizeof(out), "%.2f KB", static_cast<double>(bytes) / 1024.0);
    } else {
        std::snprintf(out, sizeof(out), "%lu B", bytes);
    }
    return out;
}

void Menu::DrawSelectionMark(NVGcontext* vg, Theme* theme, int layout, const Vec4& row, const Vec4& overlay, bool marked, bool any_marked) {
    // a list row is marked by DrawEntry (gfx::drawMarkedRow), under its content
    if (!any_marked || layout == LayoutType_List) {
        return;
    }

    // tiles have no gutter, so anchor the checkbox inside the icon/tile overlay.
    // selected tiles get a subtle translucent overlay to reinforce the selection
    // without obscuring the artwork.
    if (marked) {
        auto tint = theme->GetColour(ThemeEntryID_FOCUS);
        tint.a *= 0.25f;
        gfx::drawRect(vg, overlay, tint, 5.f);
    }

    constexpr float tile_checkbox_size = 28.f;
    constexpr float inset = 8.f;
    gfx::drawCheckbox(vg, theme, overlay.x + inset, overlay.y + inset, tile_checkbox_size, marked);
}

auto Menu::GetListTextClipWidth(NVGcontext* vg, const Vec4& v, float text_x, const char* version, float extra_right) -> float {
    float right_w = extra_right;
    if (version && *version) {
        const auto [label, value] = SplitListInfo(version);
        float bounds[4]{};

        gfx::fontSize(vg, 18.f);
        // the column is as wide as the widest size string, measured rather
        // than guessed so a theme with a wider font doesn't clip it.
        gfx::textBounds(vg, 0, 0, bounds, LIST_INFO_VALUE_SAMPLE);
        const float value_w = value.empty() && label.empty() ? 0.f : bounds[2] - bounds[0];

        float label_w = 0.f;
        if (!label.empty()) {
            gfx::textBounds(vg, 0, 0, bounds, label.c_str());
            label_w = bounds[2] - bounds[0];
        }

        right_w += value_w + LIST_INFO_COL_GAP + label_w + 20.f;
    } else if (extra_right > 0.f) {
        right_w += 20.f;
    }

    return v.w - text_x + v.x - 15.f - right_w;
}

Vec4 Menu::DrawEntry(NVGcontext* vg, Theme* theme, int layout, const Vec4& v, bool selected, int image, const char* name, const char* author, const char* version, bool marked, float extra_right) {
    return DrawEntry(vg, theme, true, layout, v, selected, image, name, author, version, marked, extra_right);
}

Vec4 Menu::DrawEntryNoImage(NVGcontext* vg, Theme* theme, int layout, const Vec4& v, bool selected, const char* name, const char* author, const char* version, bool marked, float extra_right) {
    return DrawEntry(vg, theme, false, layout, v, selected, 0, name, author, version, marked, extra_right);
}

Vec4 Menu::DrawEntry(NVGcontext* vg, Theme* theme, bool draw_image, int layout, const Vec4& v, bool selected, int image, const char* name, const char* author, const char* version, bool marked, float extra_right) {
    const auto& [x, y, w, h] = v;

    auto text_id = ThemeEntryID_TEXT;
    if (selected) {
        text_id = ThemeEntryID_TEXT_SELECTED;
        if (theme->onyx && layout == LayoutType_Grid) {
            gfx::drawTileShadow(vg, v);
        }
        gfx::drawRectOutline(vg, theme, 4.f, v, 5.f);
    } else if (layout != LayoutType_HbMenu) {
        DrawElement(v, ThemeEntryID_GRID);
    }

    if (layout == LayoutType_HbMenu) {
        // the classic hbmenu card is black and white; Onyx has its own card colours
        const float radius = gfx::cardRadius(theme, 5.f);
        const auto card = theme->onyx ? theme->GetColour(ThemeEntryID_GRID) : nvgRGB(32, 32, 32);
        const auto banner = theme->onyx ? theme->GetColour(ThemeEntryID_SELECTED_BACKGROUND) : nvgRGB(255, 255, 255);
        const auto title = theme->onyx ? theme->GetColour(ThemeEntryID_TEXT) : nvgRGB(32, 32, 32);

        nvgBeginPath(vg);
        nvgRoundedRect(vg, x, y, w, h, radius);
        nvgFillColor(vg, card);
        nvgFill(vg);

        // Draw image (overlapping slightly with top banner to hide its top rounded corners)
        if (draw_image) {
            gfx::drawImage(vg, x, y + 23.f, w, h - 23.f, image ?: App::GetDefaultImage(), radius);
        }

        // Draw top banner on top of the image
        nvgBeginPath(vg);
        nvgRoundedRect(vg, x, y, w, 28.f, radius);
        nvgFillColor(vg, banner);
        nvgFill(vg);
        
        // Flatten the bottom of the top banner
        nvgBeginPath(vg);
        nvgRect(vg, x, y + radius, w, 28.f - radius);
        nvgFillColor(vg, banner);
        nvgFill(vg);

        // Keep the title inside the banner. The focused card scrolls long names;
        // unfocused cards show the beginning of the clipped title.
        if (name && *name) {
            constexpr float title_pad = 6.f;
            m_scroll_name.Draw(vg, selected, x + title_pad, y + 14.f, w - title_pad * 2.f,
                15.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, title, name);
        }

        return v;
    }

    // List layout: small icon + name/author on one row
    if (layout == LayoutType_List) {
        if (marked) {
            gfx::drawMarkedRow(vg, theme, v);
        }

        const float icon_size = theme->onyx ? h - 16.f : 46.f;
        const float icon_x = x + 13.f; // clear of the bar of a marked row
        const float icon_y = y + (h - icon_size) / 2.f;
        if (draw_image) {
            DrawIcon(vg, Vec4{icon_x, icon_y, icon_size, icon_size}, image, theme->onyx ? 8.f : 4.f);
        }
        const float text_x = icon_x + icon_size + 14.f;

        // right column, DBI-style. The caller hands it over as "[flags]  size";
        // the two halves get their own columns so every "[...]" lands on the
        // same x instead of being pushed around by the width of its own size.
        // extra_right is space the caller will paint itself (games list badges)
        // immediately left of that column.
        if (version && *version) {
            const auto info_col = theme->GetColour(ThemeEntryID_TEXT_INFO);
            const auto [label, value] = SplitListInfo(version);
            const float right = x + w - 15.f;
            float bounds[4]{};

            gfx::fontSize(vg, 18.f);
            // the column is as wide as the widest size string, measured rather
            // than guessed so a theme with a wider font doesn't clip it.
            gfx::textBounds(vg, 0, 0, bounds, LIST_INFO_VALUE_SAMPLE);
            const float value_w = value.empty() && label.empty() ? 0.f : bounds[2] - bounds[0];

            if (!value.empty()) {
                gfx::drawText(vg, right, y + h / 2.f, 18.f, info_col, value.c_str(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
            }

            if (!label.empty()) {
                gfx::drawText(vg, right - value_w - LIST_INFO_COL_GAP, y + h / 2.f, 18.f, info_col, label.c_str(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
            }
        }

        const float text_clip_w = GetListTextClipWidth(vg, v, text_x, version, extra_right);
        m_scroll_name.Draw(vg, selected, text_x, y + h / 2.f - 12.f, text_clip_w, 18.f, NVG_ALIGN_LEFT, theme->GetColour(text_id), name);
        m_scroll_author.Draw(vg, selected, text_x, y + h / 2.f + 12.f, text_clip_w, 15.f, NVG_ALIGN_LEFT, theme->GetColour(ThemeEntryID_TEXT_INFO), author);
        return Vec4{icon_x, icon_y, icon_size, icon_size};
    }

    Vec4 image_v = v;

    if (layout == LayoutType_GridDetail && theme->onyx) {
        // the detailed cards of the Onyx Shell library
        image_v = {x + 12.f, y + 12.f, h - 24.f, h - 24.f};
        const float text_x = image_v.x + image_v.w + 16.f;
        const float text_clip_w = x + w - 16.f - text_x;
        const auto info = theme->GetColour(ThemeEntryID_TEXT_INFO);
        constexpr auto LEFT = NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE;
        const float cy = y + h / 2.f;
        m_scroll_name.Draw(vg, selected, text_x, cy - 26.f, text_clip_w, 18.f, LEFT, theme->GetColour(text_id), name, true);
        m_scroll_author.Draw(vg, selected, text_x, cy + 2.f, text_clip_w, 14.f, LEFT, info, author);
        m_scroll_version.Draw(vg, selected, text_x, cy + 28.f, text_clip_w, 15.f, LEFT, info, version);
    } else if (layout == LayoutType_GridDetail) {
        image_v.x += 20;
        image_v.y += 20;
        image_v.w = 115;
        image_v.h = 115;

        const auto text_off = 148;
        const auto text_x = x + text_off;
        const auto text_clip_w = w - 30.f - text_off;
        const float font_size = 18;
        m_scroll_name.Draw(vg, selected, text_x, y + 45, text_clip_w, font_size, NVG_ALIGN_LEFT, theme->GetColour(text_id), name);
        m_scroll_author.Draw(vg, selected, text_x, y + 80, text_clip_w, font_size, NVG_ALIGN_LEFT, theme->GetColour(text_id), author);
        m_scroll_version.Draw(vg, selected, text_x, y + 115, text_clip_w, font_size, NVG_ALIGN_LEFT, theme->GetColour(text_id), version);
    } else if (theme->onyx) {
        gfx::drawTileName(vg, theme, m_scroll_name, v, selected, name);
    } else if (selected) {
        gfx::drawAppLable(vg, theme, m_scroll_name, x, y, w, name);
    }

    if (draw_image) {
        DrawIcon(vg, image_v, image, gfx::cardRadius(theme, 5.f));
    }

    return image_v;
}

void Menu::OnLayoutChange(std::unique_ptr<List>& list, int layout) {
    m_scroll_name.Reset();
    m_scroll_author.Reset();
    m_scroll_version.Reset();

    // Keep list touch and clipping bounds between the persistent header/footer.
    // SELECTION_OUTLINE_PAD expands this to exactly x=30..1250, y=87..646.
    // a tab row (MenuFlag_TabBar) takes the top of the content band: everything moves down by `dy`
    const float dy = HeaderShift();
    const Vec4 content_pos{40, 97 + dy, 1200, 539 - dy};

    switch (layout) {
        case LayoutType_List: {
            const Vec2 pad{0, 2};
            const Vec4 v{75, 110 + dy, 1130, 70};
            list = std::make_unique<List>(1, dy ? 6 : 7, content_pos, v, pad);
        }   break;

        case LayoutType_Grid: {
            const Vec2 pad{10, 10};
            const Vec4 v{93, 186 + dy, 174, 174};
            list = std::make_unique<List>(6, 6*2, content_pos, v, pad);
        }   break;

        case LayoutType_GridDetail: {
            const Vec2 pad{10, 10};
            const Vec4 v{75, 110 + dy, 370, 155};
            list = std::make_unique<List>(3, 3*3, content_pos, v, pad);
        }   break;

        case LayoutType_HbMenu: {
            const Vec2 pad{16, 0};
            const Vec4 v{80, 450, 140, 168};
            list = std::make_unique<List>(1, 7, content_pos, v, pad);
            list->SetLayout(List::Layout::HOME);
        }   break;

        default:
            break;
    }
}

Vec4 Menu::DrawHbMenuHeader(NVGcontext* vg, Theme* theme, int image, const char* name, const char* author, const char* version, const char* description) {
    // Large icon on the left
    const float dy = HeaderShift();
    const Vec4 icon_rect{80.f, 120.f + dy, 200.f, 200.f};
    
    // Draw outline border first (with animation glow)
    gfx::drawRectOutline(vg, theme, 4.f, icon_rect, 10.f);
    
    // Draw image itself
    gfx::drawImage(vg, icon_rect, image ?: App::GetDefaultImage(), 10.f);

    // Text details on the right
    const float text_x = 310.f;

    // Title
    gfx::drawText(vg, text_x, 130.f + dy, 32.f, theme->GetColour(ThemeEntryID_TEXT_SELECTED), name, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);

    // no author at all: `version` is a sentence about the entry, not a version
    if (!author) {
        gfx::drawTextBox(vg, text_x, 185.f + dy, 20.f, 890.f, theme->GetColour(ThemeEntryID_TEXT), version, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, nullptr, 1.3f);
        return icon_rect;
    }

    // Author
    float bounds[4]{};
    nvgSave(vg);
    gfx::fontSize(vg, 20.f);
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
    
    const float author_y = 195.f + dy;
    const std::string author_label = "Author"_i18n + ": ";
    const char* author_prefix = author_label.c_str();
    nvgTextBounds(vg, text_x, author_y, author_prefix, nullptr, bounds);
    float author_val_x = bounds[2] + 10.f;
    
    // Draw Author Label (Bold - 3 passes)
    gfx::drawText(vg, text_x, author_y, 20.f, theme->GetColour(ThemeEntryID_TEXT_INFO), author_prefix, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
    gfx::drawText(vg, text_x + 0.6f, author_y, 20.f, theme->GetColour(ThemeEntryID_TEXT_INFO), author_prefix, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
    gfx::drawText(vg, text_x + 1.2f, author_y, 20.f, theme->GetColour(ThemeEntryID_TEXT_INFO), author_prefix, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
    
    // Draw Author Value (Normal)
    const char* author_str = (author && strlen(author) > 0) ? author : "-";
    gfx::drawText(vg, author_val_x, author_y, 20.f, theme->GetColour(ThemeEntryID_TEXT), author_str, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);

    // Version
    if (version && strlen(version) > 0) {
        const float version_y = 225.f + dy;
        const auto version_label = "Version: "_i18n;
        const char* version_prefix = version_label.c_str();
        nvgTextBounds(vg, text_x, version_y, version_prefix, nullptr, bounds);
        float version_val_x = bounds[2] + 10.f;
        
        // Draw Version Label (Bold - 3 passes)
        gfx::drawText(vg, text_x, version_y, 20.f, theme->GetColour(ThemeEntryID_TEXT_INFO), version_prefix, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
        gfx::drawText(vg, text_x + 0.6f, version_y, 20.f, theme->GetColour(ThemeEntryID_TEXT_INFO), version_prefix, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
        gfx::drawText(vg, text_x + 1.2f, version_y, 20.f, theme->GetColour(ThemeEntryID_TEXT_INFO), version_prefix, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
        
        // Draw Version Value (Normal)
        gfx::drawText(vg, version_val_x, version_y, 20.f, theme->GetColour(ThemeEntryID_TEXT), version, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
    }
    nvgRestore(vg);
    return icon_rect;
}

} // namespace sphaira::ui::menu::grid
