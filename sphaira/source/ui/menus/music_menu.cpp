#include "ui/menus/music_menu.hpp"
#include "ui/file_icon.hpp"
#include "ui/nvg_util.hpp"
#include "app.hpp"
#include "i18n.hpp"
#include "log.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <malloc.h>
#include <utility>

extern "C" {
#include "decoder.h"
#include "resampler.h"
}

namespace sphaira::ui::menu::music {
namespace {

constexpr u64 OUT_FRAMES = 4096;
constexpr size_t OUT_BYTES = OUT_FRAMES * 2 * sizeof(s16); // 0x4000: audout wants whole pages.
constexpr int BUFFERS = 4;
constexpr int SEEK_STEP = 10;

auto ReadDecoder(void* ctx, float* out, uint64_t frames) -> uint64_t {
    return decoderReadStereo(static_cast<Decoder*>(ctx), out, frames);
}

auto FormatTime(double seconds) -> std::string {
    const auto s = static_cast<int>(std::max(seconds, 0.0));
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%d:%02d", s / 60, s % 60);
    return buf;
}

} // namespace

Menu::Menu(std::vector<fs::FsPath> paths, s64 index) : MenuBase{"Music"_i18n, MenuFlag_None}, m_paths{std::move(paths)} {
    this->SetActions(
        std::make_pair(Button::A, Action{"Pause"_i18n, [this](){ m_paused = !m_paused; }}),
        std::make_pair(Button::B, Action{"Back"_i18n, [this](){ SetPop(); }}),
        std::make_pair(Button::L, Action{"Previous"_i18n, [this](){ Start(m_index - 1); }}),
        std::make_pair(Button::R, Action{"Next"_i18n, [this](){ Start(m_index + 1); }}),
        std::make_pair(Button::LEFT, Action{[this](){ m_seek -= SEEK_STEP; }}),
        std::make_pair(Button::RIGHT, Action{[this](){ m_seek += SEEK_STEP; }})
    );

    App::SetAutoSleepDisabled(true);
    Start(index);
}

Menu::~Menu() {
    Stop();
    if (m_cover > 0) {
        nvgDeleteImage(App::GetVg(), m_cover);
    }
    App::SetAutoSleepDisabled(false);
}

void Menu::Stop() {
    if (m_thread_running) {
        m_quit = true;
        threadWaitForExit(&m_thread);
        threadClose(&m_thread);
        m_thread_running = false;
    }
    decoderClose(static_cast<Decoder*>(m_decoder));
    m_decoder = nullptr;
}

void Menu::Start(s64 index) {
    if (index < 0 || index >= static_cast<s64>(m_paths.size())) {
        return;
    }

    Stop();
    m_index = index;
    m_quit = m_paused = m_ended = m_failed = false;
    m_position = 0;
    m_seek = 0;
    m_duration = 0;
    SetSubHeading(std::to_string(m_index + 1) + " / " + std::to_string(m_paths.size()));

    const auto decoder = decoderOpen(m_paths[m_index]);
    if (!decoder) {
        log_write("[music] cannot open %s\n", m_paths[m_index].s);
        return;
    }
    m_decoder = decoder;
    m_duration = static_cast<double>(decoderTotalFrames(decoder)) / decoderSampleRate(decoder);

    if (R_SUCCEEDED(threadCreate(&m_thread, [](void* p){ static_cast<Menu*>(p)->ThreadLoop(); }, this, nullptr, 1024*256, 0x2B, -2))) { // stb_vorbis decodes on the stack.
        m_thread_running = R_SUCCEEDED(threadStart(&m_thread));
        if (!m_thread_running) {
            threadClose(&m_thread);
        }
    }
}

void Menu::ThreadLoop() {
    // leaving for any reason but Stop() means there is no sound: the screen says so.
    ON_SCOPE_EXIT(if (!m_quit) m_failed = true);

    // declared before the audio service, so freed after it lets go of them.
    AudioOutBuffer buffers[BUFFERS]{};
    void* data[BUFFERS]{};
    ON_SCOPE_EXIT(for (auto p : data) std::free(p));
    for (int i = 0; i < BUFFERS; i++) {
        data[i] = memalign(0x1000, OUT_BYTES);
        if (!data[i]) {
            return;
        }
    }

    if (R_FAILED(audoutInitialize())) {
        log_write("[music] audoutInitialize failed\n");
        return;
    }
    ON_SCOPE_EXIT(audoutExit());

    if (audoutGetChannelCount() != 2 || audoutGetPcmFormat() != PcmFormat_Int16 || R_FAILED(audoutStartAudioOut())) {
        log_write("[music] audout is not usable\n");
        return;
    }
    ON_SCOPE_EXIT(audoutStopAudioOut());
    const auto out_rate = audoutGetSampleRate();

    const auto decoder = static_cast<Decoder*>(m_decoder);
    const auto rate = decoderSampleRate(decoder);
    auto resampler = std::make_unique<Resampler>();
    resamplerReset(resampler.get(), rate, out_rate);
    std::vector<float> samples(OUT_FRAMES * 2);
    double position{};
    int free_buffers = BUFFERS;
    int next{};
    bool eof{};

    while (!m_quit) {
        if (const auto jump = m_seek.exchange(0)) {
            position = std::max(position + jump, 0.0);
            if (m_duration > 0) {
                position = std::min(position, m_duration);
            }
            if (decoderSeek(decoder, static_cast<uint64_t>(position * rate))) {
                resamplerReset(resampler.get(), rate, out_rate);
                eof = false;
            }
            m_position = position;
        }

        if (!m_paused && !eof && free_buffers) {
            const auto frames = resamplerRun(resampler.get(), ReadDecoder, decoder, samples.data(), OUT_FRAMES);
            if (!frames) {
                eof = true;
                continue;
            }

            auto out = static_cast<s16*>(data[next]);
            for (u64 i = 0; i < frames * 2; i++) {
                out[i] = static_cast<s16>(std::clamp(samples[i], -1.f, 1.f) * 32767.f);
            }

            auto& buffer = buffers[next];
            buffer = {.next = nullptr, .buffer = data[next], .buffer_size = OUT_BYTES, .data_size = frames * 2 * sizeof(s16), .data_offset = 0};
            armDCacheFlush(data[next], buffer.data_size);
            if (R_FAILED(audoutAppendAudioOutBuffer(&buffer))) {
                break;
            }
            free_buffers--;
            next = (next + 1) % BUFFERS;
            position += static_cast<double>(frames) / out_rate;
            m_position = position;
            continue;
        }

        if (free_buffers < BUFFERS) {
            AudioOutBuffer* released{};
            u32 count{};
            if (R_SUCCEEDED(audoutWaitPlayFinish(&released, &count, 50'000'000))) {
                free_buffers += count;
            }
        } else {
            if (eof) {
                m_ended = true;
            }
            svcSleepThread(20'000'000);
        }
    }
}

void Menu::Update(Controller* controller, TouchInfo* touch) {
    MenuBase::Update(controller, touch);
    if (m_ended.exchange(false)) {
        Start(m_index + 1); // no next song: stays at the end.
    }
}

void Menu::TakeCover() {
    ImageResult image;
    if (m_cover_of == m_index || m_covers.Take(m_paths[m_index], image) == media::Thumbs::State::Loading) {
        return;
    }
    m_cover_of = m_index;
    if (m_cover > 0) {
        nvgDeleteImage(App::GetVg(), m_cover);
    }
    m_cover = image.data.empty() ? 0 : nvgCreateImageRGBA(App::GetVg(), image.w, image.h, 0, image.data.data());
    m_no_cover = m_cover <= 0;
}

void Menu::Draw(NVGcontext* vg, Theme* theme) {
    MenuBase::Draw(vg, theme);

    const auto full = std::string_view{m_paths[m_index].s};
    const auto name = std::string{full.substr(full.find_last_of('/') + 1)};
    TakeCover();
    constexpr float x = 140.f, w = 1000.f;
    const float y = m_no_cover ? 390.f : 520.f;
    const auto centre = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE;

    if (m_cover > 0) {
        gfx::dropShadow(vg, Vec4{490.f, 122.f, 300.f, 300.f}, 14.f);
        file_icon::DrawCover(vg, Vec4{490.f, 122.f, 300.f, 300.f}, m_cover, 14.f);
    }

    nvgSave(vg);
    nvgIntersectScissor(vg, x, 0.f, w, 720.f);
    gfx::drawTextArgs(vg, SCREEN_WIDTH / 2.f, m_no_cover ? 300.f : 478.f, m_no_cover ? 32.f : 30.f, centre, theme->GetColour(ThemeEntryID_TEXT), "%s", name.c_str());
    nvgRestore(vg);

    if (!m_decoder || !m_thread_running || m_failed) {
        gfx::drawTextArgs(vg, SCREEN_WIDTH / 2.f, y, 24.f, centre, theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", "Cannot play this file"_i18n.c_str());
        return;
    }

    const double position = m_position;
    const auto done = m_duration > 0 ? static_cast<float>(std::clamp(position / m_duration, 0.0, 1.0)) : 0.f;
    gfx::drawRect(vg, x, y, w, 8.f, theme->GetColour(ThemeEntryID_LINE), 4.f);
    gfx::drawRect(vg, x, y, w * done, 8.f, theme->GetColour(ThemeEntryID_TEXT_SELECTED), 4.f);
    gfx::drawTextArgs(vg, x, y + 36.f, 22.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", FormatTime(position).c_str());
    gfx::drawTextArgs(vg, x + w, y + 36.f, 22.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", FormatTime(m_duration).c_str());
    if (m_paused) {
        gfx::drawTextArgs(vg, SCREEN_WIDTH / 2.f, y + 36.f, 22.f, centre, theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", "Paused"_i18n.c_str());
    }
}

} // namespace sphaira::ui::menu::music
