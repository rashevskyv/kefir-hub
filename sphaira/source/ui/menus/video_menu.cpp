#include "ui/menus/video_menu.hpp"
#include "ui/nvg_util.hpp"
#include "app.hpp"
#include "frame_pacing.hpp"
#include "i18n.hpp"

#include <algorithm>

namespace sphaira::ui::menu::video {
namespace {

constexpr int SEEK_STEP = 10;

auto FormatTime(double seconds) -> std::string {
    const auto s = static_cast<int>(std::max(seconds, 0.0));
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
    return buf;
}

} // namespace

Menu::Menu(const fs::FsPath& path) : MenuBase{"Video"_i18n, MenuFlag_None}, m_path{path} {
    const auto osd = [this](){ m_osd_until = armGetSystemTick() + armNsToTicks(3'000'000'000ULL); };
    this->SetActions(
        std::make_pair(Button::A, Action{"Pause"_i18n, [this, osd](){ m_engine.SetPaused(!m_engine.Paused()); osd(); }}),
        std::make_pair(Button::B, Action{"Back"_i18n, [this](){ SetPop(); }}),
        std::make_pair(Button::LEFT, Action{[this, osd](){ m_engine.Seek(m_engine.Clock() - SEEK_STEP); osd(); }}),
        std::make_pair(Button::RIGHT, Action{[this, osd](){ m_engine.Seek(m_engine.Clock() + SEEK_STEP); osd(); }})
    );

    osd();
    App::SetAutoSleepDisabled(true);
    m_engine.Start(m_path.s, 0.0);
}

Menu::~Menu() {
    if (m_image) {
        nvgDeleteImage(App::GetVg(), m_image);
    }
    App::SetAutoSleepDisabled(false);
}

void Menu::Update(Controller* controller, TouchInfo* touch) {
    MenuBase::Update(controller, touch);
    if (m_engine.Ended()) {
        SetPop();
    }
}

void Menu::Draw(NVGcontext* vg, Theme* theme) {
    frame_pacing::MarkActive(); // video plays at its own rate: never below 60 fps
    gfx::drawRect(vg, 0.f, 0.f, SCREEN_WIDTH, SCREEN_HEIGHT, nvgRGB(0, 0, 0));

    sphaira::video::Frame frame;
    if (m_engine.TakeFrame(frame) && frame.rgba.size() == static_cast<size_t>(frame.w) * frame.h * 4) {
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
    }

    const auto centre = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE;
    if (m_image) {
        const auto scale = std::min(SCREEN_WIDTH / static_cast<float>(m_image_w), SCREEN_HEIGHT / static_cast<float>(m_image_h));
        const auto dw = m_image_w * scale, dh = m_image_h * scale;
        gfx::drawImage(vg, (SCREEN_WIDTH - dw) / 2, (SCREEN_HEIGHT - dh) / 2, dw, dh, m_image);
    }

    const auto error = m_engine.Error();
    if (!error.empty()) {
        gfx::drawTextArgs(vg, SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f, 28.f, centre, nvgRGB(255, 255, 255), "%s", "Cannot play this file"_i18n.c_str());
    } else if (m_engine.Paused() || armGetSystemTick() < m_osd_until) {
        constexpr float x = 80.f, width = 1120.f, y = 660.f;
        const double position = m_engine.Clock(), duration = m_engine.Duration();
        const auto done = duration > 0 ? static_cast<float>(std::clamp(position / duration, 0.0, 1.0)) : 0.f;
        gfx::drawRect(vg, 0.f, 620.f, SCREEN_WIDTH, 100.f, nvgRGBA(0, 0, 0, 160));
        gfx::drawRect(vg, x, y, width, 8.f, nvgRGB(90, 90, 90), 4.f);
        gfx::drawRect(vg, x, y, width * done, 8.f, theme->GetColour(ThemeEntryID_TEXT_SELECTED), 4.f);
        gfx::drawTextArgs(vg, x, y + 30.f, 22.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, nvgRGB(255, 255, 255), "%s", FormatTime(position).c_str());
        gfx::drawTextArgs(vg, x + width, y + 30.f, 22.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, nvgRGB(255, 255, 255), "%s", FormatTime(duration).c_str());
    }
}

} // namespace sphaira::ui::menu::video
