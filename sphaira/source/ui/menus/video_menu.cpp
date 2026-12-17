#include "ui/menus/video_menu.hpp"
#include "ui/nvg_util.hpp"
#include "app.hpp"
#include "frame_pacing.hpp"
#include "i18n.hpp"
#include "log.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <utility>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libavutil/pixdesc.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}

namespace sphaira::ui::menu::video {
namespace {

constexpr int SEEK_STEP = 10;
// ponytail: 8 decoded frames. A file that stores sound and picture far apart would stutter.
constexpr size_t FRAME_QUEUE = 8;
constexpr int BUFFERS = 4;
constexpr size_t BUFFER_BYTES = 0x4000; // audout wants whole pages.

// sound output; every call is on the decode thread.
struct Audio {
    AudioOutBuffer buffers[BUFFERS]{};
    void* data[BUFFERS]{};
    u32 rate{48000};
    size_t fill{};
    int free{BUFFERS};
    int next{};
    bool open{};
    bool paused{};

    bool Open() {
        for (auto& p : data) {
            if (!(p = std::aligned_alloc(0x1000, BUFFER_BYTES))) {
                return false;
            }
        }
        if (R_FAILED(audoutInitialize())) {
            return false;
        }
        if (audoutGetChannelCount() != 2 || audoutGetPcmFormat() != PcmFormat_Int16 || R_FAILED(audoutStartAudioOut())) {
            audoutExit();
            return false;
        }
        rate = audoutGetSampleRate();
        return open = true;
    }

    ~Audio() {
        if (open) {
            audoutStopAudioOut();
            audoutExit();
        }
        for (auto p : data) {
            std::free(p);
        }
    }

    void Pause(bool pause) {
        if (open && pause != paused) {
            paused = pause;
            pause ? audoutStopAudioOut() : audoutStartAudioOut();
        }
    }

    // drops what is queued, after a jump.
    void Flush() {
        if (open) {
            bool flushed{};
            audoutStopAudioOut();
            audoutFlushAudioOutBuffers(&flushed);
            audoutStartAudioOut();
            paused = false;
            free = BUFFERS;
            fill = 0;
        }
    }

    // time: where pcm starts in the file. The sound is the master: each time a buffer ends,
    // the picture's clock is set to what is heard, if it drifted.
    void Write(const u8* pcm, size_t bytes, double time, const std::atomic<bool>& quit, const std::atomic<int>& seek, const std::atomic<bool>& pause, std::atomic<double>& clock) {
        while (open && bytes && !quit && !seek) {
            Pause(pause);
            if (paused) {
                svcSleepThread(10'000'000);
                continue;
            }
            if (!free) {
                AudioOutBuffer* released{};
                u32 count{};
                if (R_SUCCEEDED(audoutWaitPlayFinish(&released, &count, 20'000'000)) && count) {
                    free += count;
                    const auto heard = time - ((BUFFERS - free) * BUFFER_BYTES + fill) / (rate * 4.0);
                    if (std::abs(heard - clock) > 0.1) {
                        clock = heard;
                    }
                }
                continue;
            }

            const auto size = std::min(bytes, BUFFER_BYTES - fill);
            std::memcpy(static_cast<u8*>(data[next]) + fill, pcm, size);
            fill += size;
            pcm += size;
            bytes -= size;
            time += size / (rate * 4.0);
            if (fill == BUFFER_BYTES) {
                auto& buffer = buffers[next];
                buffer = {.next = nullptr, .buffer = data[next], .buffer_size = BUFFER_BYTES, .data_size = fill, .data_offset = 0};
                armDCacheFlush(data[next], fill);
                if (R_SUCCEEDED(audoutAppendAudioOutBuffer(&buffer))) {
                    free--;
                    next = (next + 1) % BUFFERS;
                }
                fill = 0;
            }
        }
    }
};

auto OpenCodec(AVFormatContext* format, AVMediaType type, int& index) -> AVCodecContext* {
    const AVCodec* codec{};
    index = av_find_best_stream(format, type, -1, -1, &codec, 0);
    if (index < 0 || !codec) {
        index = -1;
        return nullptr;
    }

    auto context = avcodec_alloc_context3(codec);
    if (context && avcodec_parameters_to_context(context, format->streams[index]->codecpar) >= 0) {
        context->thread_count = 6;
        context->thread_type = FF_THREAD_FRAME | FF_THREAD_SLICE;
        if (avcodec_open2(context, codec, nullptr) >= 0) {
            return context;
        }
    }
    avcodec_free_context(&context);
    index = -1;
    return nullptr;
}

// ponytail: one log line per second with the time each stage of the decode thread took;
// remove once the player is replaced (FP18).
struct StageTimes {
    u64 read{}, decode{}, scale{}, audio{}, wait{};
    int shown{}, dropped{}, late{};
    u64 since{armGetSystemTick()};

    static u64 Now() { return armGetSystemTick(); }
    static double Ms(u64 ticks) { return armTicksToNs(ticks) / 1e6; }

    void Report(double clock) {
        const auto now = Now();
        const auto span = now - since;
        if (armTicksToNs(span) < 1'000'000'000ULL) {
            return;
        }
        log_write("[video] t=%.1f read %.0f decode %.0f scale %.0f audio %.0f wait %.0f ms/s, frames %d dropped %d late %d\n",
            clock, Ms(read), Ms(decode), Ms(scale), Ms(audio), Ms(wait), shown, dropped, late);
        *this = {};
    }
};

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
        std::make_pair(Button::A, Action{"Pause"_i18n, [this, osd](){ m_paused = !m_paused; osd(); }}),
        std::make_pair(Button::B, Action{"Back"_i18n, [this](){ SetPop(); }}),
        std::make_pair(Button::LEFT, Action{[this, osd](){ m_seek -= SEEK_STEP; osd(); }}),
        std::make_pair(Button::RIGHT, Action{[this, osd](){ m_seek += SEEK_STEP; osd(); }})
    );

    osd();
    App::SetAutoSleepDisabled(true);
    if (R_SUCCEEDED(threadCreate(&m_thread, [](void* p){ static_cast<Menu*>(p)->ThreadLoop(); }, this, nullptr, 1024*512, 0x2C, -2))) {
        m_thread_running = R_SUCCEEDED(threadStart(&m_thread));
        if (!m_thread_running) {
            threadClose(&m_thread);
        }
    }
}

Menu::~Menu() {
    if (m_thread_running) {
        m_quit = true;
        threadWaitForExit(&m_thread);
        threadClose(&m_thread);
    }
    if (m_image) {
        nvgDeleteImage(App::GetVg(), m_image);
    }
    App::SetAutoSleepDisabled(false);
}

void Menu::ThreadLoop() {
    Decode();
    m_eof = true;
}

void Menu::Decode() {
    const auto fail = [this](const char* what){
        log_write("[video] %s: %s\n", what, m_path.s);
        SCOPED_MUTEX(&m_mutex);
        m_error = what;
    };

    AVFormatContext* format{};
    if (avformat_open_input(&format, m_path.s, nullptr, nullptr) < 0) {
        return fail("cannot open");
    }
    ON_SCOPE_EXIT(avformat_close_input(&format));
    if (avformat_find_stream_info(format, nullptr) < 0) {
        return fail("unknown format");
    }

    int video_index, audio_index;
    auto video = OpenCodec(format, AVMEDIA_TYPE_VIDEO, video_index);
    ON_SCOPE_EXIT(avcodec_free_context(&video));
    auto audio = OpenCodec(format, AVMEDIA_TYPE_AUDIO, audio_index);
    ON_SCOPE_EXIT(avcodec_free_context(&audio));
    if (!video) {
        return fail("no video this build can decode");
    }
    log_write("[video] %s %dx%d %s threads %d type %d, audio %s %d Hz\n", video->codec->name, video->width, video->height,
        av_get_pix_fmt_name(video->pix_fmt) ? av_get_pix_fmt_name(video->pix_fmt) : "?", video->thread_count, video->active_thread_type,
        audio ? audio->codec->name : "none", audio ? audio->sample_rate : 0);

    auto output = std::make_unique<Audio>();
    SwrContext* resample{};
    ON_SCOPE_EXIT(swr_free(&resample));
    if (audio && output->Open()) {
        const AVChannelLayout stereo = AV_CHANNEL_LAYOUT_STEREO;
        if (swr_alloc_set_opts2(&resample, &stereo, AV_SAMPLE_FMT_S16, output->rate, &audio->ch_layout, audio->sample_fmt, audio->sample_rate, 0, nullptr) < 0 || swr_init(resample) < 0) {
            swr_free(&resample);
        }
    }

    SwsContext* scale{};
    ON_SCOPE_EXIT(sws_freeContext(scale));
    auto packet = av_packet_alloc();
    auto frame = av_frame_alloc();
    ON_SCOPE_EXIT(av_packet_free(&packet); av_frame_free(&frame));
    std::vector<u8> pcm;

    const auto origin = format->start_time != AV_NOPTS_VALUE ? format->start_time / static_cast<double>(AV_TIME_BASE) : 0.0;
    if (format->duration > 0) {
        m_duration = format->duration / static_cast<double>(AV_TIME_BASE);
    }
    const auto time_of = [&](int stream){
        const auto pts = frame->best_effort_timestamp;
        return pts == AV_NOPTS_VALUE ? 0.0 : pts * av_q2d(format->streams[stream]->time_base) - origin;
    };
    double skip_until{}; // after a jump: from the key frame up to the target nothing is shown.
    bool draining{};
    int dropped{};
    bool need_picture{true};
    StageTimes stage;

    while (!m_quit) {
        stage.Report(m_clock);
        if (const auto jump = m_seek.exchange(0)) {
            skip_until = std::max(m_clock.load() + jump, 0.0);
            if (av_seek_frame(format, -1, static_cast<int64_t>((skip_until + origin) * AV_TIME_BASE), AVSEEK_FLAG_BACKWARD) >= 0) {
                avcodec_flush_buffers(video);
                if (audio) {
                    avcodec_flush_buffers(audio);
                }
                output->Flush();
                draining = false;
                m_eof = false;
                need_picture = true;
                SCOPED_MUTEX(&m_mutex);
                m_frames.clear();
                m_resync = true;
            }
        }

        output->Pause(m_paused);
        bool full;
        {
            SCOPED_MUTEX(&m_mutex);
            full = m_frames.size() >= FRAME_QUEUE;
        }
        // a jump while paused still needs one picture: the queue has room then.
        if (full) {
            const auto t = StageTimes::Now();
            svcSleepThread(5'000'000);
            stage.wait += StageTimes::Now() - t;
            continue;
        }

        AVCodecContext* codec{};
        if (!draining) {
            auto t = StageTimes::Now();
            const auto rc = av_read_frame(format, packet);
            stage.read += StageTimes::Now() - t;
            if (rc < 0) {
                draining = true;
                avcodec_send_packet(video, nullptr);
                codec = video;
            } else {
                codec = packet->stream_index == video_index ? video : packet->stream_index == audio_index ? audio : nullptr;
                if (codec) {
                    t = StageTimes::Now();
                    avcodec_send_packet(codec, packet);
                    stage.decode += StageTimes::Now() - t;
                }
                av_packet_unref(packet);
            }
        } else {
            // the end: stay for a jump back.
            m_eof = true;
            svcSleepThread(20'000'000);
            continue;
        }

        if (!codec) {
            continue;
        }

        const auto receive = [&]{
            const auto t = StageTimes::Now();
            const auto rc = avcodec_receive_frame(codec, frame);
            stage.decode += StageTimes::Now() - t;
            return rc;
        };
        while (!m_quit && receive() >= 0) {
            ON_SCOPE_EXIT(av_frame_unref(frame));

            if (codec == audio) {
                // paused: sound would block here before the picture of a jump is decoded.
                if (!resample || time_of(audio_index) < skip_until || (m_paused && need_picture)) {
                    continue;
                }
                const auto samples = swr_get_out_samples(resample, frame->nb_samples);
                if (samples <= 0) {
                    continue;
                }
                const auto t = StageTimes::Now();
                pcm.resize(samples * 4);
                u8* out = pcm.data();
                const auto got = swr_convert(resample, &out, samples, const_cast<const u8**>(frame->extended_data), frame->nb_samples);
                if (got > 0) {
                    output->Write(pcm.data(), got * 4, time_of(audio_index), m_quit, m_seek, m_paused, m_clock);
                }
                stage.audio += StageTimes::Now() - t;
                continue;
            }

            const auto time = time_of(video_index);
            // before the target of a jump.
            if (time < skip_until) {
                continue;
            }
            // too late to be shown is not worth converting, but a decoder slower than
            // the file must still show a picture now and then.
            if (!m_paused && time < m_clock - 0.2) {
                stage.late++;
                if (++dropped < 8) {
                    stage.dropped++;
                    continue;
                }
            }
            dropped = 0;

            const auto aspect = frame->sample_aspect_ratio.num > 0 ? av_q2d(frame->sample_aspect_ratio) : 1.0;
            const auto shown_w = frame->width * aspect;
            const auto fit = std::min({1.0, SCREEN_WIDTH / shown_w, SCREEN_HEIGHT / static_cast<double>(frame->height)});
            const auto w = std::max(2, static_cast<int>(shown_w * fit) & ~1);
            const auto h = std::max(2, static_cast<int>(frame->height * fit) & ~1);
            scale = sws_getCachedContext(scale, frame->width, frame->height, static_cast<AVPixelFormat>(frame->format), w, h, AV_PIX_FMT_RGBA, SWS_FAST_BILINEAR, nullptr, nullptr, nullptr);
            if (!scale) {
                return fail("unsupported picture format");
            }

            auto t = StageTimes::Now();
            Frame out{time, std::vector<u8>(static_cast<size_t>(w) * h * 4)};
            u8* planes[4]{out.rgba.data()};
            const int strides[4]{w * 4};
            sws_scale(scale, frame->data, frame->linesize, 0, frame->height, planes, strides);
            stage.scale += StageTimes::Now() - t;
            stage.shown++;

            // one packet may give several frames: wait for room.
            t = StageTimes::Now();
            ON_SCOPE_EXIT(stage.wait += StageTimes::Now() - t);
            while (!m_quit && !m_seek) {
                {
                    SCOPED_MUTEX(&m_mutex);
                    if (m_frames.size() < FRAME_QUEUE) {
                        m_width = w;
                        m_height = h;
                        m_frames.emplace_back(std::move(out));
                        need_picture = false;
                        break;
                    }
                }
                svcSleepThread(5'000'000);
            }
        }
    }
}

void Menu::Update(Controller* controller, TouchInfo* touch) {
    MenuBase::Update(controller, touch);

    // the clock is the console's; it starts with the first picture.
    const auto now = armGetSystemTick();
    if (!m_paused && m_tick) {
        SCOPED_MUTEX(&m_mutex);
        if (!m_resync) {
            m_clock = m_clock + armTicksToNs(now - m_tick) / 1e9;
        }
    }
    m_tick = now;

    bool drained;
    {
        SCOPED_MUTEX(&m_mutex);
        drained = m_frames.empty() && m_error.empty();
    }
    if (drained && m_eof && !m_resync) {
        SetPop();
    }
}

void Menu::Draw(NVGcontext* vg, Theme* theme) {
    frame_pacing::MarkActive(); // video plays at its own rate: never below 60 fps
    gfx::drawRect(vg, 0.f, 0.f, SCREEN_WIDTH, SCREEN_HEIGHT, nvgRGB(0, 0, 0));

    Frame show{-1, {}};
    int w{}, h{};
    std::string error;
    {
        SCOPED_MUTEX(&m_mutex);
        if (m_resync && !m_frames.empty()) {
            m_clock = m_frames.front().time;
            m_resync = false;
        }
        while (!m_frames.empty() && m_frames.front().time <= m_clock) {
            show = std::move(m_frames.front());
            m_frames.pop_front();
        }
        w = m_width;
        h = m_height;
        error = m_error;
    }

    if (!show.rgba.empty() && show.rgba.size() == static_cast<size_t>(w) * h * 4) {
        if (!m_image || w != m_image_w || h != m_image_h) {
            if (m_image) {
                nvgDeleteImage(vg, m_image);
            }
            m_image = nvgCreateImageRGBA(vg, w, h, 0, show.rgba.data());
            m_image_w = w;
            m_image_h = h;
        } else {
            nvgUpdateImage(vg, m_image, show.rgba.data());
        }
    }

    const auto centre = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE;
    if (m_image) {
        const auto scale = std::min(SCREEN_WIDTH / static_cast<float>(m_image_w), SCREEN_HEIGHT / static_cast<float>(m_image_h));
        const auto dw = m_image_w * scale, dh = m_image_h * scale;
        gfx::drawImage(vg, (SCREEN_WIDTH - dw) / 2, (SCREEN_HEIGHT - dh) / 2, dw, dh, m_image);
    }

    if (!error.empty() || !m_thread_running) {
        gfx::drawTextArgs(vg, SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f, 28.f, centre, nvgRGB(255, 255, 255), "%s", "Cannot play this file"_i18n.c_str());
    } else if (m_paused || armGetSystemTick() < m_osd_until) {
        constexpr float x = 80.f, width = 1120.f, y = 660.f;
        const double position = m_clock, duration = m_duration;
        const auto done = duration > 0 ? static_cast<float>(std::clamp(position / duration, 0.0, 1.0)) : 0.f;
        gfx::drawRect(vg, 0.f, 620.f, SCREEN_WIDTH, 100.f, nvgRGBA(0, 0, 0, 160));
        gfx::drawRect(vg, x, y, width, 8.f, nvgRGB(90, 90, 90), 4.f);
        gfx::drawRect(vg, x, y, width * done, 8.f, theme->GetColour(ThemeEntryID_TEXT_SELECTED), 4.f);
        gfx::drawTextArgs(vg, x, y + 30.f, 22.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, nvgRGB(255, 255, 255), "%s", FormatTime(position).c_str());
        gfx::drawTextArgs(vg, x + width, y + 30.f, 22.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, nvgRGB(255, 255, 255), "%s", FormatTime(duration).c_str());
    }
}

} // namespace sphaira::ui::menu::video
