// The player as the chooser of a picture for an icon: no lists, no sound settings, the place of the film is not saved.

#include "ui/menus/video_menu.hpp"

#include <cmath>
#include <utility>

namespace sphaira::ui::menu::video {

void Menu::Pick(Controller* c, TouchInfo* touch, double dt) {
    if (!m_pick_ready && m_engine.Opened()) {
        m_pick_ready = true;
        m_engine.Seek(m_engine.Duration() / 10.0, false); // the first seconds are often black
    }
    if (m_engine.Ended()) {
        m_engine.SetPaused(true);
        if (const auto clock = m_engine.Clock(); clock - m_shown > 1.0) {
            m_engine.Seek(clock - 0.5); // a jump behind the last picture: a little earlier, until there is one
        }
    }
    const auto toggle = [this]() {
        if (m_engine.Ended()) {
            m_engine.Seek(0.0);
        } else if (std::exchange(m_stepped, false) && !m_engine.Seeking()) {
            m_engine.Seek(m_shown);
        }
        m_engine.SetPaused(!m_engine.Paused());
    };

    if (c->GotDown(Button::B)) {
        m_left_with_back = true;
        SetPop();
        return;
    }
    if (c->GotDown(Button::A) && m_shown >= 0) {
        m_engine.SetPaused(true);
        m_pick(m_shown);
        return;
    }
    if (c->GotDown(Button::Y)) {
        toggle();
    }
    Jumps(c, dt);
    if (const int dir = c->GotHeld(Button::R2) - c->GotHeld(Button::L2); m_step.Fire(dir, dt, 0.18)) {
        Step(dir);
    }
    Sticks(c, dt);
    if (touch->is_clicked) {
        const auto hit = HitTest(m_osd, static_cast<float>(touch->cur.x), static_cast<float>(touch->cur.y));
        if (hit.what == Hit::Back) {
            SetPop();
        } else if (hit.what == Hit::Pause) {
            toggle();
        } else if (hit.what == Hit::Seek) {
            m_engine.Seek(hit.fraction * m_engine.Duration(), false);
        }
    }
}

void Menu::Step(int dir) {
    m_engine.SetPaused(true);
    if (m_engine.Seeking()) {
        return; // a new jump would begin the decoding again, and a held button would never show a picture
    }
    if (dir > 0 && m_engine.ShowNext()) {
        m_stepped = true;
        return;
    }
    const auto clock = m_engine.Clock();
    const auto from = std::abs(clock - m_shown) < 1.0 ? m_shown : clock; // behind the last frame the picture is an old one
    // to the middle between two frames: the times in a file are rounded
    m_engine.Seek(from + (dir - 0.5) / m_engine.FrameRate());
}

} // namespace sphaira::ui::menu::video
