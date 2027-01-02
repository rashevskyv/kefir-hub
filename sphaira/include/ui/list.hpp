#pragma once

#include "ui/object.hpp"
#include "ui/motion.hpp"

#include <span>

namespace sphaira::ui {

struct Widget;

struct List final : Object {
    static constexpr s64 NO_FOCUS = -1;

    using Callback = std::function<void(NVGcontext* vg, Theme* theme, Vec4 v, s64 index)>;
    using TouchCallback = std::function<void(bool touch, s64 index)>;

    // a row on its way to its place: where it is now, how visible and how big
    struct Pose {
        Vec4 v{};
        float alpha{1.f};
        float scale{1.f};
    };
    struct Moving {
        std::function<Pose(s64 index, const Vec4& rest)> pose; // rest: the place of the row when nothing moves
        std::span<const s64> leaving{}; // rows that are still in view, but their place is not
    };

    List(s64 row, s64 page, const Vec4& pos, const Vec4& v, const Vec2& pad = {});

    void OnUpdate(Controller* controller, TouchInfo* touch, s64 index, s64 count, TouchCallback callback, const Widget* widget = nullptr);

    // Touch scrolling only, no buttons and no selection. For a list that is on
    // screen but does not hold the cursor: a finger should scroll the pane it
    // is over without having to move the focus there first.
    void OnUpdateTouchOnly(TouchInfo* touch, s64 count);

    void Draw(NVGcontext* vg, Theme* theme, s64 count, s64 focus_index, Callback callback, const Moving* moving = nullptr) const;

    // Icons before they are needed. Call it after Draw() when the ones on screen are there: load(index) goes over the
    // rows in sight and one page past each edge, nearest first, until it returns true (that was the work of one frame).
    // false: nothing is left to load. While the rows move, the page opens or a transfer runs it only says true.
    auto Preload(s64 count, const std::function<bool(s64 index)>& load) const -> bool;

    // the place of a row, on screen or not
    auto GetRect(s64 index, s64 count) const -> Vec4;

    auto SetScrollBarPos(float x, float y, float h) {
        m_scrollbar.x = x;
        m_scrollbar.y = y;
        m_scrollbar.h = h;
    }

    auto ScrollDown(s64& index, s64 step, s64 count) -> bool;
    auto ScrollUp(s64& index, s64 step, s64 count) -> bool;
    auto ScrollPageDown(s64& index, s64 count) -> bool;
    auto ScrollPageUp(s64& index, s64 count) -> bool;
    auto ScrollToEnd(s64& index, s64 count) -> bool;
    auto ScrollToStart(s64& index, s64 count) -> bool;
    auto ScrollStepList(s64& index, s64 count, bool forward) -> bool;

    // scrolls the view the minimum amount needed for index to be on screen, with one more row past it (list_scroll.hpp).
    // used when the index is moved by the owner rather than by this list (the
    // cursor stepping over a caption row, wrapping around the ends, ...), which
    // would otherwise leave the cursor drawn outside the visible window.
    // A list that is on screen scrolls there, as it does for Down.
    void EnsureVisible(s64 index, s64 count);

    // after the owner moved the list with ScrollDown() and the like outside OnUpdate():
    // what is on screen scrolls from old_yoff to where the list is now
    void ScrollFrom(float old_yoff);

    auto GetYoff() const {
        return m_yoff;
    }

    void SetYoff(float y = 0) {
        if (y != m_yoff) {
            m_shift = 0.f; // the owner put the list somewhere: no scrolling there
        }
        m_on_screen = false;
        m_yoff = y;
    }

    // the rows are new or in a new order: the next EnsureVisible() jumps there, it does not slide
    void NewRows() {
        m_on_screen = false;
    }

    auto GetMaxY() const {
        return m_v.h + m_pad.y;
    }

    auto GetMaxX() const {
        return m_v.w + m_pad.x;
    }

    // rows that are a caption for the rows below them: Onyx draws no card behind them
    void SetCaption(std::function<bool(s64)> is_caption) {
        m_caption = std::move(is_caption);
    }

    auto GetRow() const {
        return m_row;
    }

    auto GetPage() const {
        return m_page;
    }

    auto SetPageJump(bool enable) {
        m_page_jump = enable;
    }

    auto GetPageJump() const {
        return m_page_jump;
    }

    // wrap is on for every list. SetWrap(false) exists for a list that must
    // not, not as the switch each menu has to remember to flip.
    auto SetWrap(bool enable) {
        m_wrap = enable;
    }

    auto GetWrap() const {
        return m_wrap;
    }

    auto SetFastScroll(bool enable) {
        m_fast_scroll = enable;
    }

    auto GetFastScroll() const {
        return m_fast_scroll;
    }

    auto SetSectionGap(s64 after_index, float gap) {
        m_gap_after = after_index;
        m_gap_size = gap;
    }

    auto GetItemY(s64 index) const -> float;

    // moves and widens the rows of a pane that changes its width, without a new list (it would lose its place).
    // Against the laid out place: the Onyx layout finds its lists by their exact size.
    // The view (clip and touch area) takes dx and dw. The rows do too, the tiles of a grid only stay in its middle.
    void SetStretch(float dx, float dw, bool grid = false) {
        m_pos.x += dx - m_dx;
        m_pos.w += dw - m_dw;
        const auto item_dx = grid ? dx / 2.f : dx;
        const auto item_dw = grid ? 0.f : dw;
        m_v.x += item_dx - m_item_dx;
        m_v.w += item_dw - m_item_dw;
        m_dx = dx;
        m_dw = dw;
        m_item_dx = item_dx;
        m_item_dw = item_dw;
    }

private:
    auto Draw(NVGcontext* vg, Theme* theme) -> void override {}
    auto ClampY(float y, s64 count) const -> float;
    auto TopRow() const -> s64;
    auto ScrollPage(s64& index, s64 count, s64 dir) -> bool;

    // EnsureVisible() without the scrolling: for a move that OnUpdate() reports
    void Reveal(s64 index, s64 count);

    void OnUpdateGrid(Controller* controller, TouchInfo* touch, s64 index, s64 count, TouchCallback callback, const Widget* widget);
    // drag/flick. returns true if it consumed the touch.
    auto OnTouchScroll(TouchInfo* touch, s64 count) -> bool;
    void StepFling(TouchInfo* touch, s64 count);
    void DrawGrid(NVGcontext* vg, Theme* theme, s64 count, s64 focus_index, Callback callback) const;

private:
    const s64 m_row;
    const s64 m_page;

    Vec4 m_v{};
    Vec2 m_pad{};

    Vec4 m_scrollbar{};
    float m_dx{}, m_dw{}, m_item_dx{}, m_item_dw{}; // SetStretch()

    // where the owner put the list and where the theme has it, see onyx_layout.hpp
    const Vec4 m_base_pos;
    const Vec4 m_base_v;
    const Vec2 m_base_pad;
    bool m_onyx{};
    bool m_cards{}; // each row is a card, see onyx::IsCardRow
    std::function<bool(s64)> m_caption{};
    void Relayout();

    void StepAnimation() const;
    void DrawScrollbarOnyx(NVGcontext* vg, const Theme* theme, s64 count, float yoff) const;

    // current y offset.
    float m_yoff{};
    // what is on screen minus m_yoff: a jump of the cursor scrolls there instead of flipping the rows. Drawing only,
    // everything that reads the offset sees the place where the list comes to rest.
    mutable float m_shift{};
    mutable bool m_on_screen{}; // drawn since the owner last placed it
    mutable motion::Focus m_focus_anim{};
    mutable motion::Cursor m_cursor_anim{};
    mutable motion::ScrollFade m_bar_fade{};
    // in progress y offset, used when scrolling.
    float m_y_prog{};
    // m_y_prog on the previous frame, and the smoothed speed (pixels per 1/60 s) derived
    // from it. The speed outlives the touch and decays, so a flick keeps
    // running after the finger is up.
    float m_y_prog_prev{};
    float m_fling{};
    bool m_was_touching{};
    bool m_from_touch{}; // the owner is told about a tap now: the rows stay where the finger is

    bool m_page_jump{true};
    bool m_wrap{true};
    bool m_fast_scroll{true};
    s64 m_gap_after{-1};
    float m_gap_size{0.f};
};

} // namespace sphaira::ui
