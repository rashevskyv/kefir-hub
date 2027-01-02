#include "ui/menus/video_menu.hpp"
#include "ui/nvg_util.hpp"
#include "app.hpp"
#include "frame_pacing.hpp"
#include "i18n.hpp"
#include "video/video_resume_store.hpp"
#ifndef __SWITCH2__
#include "video/video_renderer.hpp"
#else
#include "video/video_draw2.hpp"
#endif

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace sphaira::ui::menu::video {
namespace {

constexpr s32 STICK_DEAD = 8000, STICK_MAX = 32767;
constexpr double SEEK_STEP = 5.0, SEEK_BIG = 60.0;
constexpr double REPEAT_FIRST = 0.4, REPEAT_NEXT = 0.18;   // the D-pad, held
constexpr double REPEAT_BIG = 0.3;                         // L / R, held: a jump needs time to show its picture

// the row ids; a track or a chapter uses its own number (>= 0)
constexpr int ROW_OFF = -1, SET_SPEED = -2, SET_VOLUME = -3, SET_PICTURE = -4, SET_AUDIO_DELAY = -5, SET_SUB_DELAY = -6;
constexpr double SPEEDS[] = {0.5, 0.75, 1.0, 1.25, 1.5, 1.75, 2.0};

auto Ticks(double seconds) -> u64 { return armNsToTicks(static_cast<u64>(seconds * 1e9)); }

auto Tilt(s32 axis) -> double {
    const auto a = std::abs(axis);
    return a <= STICK_DEAD ? 0.0 : static_cast<double>(a - STICK_DEAD) / (STICK_MAX - STICK_DEAD);
}

auto Format(const char* fmt, double value) -> std::string {
    char buf[32];
    std::snprintf(buf, sizeof(buf), fmt, value);
    return buf;
}

} // namespace

auto Menu::Repeat::Fire(int held, double dt, double next) -> bool {
    if (held != dir) {
        dir = held;
        wait = REPEAT_FIRST;
        return held != 0;
    }
    if (!held || (wait -= dt) > 0) {
        return false;
    }
    wait = next;
    return true;
}

Menu::Menu(const fs::FsPath& path, std::function<void(double)> pick) : MenuBase{"Video"_i18n, MenuFlag_None}, m_path{path}, m_pick{std::move(pick)} {
    App::SetAutoSleepDisabled(true);
    // "-" belongs to the player (it hides the bar): not the Hub's "go to the main menu".
    RemoveAction(Button::SELECT);
    // continue where it stopped
    double start = 0.0;
    if (m_pick) {
        m_engine.SetPaused(true);
    } else if (const auto stored = video_resume::Lookup(m_path.s)) {
        start = video_resume::StartPosition(*stored);
    }
    m_engine.Start(m_path.s, start);
    m_last_tick = m_save_tick = armGetSystemTick();
    ShowBar();
}

void Menu::SavePosition(bool ended) {
    const auto duration = m_engine.Duration();
    if (m_engine.Opened() && duration > 0) {
        video_resume::Remember(m_path.s, ended ? duration : m_engine.Clock(), duration);
    }
}

Menu::~Menu() {
    if (!m_ended && !m_pick) {
        SavePosition(false);
    }
    m_brightness.Restore();
#ifdef __SWITCH2__
    if (m_image) {
        nvgDeleteImage(App::GetVg(), m_image);
    }
#endif
    App::SetAutoSleepDisabled(false);
}

void Menu::ShowBar() {
    m_bar_hidden = false;
    m_bar_until = armGetSystemTick() + Ticks(4.0);
}

auto Menu::BarVisible() const -> bool {
    return m_pick || (!m_bar_hidden && (m_panel != PanelKind::None || m_engine.Paused() || m_scrub >= 0 || armGetSystemTick() < m_bar_until));
}

void Menu::ChangeVolume(int delta) {
    m_engine.SetVolume(m_engine.Volume() + delta);
    m_volume_until = armGetSystemTick() + Ticks(1.2);
}

void Menu::OpenPanel(PanelKind kind) {
    m_panel = kind;
    const auto rows = BuildRows();
    m_cursor = 0;
    // on the row that is on now; else on the first one that can be picked
    for (int i = static_cast<int>(rows.size()) - 1; i >= 0; i--) {
        if (rows[i].kind != Row::Kind::Separator) {
            m_cursor = i;
        }
    }
    for (int i = 0; i < static_cast<int>(rows.size()); i++) {
        if (rows[i].kind == Row::Kind::Item && rows[i].checked) {
            m_cursor = i;
            break;
        }
    }
}

void Menu::TogglePanel(PanelKind kind) {
    if (m_panel == kind) {
        m_panel = PanelKind::None;
    } else {
        OpenPanel(kind);
    }
}

void Menu::MoveCursor(int dir) {
    const auto rows = BuildRows();
    for (int i = m_cursor + dir; i >= 0 && i < static_cast<int>(rows.size()); i += dir) {
        if (rows[i].kind != Row::Kind::Separator) {
            m_cursor = i;
            return;
        }
    }
}

auto Menu::BuildRows() -> std::vector<Row> {
    std::vector<Row> rows;
    switch (m_panel) {
        case PanelKind::Audio: {
            for (const auto& track : m_engine.AudioTracks()) {
                rows.push_back({Row::Kind::Item, track.stream, track.label, {}, track.stream == m_engine.AudioStream()});
            }
            if (rows.empty()) {
                rows.push_back({Row::Kind::Item, ROW_OFF, "Off"_i18n, {}, true});
            }
            break;
        }
        case PanelKind::CC: {
            rows.push_back({Row::Kind::Item, ROW_OFF, "Off"_i18n, {}, m_engine.SubStream() < 0});
            for (const auto& track : m_engine.SubTracks()) {
                rows.push_back({Row::Kind::Item, track.stream, track.label, {}, track.stream == m_engine.SubStream()});
            }
            break;
        }
        case PanelKind::Playback: {
            const auto chapters = m_engine.Chapters();
            const auto position = m_engine.Clock();
            int current = -1;
            for (int i = 0; i < static_cast<int>(chapters.size()); i++) {
                if (chapters[i].start <= position + 0.5) {
                    current = i;
                }
            }
            for (int i = 0; i < static_cast<int>(chapters.size()); i++) {
                rows.push_back({Row::Kind::Item, i, chapters[i].title, FormatClock(chapters[i].start), i == current});
            }
            if (!chapters.empty()) {
                rows.push_back({Row::Kind::Separator, 0, {}, {}, false});
            }
            const std::string pictures[] = {"Fit"_i18n, "Fill"_i18n, "Original"_i18n};
            rows.push_back({Row::Kind::Setting, SET_SPEED, "Speed"_i18n, Format("%gx", m_engine.Speed()), false});
            rows.push_back({Row::Kind::Setting, SET_VOLUME, "Volume"_i18n, Format("%.0f%%", m_engine.Volume()), false});
            rows.push_back({Row::Kind::Setting, SET_PICTURE, "Picture"_i18n, pictures[m_picture], false});
            rows.push_back({Row::Kind::Setting, SET_AUDIO_DELAY, "Audio delay"_i18n, Format("%+.1f s", m_engine.AudioDelay()), false});
            rows.push_back({Row::Kind::Setting, SET_SUB_DELAY, "Subtitle delay"_i18n, Format("%+.1f s", m_engine.SubDelay()), false});
            break;
        }
        case PanelKind::None:
            break;
    }
    return rows;
}

// A on the row under the cursor.
void Menu::Activate() {
    const auto rows = BuildRows();
    if (m_cursor < 0 || m_cursor >= static_cast<int>(rows.size())) {
        return;
    }
    const auto& row = rows[m_cursor];
    if (row.kind == Row::Kind::Setting) {
        Adjust(1);
    } else if (m_panel == PanelKind::Audio && row.id >= 0) {
        m_engine.SelectAudio(row.id);
    } else if (m_panel == PanelKind::CC) {
        m_engine.SelectSub(row.id);
    } else if (m_panel == PanelKind::Playback && row.id >= 0) {
        const auto chapters = m_engine.Chapters();
        if (row.id < static_cast<int>(chapters.size())) {
            m_engine.Seek(chapters[row.id].start);
            m_panel = PanelKind::None;
        }
    }
}

// left / right on a setting.
void Menu::Adjust(int dir) {
    const auto rows = BuildRows();
    if (m_cursor < 0 || m_cursor >= static_cast<int>(rows.size()) || rows[m_cursor].kind != Row::Kind::Setting) {
        return;
    }
    const auto delay = [dir](double now) { return std::clamp(std::round((now + dir * 0.1) * 10.0) / 10.0, -10.0, 10.0); };
    switch (rows[m_cursor].id) {
        case SET_SPEED: {
            int at = 0;
            for (int i = 0; i < static_cast<int>(std::size(SPEEDS)); i++) {
                if (std::abs(SPEEDS[i] - m_engine.Speed()) < std::abs(SPEEDS[at] - m_engine.Speed())) {
                    at = i;
                }
            }
            const int count = static_cast<int>(std::size(SPEEDS));
            m_engine.SetSpeed(SPEEDS[std::clamp(at + dir, 0, count - 1)]);
            break;
        }
        case SET_VOLUME:
            ChangeVolume(dir * 10);
            break;
        case SET_PICTURE:
            m_picture = (m_picture + dir + 3) % 3;
            break;
        case SET_AUDIO_DELAY:
            m_engine.SetAudioDelay(delay(m_engine.AudioDelay()));
            break;
        case SET_SUB_DELAY:
            m_engine.SetSubDelay(delay(m_engine.SubDelay()));
            break;
        default:
            break;
    }
}

// the list is open: it takes the D-pad and A.
void Menu::Panel(Controller* c) {
    if (c->GotDown(Button::DPAD_UP) || c->GotDown(Button::LS_UP)) {
        MoveCursor(-1);
    }
    if (c->GotDown(Button::DPAD_DOWN) || c->GotDown(Button::LS_DOWN)) {
        MoveCursor(1);
    }
    if (c->GotDown(Button::DPAD_LEFT) || c->GotDown(Button::LS_LEFT)) {
        Adjust(-1);
    }
    if (c->GotDown(Button::DPAD_RIGHT) || c->GotDown(Button::LS_RIGHT)) {
        Adjust(1);
    }
    if (c->GotDown(Button::A)) {
        Activate();
    }
}

void Menu::Buttons(Controller* c, double dt) {
    if (c->GotDown(Button::B)) {
        if (m_panel != PanelKind::None) {
            m_panel = PanelKind::None;
        } else {
            m_left_with_back = true;
            SetPop();
            return;
        }
    }
    if (c->GotDown(Button::X)) {
        TogglePanel(PanelKind::Audio);
    }
    if (c->GotDown(Button::Y)) {
        TogglePanel(PanelKind::CC);
    }
    if (c->GotDown(Button::START)) {
        TogglePanel(PanelKind::Playback);
    }
    if (c->GotDown(Button::SELECT)) {
        m_panel = PanelKind::None;
        m_bar_hidden = true;
    }
    if (m_panel != PanelKind::None) {
        Panel(c);
        return;
    }

    if (c->GotDown(Button::A)) {
        m_engine.SetPaused(!m_engine.Paused());
    }
    if (c->GotDown(Button::L2)) {
        m_engine.Seek(0.0);
    }
    if (c->GotDown(Button::DPAD_UP)) {
        ChangeVolume(5);
    }
    if (c->GotDown(Button::DPAD_DOWN)) {
        ChangeVolume(-5);
    }
    Jumps(c, dt);
}

void Menu::Jumps(Controller* c, double dt) {
    if (const int dir = c->GotHeld(Button::R) - c->GotHeld(Button::L); m_big.Fire(dir, dt, REPEAT_BIG)) {
        m_engine.Seek(m_engine.Clock() + dir * SEEK_BIG, false);
    }
    if (const int dir = c->GotHeld(Button::DPAD_RIGHT) - c->GotHeld(Button::DPAD_LEFT); m_repeat.Fire(dir, dt, REPEAT_NEXT)) {
        m_engine.Seek(m_engine.Clock() + dir * SEEK_STEP);
    }
}

// left stick X scrubs (speed grows with the tilt, the seek happens on release); right stick Y is the brightness.
void Menu::Sticks(Controller* c, double dt) {
    const auto x = Tilt(c->m_stick_l.x);
    if (m_panel == PanelKind::None && x > 0) {
        if (m_scrub < 0) {
            m_scrub = m_engine.Clock();
        }
        const auto rate = 10.0 + 230.0 * x * x; // seconds per second
        m_scrub = std::clamp(m_scrub + (c->m_stick_l.x > 0 ? 1 : -1) * rate * dt, 0.0, std::max(m_engine.Duration(), 0.0));
    } else if (m_scrub >= 0) {
        m_engine.Seek(m_scrub, false);
        m_scrub = -1;
    }

    if (const auto y = Tilt(c->m_stick_r.y); y > 0 && !m_pick) {
        m_brightness.Change(static_cast<float>((c->m_stick_r.y > 0 ? 1 : -1) * y * dt * 0.6));
        m_brightness_until = armGetSystemTick() + Ticks(1.2);
    }
}

void Menu::Touch(TouchInfo* touch) {
    const auto hit = HitTest(m_osd, static_cast<float>(touch->cur.x), static_cast<float>(touch->cur.y));
    switch (hit.what) {
        case Hit::Back:
            SetPop();
            break;
        case Hit::Pause:
            m_engine.SetPaused(!m_engine.Paused());
            ShowBar();
            break;
        case Hit::Playback:
            TogglePanel(PanelKind::Playback);
            break;
        case Hit::Audio:
            TogglePanel(PanelKind::Audio);
            break;
        case Hit::CC:
            TogglePanel(PanelKind::CC);
            break;
        case Hit::Seek:
            m_engine.Seek(hit.fraction * m_engine.Duration(), false);
            ShowBar();
            break;
        case Hit::Row:
            m_cursor = hit.row;
            Activate();
            break;
        case Hit::None:
            break;
        case Hit::Outside:
            // the picture: closes the list, else shows / hides the bar
            if (m_panel != PanelKind::None) {
                m_panel = PanelKind::None;
            } else if (m_osd.bar) {
                m_bar_hidden = true;
            } else {
                ShowBar();
            }
            break;
    }
}

void Menu::Fill() {
    const auto now = armGetSystemTick();
    auto& o = m_osd;
    o.pick = static_cast<bool>(m_pick);
    o.bar = BarVisible() && m_engine.Error().empty();
    o.paused = m_engine.Paused();
    o.title = std::string_view{m_path.s}.substr(std::string_view{m_path.s}.find_last_of('/') + 1);
    o.info = m_engine.Info();
    if (m_engine.Speed() != 1.0) {
        o.info += "  " + Format("%gx", m_engine.Speed());
    }
    o.position = m_engine.Clock();
    o.duration = m_engine.Duration();
    o.scrub = m_scrub;
    if (!m_chapters_loaded && m_engine.Opened()) {
        m_chapters_loaded = true;
        for (const auto& chapter : m_engine.Chapters()) {
            m_chapter_times.push_back(chapter.start);
        }
    }
    o.chapters = m_chapter_times;
    o.panel = m_panel;
    o.panel_title = m_panel == PanelKind::Audio ? "Audio"_i18n : m_panel == PanelKind::CC ? "Subtitles"_i18n : "Playback"_i18n;
    o.rows = BuildRows();
    o.cursor = m_cursor;
    o.volume = now < m_volume_until ? m_engine.Volume() / 200.f : -1.f;
    o.volume_text = Format("%.0f%%", m_engine.Volume());
    o.brightness = now < m_brightness_until ? m_brightness.value : -1.f;
    o.brightness_text = Format("%.0f%%", m_brightness.value * 100.0);
    o.subtitle = m_engine.SubtitleText();
    o.dim = m_brightness.Dim();

    // the queues stayed dry for a moment
    if (m_engine.Buffering()) {
        m_dry_since = m_dry_since ? m_dry_since : now;
    } else {
        m_dry_since = 0;
    }
    o.status.clear();
    if (!m_engine.Opened() && m_engine.Error().empty()) {
        o.status = "Loading"_i18n + "...";
    } else if (m_dry_since && now - m_dry_since > Ticks(0.4)) {
        o.status = "Buffering..."_i18n;
    }
}

void Menu::Update(Controller* controller, TouchInfo* touch) {
    MenuBase::Update(controller, touch);

    const auto now = armGetSystemTick();
    const auto dt = std::min(armTicksToNs(now - m_last_tick) / 1e9, 0.1);
    m_last_tick = now;

    if (m_pick) {
        Pick(controller, touch, dt);
        Fill();
        return;
    }
    if (m_engine.Ended()) {
        m_ended = true;
        SavePosition(true);
        SetPop();
        return;
    }
    if (now - m_save_tick > Ticks(30.0)) {
        m_save_tick = now; // a power-off keeps the place
        SavePosition(false);
    }

    const bool was_hidden = m_bar_hidden;
    Buttons(controller, dt);
    Sticks(controller, dt);
    if (touch->is_clicked) {
        Touch(touch);
    }
    // any input shows the bar, except the one that hides it
    const bool input = controller->m_kdown || Tilt(controller->m_stick_l.x) > 0 || Tilt(controller->m_stick_r.y) > 0;
    if (input && (!m_bar_hidden || was_hidden)) {
        ShowBar();
    }
    Fill();
}

void Menu::Draw(NVGcontext* vg, Theme* theme) {
    frame_pacing::MarkActive(); // video plays at its own rate: never below 60 fps
    float image_w{}, image_h{};
    sphaira::video::Frame frame;
    const bool got = m_engine.TakeFrame(frame);
    if (got) {
        m_shown = frame.time;
    }

#ifdef __SWITCH2__
    if (got && frame.nv12) {
        if (!m_nv12) {
            m_nv12 = std::make_unique<sphaira::video::Nv12Picture>();
        }
        m_nv12->Upload(frame);
        m_engine.Recycle(std::move(frame.rgba));
    } else if (got && frame.rgba.size() == static_cast<size_t>(frame.w) * frame.h * 4) {
        m_nv12.reset(); // the hardware gave up: the CPU pictures go through nanovg
        if (!m_image || frame.w != m_image_w || frame.h != m_image_h) {
            if (m_image) {
                nvgDeleteImage(vg, m_image);
            }
            m_image = nvgCreateImageRGBA(vg, frame.w, frame.h, 0, frame.rgba.data());
            m_image_w = frame.w;
            m_image_h = frame.h;
        } else {
            nvgUpdateImage(vg, m_image, frame.rgba.data());
        }
        m_rotation = frame.rotation;
    }
    // the hardware picture clears the screen itself: a nanovg rect would cover it.
    if (!m_nv12) {
        gfx::drawRect(vg, 0.f, 0.f, SCREEN_WIDTH, SCREEN_HEIGHT, nvgRGB(0, 0, 0));
    }
    image_w = static_cast<float>(m_image_w);
    image_h = static_cast<float>(m_image_h);
    if (m_rotation % 180) {
        std::swap(image_w, image_h);
    }
    if (m_nv12) {
        const auto size = m_nv12->Size();
        image_w = size.x;
        image_h = size.y;
    }
    const bool has_image = m_nv12 || m_image != 0;
#else
    // the picture is drawn by the GPU before the nanovg pass of this frame (it is submitted first), and clears the screen.
    if (!m_renderer) {
        m_renderer = std::make_unique<sphaira::video::Renderer>(App::GetDkTarget());
    }
    if (got && frame.gpu) {
        m_renderer->SetFrame(frame.gpu);
    }
    const bool has_image = m_renderer->HasFrame();
    if (has_image) {
        const auto size = m_renderer->GetSize();
        image_w = size.x;
        image_h = size.y;
    }
#endif

    Vec4 rect{};
    if (has_image) {
        const auto fit = SCREEN_WIDTH / image_w, fit_h = SCREEN_HEIGHT / image_h;
        const auto original = std::min({1.f, fit, fit_h}); // a picture can be larger than the screen: never larger than that
        const auto scale = m_picture == 0 ? std::min(fit, fit_h) : m_picture == 1 ? std::max(fit, fit_h) : original;
        const auto dw = image_w * scale, dh = image_h * scale;
        rect = {(SCREEN_WIDTH - dw) / 2, (SCREEN_HEIGHT - dh) / 2, dw, dh};
    }
#ifdef __SWITCH2__
    if (m_nv12) {
        m_nv12->Draw(rect);
    } else if (has_image) {
        const auto w = m_rotation % 180 ? rect.h : rect.w, h = m_rotation % 180 ? rect.w : rect.h;
        nvgSave(vg);
        nvgTranslate(vg, SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f);
        nvgRotate(vg, nvgDegToRad(static_cast<float>(m_rotation)));
        gfx::drawImage(vg, -w / 2, -h / 2, w, h, m_image);
        nvgRestore(vg);
    }
#else
    m_renderer->Draw(rect);
#endif

    if (const auto error = m_engine.Error(); !error.empty()) {
        gfx::drawTextArgs(vg, SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f, 28.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, nvgRGB(255, 255, 255), "%s", "Cannot play this file"_i18n.c_str());
    }
    DrawOsd(vg, theme, m_osd);
}

} // namespace sphaira::ui::menu::video
