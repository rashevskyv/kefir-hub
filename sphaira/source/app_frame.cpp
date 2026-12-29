#include "app.hpp"
#include "defines.hpp"
#include "log.hpp"
#include "ui/menus/dbi_menu.hpp"
#include "ui/progress_box.hpp"
#include "ui/install_queue.hpp"
#include "demo/demo_input.hpp"
#include "joycon_mouse.hpp"
#include "app_idle_saver.hpp"
#include "ui/nvg_onyx.hpp"
#include "ui/pages.hpp"
#include "ui/topo_background.hpp"

#include <switch.h>

#include <algorithm>
#include <cmath>
#include <atomic>
#include <memory>

namespace sphaira {

extern App* g_app;
extern std::atomic<int> g_loop_stage; // app_loop.cpp: where the main thread is, for its watchdog

void App::Poll() {
    m_controller.Reset();

    HidTouchScreenState state{};
    hidGetTouchScreenStates(&state, 1);
    joycon_mouse::Update(state);
    m_touch_info.touch_count = state.count;
    m_touch_info.is_clicked = false;
    m_touch_info.is_end = false;
    m_touch_info.is_pinch = false;
    m_touch_info.pinch_delta = 0.f;
    m_touch_info.pinch_scale = 1.f;
    m_touch_info.pinch_x = 0.f;
    m_touch_info.pinch_y = 0.f;

    static float prev_pinch_dist = 0.f;

// todo: replace old touch code with gestures from below
#if 0
    static HidGestureState prev_gestures[17]{};
    HidGestureState gestures[17]{};
    const auto gesture_count = hidGetGestureStates(gestures, std::size(gestures));
    for (int i = (int)gesture_count - 1; i >= 0; i--) {
        bool found = false;
        for (int j = 0; j < gesture_count; j++) {
            if (gestures[i].type == prev_gestures[j].type && gestures[i].sampling_number == prev_gestures[j].sampling_number) {
                found = true;
                break;
            }
        }

        if (found) {
            continue;
        }

        auto gesture = gestures[i];
        if (gesture_count && gesture.type == HidGestureType_Touch) {
            log_write("[TOUCH] got gesture attr: %u direction: %u sampling_number: %zu context_number: %zu\n", gesture.attributes, gesture.direction, gesture.sampling_number, gesture.context_number);
        }
        else if (gesture_count && gesture.type == HidGestureType_Swipe) {
            log_write("[SWIPE] got gesture direction: %u sampling_number: %zu context_number: %zu\n", gesture.direction, gesture.sampling_number, gesture.context_number);
        }
        else if (gesture_count && gesture.type == HidGestureType_Tap) {
            log_write("[TAP] got gesture direction: %u sampling_number: %zu context_number: %zu\n", gesture.direction, gesture.sampling_number, gesture.context_number);
        }
        else if (gesture_count && gesture.type == HidGestureType_Press) {
            log_write("[PRESS] got gesture direction: %u sampling_number: %zu context_number: %zu\n", gesture.direction, gesture.sampling_number, gesture.context_number);
        }
        else if (gesture_count && gesture.type == HidGestureType_Cancel) {
            log_write("[CANCEL] got gesture direction: %u sampling_number: %zu context_number: %zu\n", gesture.direction, gesture.sampling_number, gesture.context_number);
        }
        else if (gesture_count && gesture.type == HidGestureType_Complete) {
            log_write("[COMPLETE] got gesture direction: %u sampling_number: %zu context_number: %zu\n", gesture.direction, gesture.sampling_number, gesture.context_number);
        }
        else if (gesture_count && gesture.type == HidGestureType_Pan) {
            log_write("[PAN] got gesture direction: %u sampling_number: %zu context_number: %zu x: %d y: %d dx: %d dy: %d vx: %.2f vy: %.2f count: %d\n", gesture.direction, gesture.sampling_number, gesture.context_number, gesture.x, gesture.y, gesture.delta_x, gesture.delta_y, gesture.velocity_x, gesture.velocity_y, gesture.point_count);
        }
    }

    memcpy(prev_gestures, gestures, sizeof(gestures));
#endif

    if (state.count >= 2) {
        const float dx = static_cast<float>(static_cast<s32>(state.touches[0].x) - static_cast<s32>(state.touches[1].x));
        const float dy = static_cast<float>(static_cast<s32>(state.touches[0].y) - static_cast<s32>(state.touches[1].y));
        const float current_dist = std::sqrt(dx * dx + dy * dy);

        if (prev_pinch_dist > 0.f && current_dist > 0.f) {
            m_touch_info.pinch_delta = current_dist - prev_pinch_dist;
            m_touch_info.pinch_scale = current_dist / prev_pinch_dist;
            m_touch_info.is_pinch = true;
        }
        prev_pinch_dist = current_dist;
        m_touch_info.pinch_x = static_cast<float>(state.touches[0].x + state.touches[1].x) * 0.5f;
        m_touch_info.pinch_y = static_cast<float>(state.touches[0].y + state.touches[1].y) * 0.5f;
        m_touch_info.is_touching = true;
        m_touch_info.is_tap = false;
        m_touch_info.is_scroll = false;
        m_touch_info.cur = state.touches[0];
    } else {
        prev_pinch_dist = 0.f;
        if (state.count == 1 && !m_touch_info.is_touching) {
            m_touch_info.initial = m_touch_info.cur = state.touches[0];
            m_touch_info.is_touching = true;
            m_touch_info.is_tap = true;
        } else if (state.count == 1 && m_touch_info.is_touching) {
            m_touch_info.cur = state.touches[0];

            if (m_touch_info.is_tap &&
                (std::abs((s32)m_touch_info.initial.x - (s32)m_touch_info.cur.x) > 20 ||
                std::abs((s32)m_touch_info.initial.y - (s32)m_touch_info.cur.y) > 20)) {
                m_touch_info.is_tap = false;
                m_touch_info.is_scroll = true;
            }
        } else if (m_touch_info.is_touching) {
            m_touch_info.is_touching = false;
            m_touch_info.is_scroll = false;
            if (m_touch_info.is_tap) {
                m_touch_info.is_clicked = true;
            } else {
                m_touch_info.is_end = true;
            }
        }
    }

    // todo: better implement this to match hos
    if (!m_touch_info.is_touching && !m_touch_info.is_clicked) {
        padUpdate(&m_pad);
        // while the cursor shows, the mouse joy-con's trigger is the mouse's only.
        const auto claimed = joycon_mouse::ClaimedButtons();
        m_controller.m_kdown = padGetButtonsDown(&m_pad) & ~claimed;
        m_controller.m_kheld = padGetButtons(&m_pad) & ~claimed;
        m_controller.m_kup = padGetButtonsUp(&m_pad) & ~claimed;
        if (DOCS_DEMO || App::GetScriptInput()) {
            demo::PollInput(m_controller.m_kdown, m_controller.m_kheld, m_controller.m_kup);
        }
        m_controller.m_stick_l = padGetStickPos(&m_pad, 0);
        m_controller.m_stick_r = padGetStickPos(&m_pad, 1);
        m_controller.UpdateButtonHeld(static_cast<u64>(Button::ANY_DIRECTION), m_delta_time);
    }
}

void App::Update() {
    std::shared_ptr<ui::menu::dbi::InstallSession> session;
    {
        SCOPED_MUTEX(&m_install_session_mutex);
        session = m_active_install_session;
    }

    const bool has_modal = !m_widgets.empty() && m_widgets.back()->IsModal() && !m_widgets.back()->IsMinimized();
    // the plain Hub with nothing running may start the clock screensaver; while it is on, no widget gets the input.
    const bool hub_idle = m_widgets.size() == 1 && !has_modal && !session && !m_active_transfer_pbox
        && !App::GetProgressActive() && !ui::InstallQueue::Get().IsBusy();
    bool block_background_update = idle_saver::Update(&m_controller, &m_touch_info, hub_idle);
    const bool active_install = session && !session->ShouldExit() && !session->ShouldPop()
        && (!m_active_transfer_pbox || (session->GetState() == ui::menu::dbi::State::Installing && !session->AllPackagesTerminal()));

    if (m_active_transfer_pbox) {
        // An install session is the sole input owner even while minimized; the
        // server box's worker keeps running without calling its input method.
        if (!active_install && !has_modal) {
            if (m_controller.GotDown(Button::R3)) {
                m_active_transfer_pbox->ToggleMinimized();
                App::PlaySoundEffect(SoundEffect_Focus);
                block_background_update = true;
            } else if (!m_active_transfer_pbox->IsMinimized()) {
                if (m_widgets.back()->IsMenu()) {
                    block_background_update = true;
                    m_active_transfer_pbox->Update(&m_controller, &m_touch_info);
                }
            }
        }
        if (!block_background_update || m_active_transfer_pbox->IsMinimized()) {
            m_active_transfer_pbox->StopSaver();
        }

        // its worker thread signals exit once the transfer finishes; reclaim
        // it here rather than in the ProgressBox's own (never-called) Update().
        if (m_active_transfer_pbox->IsWorkerDone()) { // not ShouldExit(): the reset joins the worker on this thread
            m_active_transfer_pbox.reset();
            block_background_update = false;
        }
    }

    if (session && active_install) {
        constexpr float bw = 320.f;
        constexpr float bh = 40.f;
        constexpr float bx = SCREEN_WIDTH - bw - 20.f;
        constexpr float by = 12.f;
        const bool touch_badge = !has_modal && session->IsMinimized() && m_touch_info.is_clicked &&
                                 m_touch_info.in_range(Vec4(bx, by, bw, bh));

        if (!has_modal && (m_controller.GotDown(Button::R3) || touch_badge)) {
            session->ToggleMinimized();
            App::PlaySoundEffect(SoundEffect_Focus);
            session->Update(nullptr, nullptr);
            block_background_update = true;
        } else if (!has_modal && !session->IsMinimized()) {
            block_background_update = true;
            session->Update(&m_controller, &m_touch_info);
        } else {
            session->Update(nullptr, nullptr);
        }
    }

    if (session && (session->ShouldExit() || session->ShouldPop())) {
        {
            SCOPED_MUTEX(&m_install_session_mutex);
            if (m_active_install_session == session) {
                m_active_install_session.reset();
            }
        }
        session.reset();
        block_background_update = false;
    }

    if (!block_background_update) {
        if (m_widgets.back()->IsMinimized()) {
            constexpr float bw = 320.f;
            constexpr float bh = 40.f;
            constexpr float bx = SCREEN_WIDTH - bw - 20.f;
            constexpr float by = 12.f;
            const bool touch_badge = !has_modal && m_touch_info.is_clicked &&
                                     m_touch_info.in_range(Vec4(bx, by, bw, bh));

            if (!has_modal && (m_controller.GotDown(Button::R3) || touch_badge)) {
                m_widgets.back()->ToggleMinimized();
                App::PlaySoundEffect(SoundEffect_Focus);
                m_widgets.back()->Update(nullptr, nullptr);
            } else {
                m_widgets.back()->Update(nullptr, nullptr);

                ui::Widget* target = nullptr;
                for (auto it = m_widgets.rbegin(); it != m_widgets.rend(); ++it) {
                    if (!(*it)->IsMinimized()) {
                        target = it->get();
                        break;
                    }
                }
                if (target) {
                    target->Update(&m_controller, &m_touch_info);
                }
            }
        } else {
            m_widgets.back()->Update(&m_controller, &m_touch_info);
        }
    }

    bool popped_at_least1 = false;
    while (true) {
        if (m_widgets.empty()) {
            log_write("[Mui] no widgets left, so we exit...");
            App::Exit();
            return;
        }

        if (m_widgets.back()->ShouldPop()) {
            log_write("popping widget\n");
            if (!popped_at_least1) {
                ui::motion::Closed(*m_widgets.back());
            }
            ui::pages::Closed(*m_widgets.back());
            m_widgets.pop_back();
            popped_at_least1 = true;
        } else {
            break;
        }
    }

    if (!m_widgets.empty() && popped_at_least1) {
        m_widgets.back()->OnFocusGained();
        ui::motion::Revealed(*m_widgets.back());
    }

    if (!App::GetProgressActive()) {
        PollUsbStorage();
    }

    ui::InstallQueue::Get().Update();
}

void App::Draw() {
    ui::motion::BeginFrame();
    ui::topo::BeginFrame(m_theme.onyx && !idle_saver::OwnsScreen());
    const TimeStamp ts_wait;
    g_loop_stage = 6;
#ifdef __SWITCH2__
    GlesBeginFrame();
    m_frame_wait_accum_ms += (double)ts_wait.GetNs() / 1e+6;
#else
    const auto slot = this->queue.acquireImage(this->swapchain);
    m_frame_wait_accum_ms += (double)ts_wait.GetNs() / 1e+6;
    m_frame = &this->framebuffers[slot];
    ui::topo::DrawField(); // draws into its own textures, so before the frame is bound
    this->queue.submitCommands(this->framebuffer_cmdlists[slot]);
    this->queue.submitCommands(this->render_cmdlist);
    ui::topo::DrawLines();
#endif
    g_loop_stage = 3;
    nvgBeginFrame(this->vg, s_width, s_height, 1.f);
    nvgScale(vg, m_scale.x, m_scale.y);
    ui::gfx::useThemeFont(vg, m_theme);
    ui::topo::DrawFallback(vg);

    // a blocking ProgressBox on the widget stack (NAND/SD move, install)
    // already dims the screen. redrawing the games grid behind it fights ncm
    // for the GPU and freezes B/Stop. detached transfers (web server, MTP)
    // must still paint the menu underneath so the dim is actually translucent.
    std::shared_ptr<ui::menu::dbi::InstallSession> session;
    {
        SCOPED_MUTEX(&m_install_session_mutex);
        session = m_active_install_session;
    }
    const bool detached_blocks_under = session && session->BlocksDrawUnder();

    // find the last menu in the list, start drawing from there
    auto menu_it = m_widgets.rend();
    for (auto it = m_widgets.rbegin(); it != m_widgets.rend(); it++) {
        const auto& p = *it;
        if (!p->IsHidden() && p->IsMenu() && !p->IsMinimized()) {
            menu_it = it;
            break;
        }
    }

    // the detached transfer box belongs directly above the menu, not above the
    // whole stack: anything pushed on top of it (notably the cancel
    // confirmation it raises itself) has to draw in front of it, not behind.
    bool transfer_drawn = false;

    // reverse itr so loop backwards to go forwarders.
    if (menu_it != m_widgets.rend()) {
        if (!detached_blocks_under) {
            // Start at the highest widget that blocks what is underneath it.
            // The blocker itself must still draw; skipping the whole stack is
            // what reduced DBI/local/USB install screens to the bare backdrop.
            // A box that still fades in does not hide the page yet: without it the bright bare backdrop flashed.
            auto draw_it = menu_it;
            for (auto it = menu_it; ; it--) {
                const bool fading = (*it)->GetOpenStyle() == ui::Widget::OpenStyle::Dialog && (*it)->m_open < 1.f;
                if (!(*it)->IsHidden() && (*it)->BlocksDrawUnder() && !fading) {
                    draw_it = it;
                }
                if (it == m_widgets.rbegin()) {
                    break;
                }
            }

            // the hidden page took its background along: keep the colour of the theme, not the clear colour.
            if (draw_it != menu_it) {
                DrawElement(0.f, 0.f, SCREEN_WIDTH, SCREEN_HEIGHT, ThemeEntryID_BACKGROUND);
            }

            // a page opens or closes: the background stays, and the page it was opened from goes to the back
            if (ui::pages::BeginFrame(draw_it == menu_it ? menu_it->get() : nullptr)) {
                ui::menu::MenuBase::DrawBackdrop(vg, &m_theme);
                const auto lower = std::find_if(std::next(menu_it), m_widgets.rend(), [](const auto& w) {
                    return w->IsMenu() && !w->IsHidden() && !w->IsMinimized();
                });
                if (const auto open = (*menu_it)->m_open; open < 1.f && lower != m_widgets.rend()) {
                    const ui::pages::Scope scope{vg, ui::pages::Lower(open)};
                    (*lower)->Draw(vg, &m_theme);
                }
            }

            for (auto it = draw_it; ; it--) {
                const auto& p = *it;

                // draw all normal (non-modal) content/widgets on top of the menu first.
                if (!p->IsHidden() && !p->IsModal()) {
                    const ui::motion::OpenScope scope{vg, &m_theme, *p};
                    const ui::pages::Scope page{vg, *p};
                    p->Draw(vg, &m_theme);
                }

                if (it == m_widgets.rbegin()) {
                    break;
                }
            }
            ui::pages::DrawClosed(vg, &m_theme);

            // draw standard header/footer chrome after normal content/widgets if no stacked widget opts out.
            bool allow_chrome = true;
            for (auto it = draw_it; ; it--) {
                const auto& p = *it;
                if (!p->IsHidden() && !p->WantsChrome()) {
                    allow_chrome = false;
                    break;
                }
                if (it == m_widgets.rbegin()) {
                    break;
                }
            }

            if (allow_chrome && !(*draw_it)->IsHidden()) {
                if (auto* chrome = (*draw_it)->GetChromeOwner()) {
                    chrome->DrawChrome(vg, &m_theme);
                }
            }
        }

        const bool draw_session = session && !session->ShouldExit() && !session->ShouldPop()
            && (!m_active_transfer_pbox || (session->GetState() == ui::menu::dbi::State::Installing && !session->AllPackagesTerminal()));
        if (draw_session) {
            session->Draw(vg, &m_theme);
            if (session->WantsChrome()) {
                session->DrawChrome(vg, &m_theme);
            }
            transfer_drawn = true;
        } else {
            if (m_active_transfer_pbox) {
                m_active_transfer_pbox->Draw(vg, &m_theme);
                transfer_drawn = true;
            }
        }

        ui::motion::DrawClosed(vg, &m_theme);

        // draw full-screen modal overlays on top.
        for (auto it = menu_it; ; it--) {
            const auto& p = *it;

            if (!p->IsHidden() && p->IsModal()) {
                const ui::motion::OpenScope scope{vg, &m_theme, *p};
                p->Draw(vg, &m_theme);
            }

            if (it == m_widgets.rbegin()) {
                break;
            }
        }
    }

    // no menu on the stack to anchor it to, so it just goes on top.
    if (!transfer_drawn) {
        const bool draw_session = session && !session->ShouldExit() && !session->ShouldPop()
            && (!m_active_transfer_pbox || (session->GetState() == ui::menu::dbi::State::Installing && !session->AllPackagesTerminal()));
        if (draw_session) {
            session->Draw(vg, &m_theme);
            if (session->WantsChrome()) {
                session->DrawChrome(vg, &m_theme);
            }
        } else {
            if (m_active_transfer_pbox) {
                m_active_transfer_pbox->Draw(vg, &m_theme);
            }
        }
    }

    idle_saver::Draw(vg, &m_theme);
    m_notif_manager.Draw(vg, &m_theme);
    joycon_mouse::Draw(vg);

    nvgResetTransform(vg);
    g_loop_stage = 7;
    nvgEndFrame(this->vg);
    g_loop_stage = 8;
#ifdef __SWITCH2__
    GlesEndFrame();
#else
    this->queue.presentImage(this->swapchain, slot);
#endif
    g_loop_stage = 3;
}

} // namespace sphaira
