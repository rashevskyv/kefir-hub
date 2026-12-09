#include "app_idle_saver.hpp"
#include "app.hpp"
#include "ui/screensaver.hpp"
#include "ui/screensaver_timeout.hpp"

namespace sphaira::idle_saver {
namespace {

// main thread only
ui::Screensaver g_saver;
ui::InactivityTracker g_tracker;
TimeStamp g_clock; // seconds since start, for the tracker
TimeStamp g_last_input; // restarted by any press, stick move or touch

} // namespace

auto SecondsSinceInput() -> double {
    return g_last_input.GetSecondsD();
}

auto Update(const Controller* controller, const TouchInfo* touch, bool can_start) -> bool {
    ui::TimeoutInput activity{};
    activity.kdown = controller->m_kdown;
    activity.kheld = controller->m_kheld;
    activity.stick_l_x = controller->m_stick_l.x;
    activity.stick_l_y = controller->m_stick_l.y;
    activity.stick_r_x = controller->m_stick_r.x;
    activity.stick_r_y = controller->m_stick_r.y;
    activity.is_touching = touch->is_touching;
    activity.is_clicked = touch->is_clicked;
    if (ui::HasUserActivity(activity)) {
        g_last_input.Update();
    }

    if (g_saver.IsActive()) {
        g_saver.Update(controller, touch);
        // a job or another page took over: give the screen back
        if (!can_start || g_saver.WantsWake(controller, touch)) {
            g_saver.Stop();
            g_saver.FlushPendingBrightness();
        }
        return true; // the waking press must not also reach the widgets
    }

    ui::TimeoutInput input{};
    input.kdown = controller->m_kdown;
    input.kheld = controller->m_kheld;
    input.stick_l_x = controller->m_stick_l.x;
    input.stick_l_y = controller->m_stick_l.y;
    input.stick_r_x = controller->m_stick_r.x;
    input.stick_r_y = controller->m_stick_r.y;
    input.is_touching = touch->is_touching;
    input.is_clicked = touch->is_clicked;

    const auto phase = can_start ? ui::BlankPhase_Installing : ui::BlankPhase_None; // "Installing" = the user's timeout
    if (g_tracker.Update(phase, false, App::GetIdleSaverTimeout(), input, g_clock.GetSecondsD())) {
        g_saver.Start(false, true);
    }
    return false;
}

void Draw(NVGcontext* vg, Theme* theme) {
    if (!g_saver.OwnsScreen()) {
        return;
    }
    ui::SaverInfo info{};
    info.idle_view = true;
    g_saver.Draw(vg, theme, info);
}

} // namespace sphaira::idle_saver
