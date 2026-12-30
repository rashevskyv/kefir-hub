#pragma once

#include "ui/menus/menu_base.hpp"
#include "ui/scrolling_text.hpp"
#include "ui/list.hpp"
#include "option.hpp"
#include <string>
#include <memory>

namespace sphaira::ui::menu::grid {

enum LayoutType {
    LayoutType_List,
    LayoutType_Grid,
    LayoutType_GridDetail,
};

// a config written before the HB Menu layout (value 3) was removed: that value has no list to build
inline void FixStoredLayout(option::OptionLong& layout) {
    if (layout.Get() > LayoutType_GridDetail) {
        layout.Set(LayoutType_GridDetail);
    }
}

// "1.38 GB" / "294 KB", for the right-hand column of a list row.
auto FormatBytes(u64 bytes) -> std::string;

// gap between the flags/badges column and the size column. the sample is the
// widest string FormatBytes produces, so every row's size sits on the same x.
inline constexpr float LIST_INFO_COL_GAP = 10.f;
inline constexpr const char* LIST_INFO_VALUE_SAMPLE = "1023.99 MB";

// DrawEntry: the icon is on its way, a plain tile holds its place. 0: the entry has none, the default image
inline constexpr int IMAGE_LOADING = -1;

struct Menu : MenuBase {
    using MenuBase::MenuBase;

protected:
    // room: how much lower the list starts, for a text above it
    void OnLayoutChange(std::unique_ptr<List>& list, int layout, float room = 0.f);
    // how far the layouts move down under a tab row (MenuFlag_TabBar)
    auto HeaderShift() const -> float {
        return HasTabBar() ? tab_bar::BOTTOM - 92.f : 0.f;
    }
    // `marked` is multi-select, not the cursor: a list row draws it as a tinted
    // band, which has to happen here because this is what fills the row.
    Vec4 DrawEntry(NVGcontext* vg, Theme* theme, int layout, const Vec4& v, bool selected, int image, const char* name, const char* author, const char* version, bool marked = false, float extra_right = 0.f);
    // same as above but doesn't draw image and returns image dimension.
    Vec4 DrawEntryNoImage(NVGcontext* vg, Theme* theme, int layout, const Vec4& v, bool selected, const char* name, const char* author, const char* version, bool marked = false, float extra_right = 0.f);
    // returns the rect of the big icon
    // multi-select mark for one entry. `row` is the whole entry rect, `overlay`
    // the part a tile layout anchors the checkbox to (usually its icon).
    void DrawSelectionMark(NVGcontext* vg, Theme* theme, int layout, const Vec4& row, const Vec4& overlay, bool marked, bool any_marked);
    static auto GetListTextClipWidth(NVGcontext* vg, const Vec4& v, float text_x, const char* version, float extra_right = 0.f) -> float;

private:
    Vec4 DrawEntry(NVGcontext* vg, Theme* theme, bool draw_image, int layout, const Vec4& v, bool selected, int image, const char* name, const char* author, const char* version, bool marked, float extra_right);

private:
    ScrollingText m_scroll_name{};
    ScrollingText m_scroll_author{};
    ScrollingText m_scroll_version{};
};

} // namespace sphaira::ui::menu::grid
