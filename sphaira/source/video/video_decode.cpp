// The audio and the video thread of the player (see video_engine.hpp).

#include "video_engine.hpp"
#include "video_audio.hpp"
#include "defines.hpp"
#include "log.hpp"

#include <cmath>
#include <memory>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libavutil/display.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}

namespace sphaira::video {
namespace {

#ifdef __SWITCH2__
// ponytail: 8 decoded frames of up to 3.6 MB; the queue of packets is the real buffer.
constexpr size_t FRAME_QUEUE = 8;
constexpr int MAX_W = 1280, MAX_H = 720;
#endif

void ApplyVolume(u8* pcm, size_t samples, int percent) {
    if (percent == 100) {
        return;
    }
    auto p = reinterpret_cast<s16*>(pcm);
    for (size_t i = 0; i < samples; i++) {
        p[i] = static_cast<s16>(std::clamp(p[i] * percent / 100, -32768, 32767));
    }
}

} // namespace

auto GetRotation(const AVStream* stream) -> int {
    const auto parameters = stream->codecpar;
    const auto data = av_packet_side_data_get(parameters->coded_side_data, parameters->nb_coded_side_data, AV_PKT_DATA_DISPLAYMATRIX);
    if (!data || data->size < sizeof(int32_t) * 9) {
        return 0;
    }
    // the matrix turns counterclockwise.
    const auto angle = -av_display_rotation_get(reinterpret_cast<const int32_t*>(data->data));
    return std::isnan(angle) ? 0 : ((static_cast<int>(std::lrint(angle / 90.0)) % 4 + 4) % 4) * 90;
}

void Engine::AudioLoop() {
    while (!m_opened && !m_failed && !m_quit) {
        svcSleepThread(10'000'000);
    }
    if (!m_opened || m_quit || m_audio_stream < 0) {
        return;
    }

    auto out = std::make_unique<Audio>();
    if (!out->Open()) {
        log_write("[video] no audio output\n");
        m_audio_active = false;
        m_audio_done = true;
        return;
    }

    int serial{};
    const AudioHost host{
        [&]{ return m_quit || m_aq.serial != serial; },
        [&]{ return m_paused.load(); },
        [&](double heard){ AudioSync(heard, serial); },
    };

    AVCodecContext* codec{};
    SwrContext* swr{};
    auto frame = av_frame_alloc();
    ON_SCOPE_EXIT(avcodec_free_context(&codec); swr_free(&swr); av_frame_free(&frame));
    std::vector<u8> pcm;
    int cur_stream = -1;
    // what the resampler was made for
    int swr_format = -1, swr_rate = 0, swr_channels = 0;
    double swr_speed = 0;
    const AVChannelLayout stereo = AV_CHANNEL_LAYOUT_STEREO;

    while (!m_quit) {
        const bool eof = m_demux_eof; // before the pop: eof then empty means nothing more comes
        PacketQueue::Item item;
        if (!m_aq.Pop(item)) {
            if (eof) {
                m_audio_done = true;
            }
            svcSleepThread(5'000'000);
            continue;
        }
        m_audio_done = false;
        ON_SCOPE_EXIT(av_packet_free(&item.pkt));

        if (item.serial != serial) {
            serial = item.serial;
            if (codec) {
                avcodec_flush_buffers(codec);
            }
            out->Flush();
        }
        if (item.pkt->stream_index != cur_stream) {
            avcodec_free_context(&codec);
            swr_format = -1;
            cur_stream = item.pkt->stream_index;
            const auto par = m_format->streams[cur_stream]->codecpar;
            const auto decoder = avcodec_find_decoder(par->codec_id);
            codec = decoder ? avcodec_alloc_context3(decoder) : nullptr;
            if (!codec || avcodec_parameters_to_context(codec, par) < 0 || avcodec_open2(codec, decoder, nullptr) < 0) {
                log_write("[video] cannot decode audio stream %d\n", cur_stream);
                avcodec_free_context(&codec);
            }
        }
        if (!codec || avcodec_send_packet(codec, item.pkt) < 0) {
            continue;
        }

        const auto tb = av_q2d(m_format->streams[cur_stream]->time_base);
        while (!m_quit && serial == m_aq.serial && avcodec_receive_frame(codec, frame) >= 0) {
            ON_SCOPE_EXIT(av_frame_unref(frame));
            const auto time = frame->best_effort_timestamp == AV_NOPTS_VALUE ? 0.0 : frame->best_effort_timestamp * tb - m_origin;
            if (time < m_skip_until) {
                continue;
            }

            const auto speed = m_speed.load();
            if (!swr || swr_format != frame->format || swr_rate != frame->sample_rate || swr_channels != frame->ch_layout.nb_channels || swr_speed != speed) {
                swr_free(&swr);
                AVChannelLayout in{};
                av_channel_layout_copy(&in, &frame->ch_layout);
                if (in.order == AV_CHANNEL_ORDER_UNSPEC) {
                    av_channel_layout_default(&in, in.nb_channels);
                }
                // the speed is a faster input rate: the pitch moves with it.
                const int in_rate = std::max(8000, static_cast<int>(std::lround(frame->sample_rate * speed)));
                if (swr_alloc_set_opts2(&swr, &stereo, AV_SAMPLE_FMT_S16, out->rate, &in, static_cast<AVSampleFormat>(frame->format), in_rate, 0, nullptr) < 0 || swr_init(swr) < 0) {
                    swr_free(&swr);
                }
                av_channel_layout_uninit(&in);
                swr_format = frame->format;
                swr_rate = frame->sample_rate;
                swr_channels = frame->ch_layout.nb_channels;
                swr_speed = speed;
                if (!swr) {
                    continue;
                }
            }

            const auto samples = swr_get_out_samples(swr, frame->nb_samples);
            if (samples <= 0) {
                continue;
            }
            const auto t0 = armGetSystemTick();
            pcm.resize(static_cast<size_t>(samples) * 4);
            u8* dst = pcm.data();
            const auto got = swr_convert(swr, &dst, samples, const_cast<const u8**>(frame->extended_data), frame->nb_samples);
            if (got > 0) {
                ApplyVolume(pcm.data(), static_cast<size_t>(got) * 2, m_volume);
                // paused after a jump: the picture sets the clock, not the sound.
                if (m_resync && !m_paused) {
                    AudioSync(time, serial);
                }
                out->Write(pcm.data(), static_cast<size_t>(got) * 4, time, speed, host);
            }
            m_t_audio += armGetSystemTick() - t0;
        }
    }
}

// the menu takes frames when their time has come: wait for room.
void Engine::PushFrame(Frame& frame, size_t limit, int serial) {
    const auto t0 = armGetSystemTick();
    ON_SCOPE_EXIT(m_t_wait += armGetSystemTick() - t0);
    while (!m_quit && serial == m_vq.serial) {
        {
            SCOPED_MUTEX(&m_mutex);
            if (m_frames.size() < limit) {
                m_frames.push_back(std::move(frame));
                return;
            }
        }
        svcSleepThread(5'000'000);
    }
}

#ifdef __SWITCH2__
void Engine::Recycle(std::vector<u8>&& buffer) {
    SCOPED_MUTEX(&m_mutex);
    if (m_spare.size() < 2) {
        m_spare.push_back(std::move(buffer));
    }
}

auto Engine::TakeBuffer() -> std::vector<u8> {
    SCOPED_MUTEX(&m_mutex);
    if (m_spare.empty()) {
        return {};
    }
    auto buffer = std::move(m_spare.back());
    m_spare.pop_back();
    return buffer;
}
#endif

void Engine::VideoLoop() {
    while (!m_opened && !m_failed && !m_quit) {
        svcSleepThread(10'000'000);
    }
#ifdef __SWITCH2__
    if (!m_opened || m_quit || (!m_vcodec && !m_hw_on)) {
#else
    if (!m_opened || m_quit || !m_vcodec) {
#endif
        return;
    }

    int serial{};
    bool wait_flush{};     // the decoder was changed: the packets up to the seek are not for it
#ifdef __SWITCH2__
    if (m_hw_on) {
        if (!HardwareLoop(serial)) {
            return;
        }
        wait_flush = true; // the hardware gave up: the CPU decoder goes on from here
    }
    SwsContext* sws{};
    ON_SCOPE_EXIT(sws_freeContext(sws));
    const auto rotation = GetRotation(m_format->streams[m_video_index]);
#else
    int bad_pictures{};    // Make() failed this many times in a row
#endif
    auto frame = av_frame_alloc();
    ON_SCOPE_EXIT(av_frame_free(&frame));
    const auto tb = av_q2d(m_format->streams[m_video_index]->time_base);
    int late_run{};
    bool drained{};

    // everything the decoder has ready; false when the file cannot be shown at all.
    const auto deliver = [&]{
        while (!m_quit && serial == m_vq.serial) {
            auto t0 = armGetSystemTick();
            const auto rc = avcodec_receive_frame(m_vcodec, frame);
            m_t_decode += armGetSystemTick() - t0;
            if (rc < 0) {
#ifndef __SWITCH2__
                if (rc != AVERROR(EAGAIN) && rc != AVERROR_EOF) {
                    m_gpu.Failed();
                }
#endif
                break;
            }
            ON_SCOPE_EXIT(av_frame_unref(frame));
#ifndef __SWITCH2__
            m_gpu.Worked();
#endif

            const auto time = frame->best_effort_timestamp == AV_NOPTS_VALUE ? 0.0 : frame->best_effort_timestamp * tb - m_origin;
            if (time < m_skip_until) {
                continue; // between the key frame and the target of a jump
            }
            // too late to be shown is not worth converting, but a decoder slower than
            // the file must still show a picture now and then.
            if (!m_paused && time < Clock() - 0.2) {
                m_late++;
                if (++late_run < 8) {
                    m_dropped++;
                    continue;
                }
            }
            late_run = 0;

#ifndef __SWITCH2__
            // a software decoder that falls behind does less: no loop filter, then only the frames that others need.
            if (!m_gpu.Hardware()) {
                const auto lag = Clock() - time;
                m_vcodec->skip_loop_filter = lag > 0.1 ? AVDISCARD_ALL : AVDISCARD_DEFAULT;
                m_vcodec->skip_frame = lag > 0.4 ? AVDISCARD_NONREF : AVDISCARD_DEFAULT;
            }

            t0 = armGetSystemTick();
            Frame out{time, 0, 0, serial};
            if (!m_gpu.Make(frame, m_format->streams[m_video_index], m_format, out.gpu)) {
                log_write("[video] cannot show a picture of format %d\n", frame->format);
                if (++bad_pictures >= 30) {
                    Fail("unsupported picture format");
                    return;
                }
                continue;
            }
            bad_pictures = 0;
            // the size to show: the pixel shape, and the turn of a phone video.
            out.w = std::max(2, static_cast<int>(out.gpu.width * out.gpu.pixel_aspect));
            out.h = static_cast<int>(out.gpu.height);
            if (out.gpu.rotation % 180) {
                std::swap(out.w, out.h);
            }
            m_t_scale += armGetSystemTick() - t0;
            m_shown++;
            const auto limit = GpuOut::Limit(out.gpu, m_applet);
#else
            const auto aspect = frame->sample_aspect_ratio.num > 0 ? av_q2d(frame->sample_aspect_ratio) : 1.0;
            const auto shown_w = frame->width * aspect;
            const auto fit = std::min({1.0, MAX_W / shown_w, MAX_H / static_cast<double>(frame->height)});
            const auto w = std::max(2, static_cast<int>(shown_w * fit) & ~1);
            const auto h = std::max(2, static_cast<int>(frame->height * fit) & ~1);
            sws = sws_getCachedContext(sws, frame->width, frame->height, static_cast<AVPixelFormat>(frame->format), w, h, AV_PIX_FMT_RGBA, SWS_FAST_BILINEAR, nullptr, nullptr, nullptr);
            if (!sws) {
                Fail("unsupported picture format");
                return;
            }
            // swscale takes every file for BT.601. Most files do not say what they are: the size tells, as on Switch 1.
            const int matrix = frame->colorspace != AVCOL_SPC_UNSPECIFIED ? frame->colorspace
                : frame->height >= 720 || frame->width >= 1280 ? SWS_CS_ITU709 : SWS_CS_ITU601;
            sws_setColorspaceDetails(sws, sws_getCoefficients(matrix), frame->color_range == AVCOL_RANGE_JPEG,
                sws_getCoefficients(SWS_CS_DEFAULT), 0, 0, 1 << 16, 1 << 16);

            t0 = armGetSystemTick();
            Frame out{time, w, h, serial, std::vector<u8>(static_cast<size_t>(w) * h * 4), rotation};
            u8* planes[4]{out.rgba.data()};
            const int strides[4]{w * 4};
            sws_scale(sws, frame->data, frame->linesize, 0, frame->height, planes, strides);
            m_t_scale += armGetSystemTick() - t0;
            m_shown++;
            const auto limit = FRAME_QUEUE;
#endif

            PushFrame(out, limit, serial);
        }
    };

#ifndef __SWITCH2__
    // the hardware cannot go on: the same file in software, from the key frame before where it is now.
    const auto fall_back = [&]{
        log_write("[video] hardware decoding failed, software from %.1f s\n", Clock());
        m_gpu.UseSoftware();
        avcodec_free_context(&m_vcodec);
        m_vcodec = m_gpu.OpenDecoder(m_format->streams[m_video_index], m_format);
        if (!m_vcodec) {
            Fail("no video this build can decode");
            return;
        }
        wait_flush = true;
        Seek(Clock(), true);
    };
#endif

    while (!m_quit && !m_failed) {
        const bool eof = m_demux_eof; // before the pop: eof then empty means nothing more comes
        PacketQueue::Item item;
        if (!m_vq.Pop(item)) {
            if (eof && !drained) {
                drained = true;
                avcodec_send_packet(m_vcodec, nullptr);
                deliver();
                m_video_done = true;
            }
            svcSleepThread(5'000'000);
            continue;
        }
        ON_SCOPE_EXIT(av_packet_free(&item.pkt));

        if (item.serial != serial) {
            serial = item.serial;
            avcodec_flush_buffers(m_vcodec);
            drained = false;
            late_run = 0;
            m_video_done = false;
            wait_flush = false;
        } else if (wait_flush) {
            // from before the seek that goes with the new decoder. If that seek failed (a source that cannot
            // seek) no new serial comes: the next key frame starts the software decoder instead.
            if (!(item.pkt->flags & AV_PKT_FLAG_KEY)) {
                continue;
            }
            wait_flush = false;
        }
        auto t0 = armGetSystemTick();
        const auto rc = avcodec_send_packet(m_vcodec, item.pkt);
        m_t_decode += armGetSystemTick() - t0;
#ifndef __SWITCH2__
        if (rc < 0 && rc != AVERROR(EAGAIN) && rc != AVERROR_EOF) {
            m_gpu.Failed();
        }
#endif
        if (rc >= 0 || rc == AVERROR(EAGAIN)) {
            deliver();
        }
#ifndef __SWITCH2__
        if (m_gpu.WantsSoftware()) {
            fall_back();
        }
#endif
    }
}

} // namespace sphaira::video
