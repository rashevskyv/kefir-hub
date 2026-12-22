// the finger on a list: dragging and the fling after it
#include "ui/list.hpp"
#include "ui/nvg_onyx.hpp"
#include <algorithm>
#include <cmath>

namespace sphaira::ui {
namespace {

// How much of the fling speed survives each 1/60 s, and the speed below which it
// is not worth another frame of work. 0.94 coasts for roughly a second
// after a hard flick, which is about what a phone does.
constexpr float FLING_FRICTION = 0.94f;
constexpr float FLING_STOP = 0.4f;
// weight of the newest 1/60 s in the smoothed speed. A single frame of finger
// jitter should not decide where a flick lands.
constexpr float FLING_SMOOTHING = 0.35f;

// the length of the last frame in 1/60 s: a fling runs as far at 30 fps as at 60
auto Frames() -> float {
    return std::max(0.25f, motion::FrameDelta() * 60.f);
}

} // namespace

// Coasts the view after the finger leaves. Called every frame, before input, so
// a fresh touch cancels whatever is still moving.
void List::StepFling(TouchInfo* touch, s64 count, bool horizontal) {
    if (!touch) {
        return;
    }

    // putting a finger down catches a list that is still coasting, whether the
    // touch turns out to be a drag or a tap.
    if (touch->is_touching && !m_was_touching) {
        m_fling = 0.f;
        m_y_prog_prev = 0.f;
    }
    m_was_touching = touch->is_touching;

    if (touch->is_touching) {
        return;
    }

    if (std::abs(m_fling) < FLING_STOP) {
        m_fling = 0.f;
        return;
    }

    const auto frames = Frames();
    const auto next = m_yoff + m_fling * frames;
    m_yoff = horizontal ? ClampX(next, count) : ClampY(next, count);

    // hit an end: stop dead rather than grinding against the clamp.
    if (m_yoff != next) {
        m_fling = 0.f;
        return;
    }

    m_fling *= std::pow(FLING_FRICTION, frames);
}

auto List::OnTouchScroll(TouchInfo* touch, s64 count, bool horizontal) -> bool {
    if (!touch) {
        return false;
    }

    if (touch->is_scroll && touch->in_range(GetPos())) {
        const auto prog = horizontal
            ? (float)touch->initial.x - (float)touch->cur.x
            : (float)touch->initial.y - (float)touch->cur.y;

        // speed over the last frames of the drag, smoothed - one frame of
        // finger jitter should not decide where the flick ends up.
        const auto frames = Frames();
        m_fling += ((prog - m_y_prog_prev) / frames - m_fling) * (1.f - std::pow(1.f - FLING_SMOOTHING, frames));
        m_y_prog_prev = prog;
        m_y_prog = prog;
        return true;
    }

    if (touch->is_end) {
        // the drag folds into the offset while its trailing speed stays in
        // m_fling, so letting go mid-swipe coasts instead of stopping dead.
        m_yoff = horizontal ? ClampX(m_yoff + m_y_prog, count) : ClampY(m_yoff + m_y_prog, count);
        m_y_prog = 0;
        m_y_prog_prev = 0;
        return true;
    }

    return false;
}

} // namespace sphaira::ui
