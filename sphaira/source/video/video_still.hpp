#pragma once

// One still picture of a video or a music file: the cover inside it, or a frame. The CPU decodes it, so it works the
// same on both consoles and next to a running player.
// Only FFmpeg is used: tests/test_video_still.sh runs this on the PC.

#include "video_io.hpp"
#include "video_keyframe.hpp"

#include <algorithm>
#include <functional>
#include <vector>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
}

namespace sphaira::video {

struct Still {
    std::vector<uint8_t> rgba;
    int w{}, h{};
    bool failed{}; // the file could not be read this time (or stop() said so): asking again can help

    explicit operator bool() const { return !rgba.empty(); }
};

struct StillAsk {
    enum class Kind {
        Cover, // the cover inside the file, nothing else
        Thumb, // the cover, else the key frame near the tenth part of the film
        Frame, // the frame shown at `time`
    };
    const char* path{};
    Kind kind{};
    int max_side{};
    double time{};      // Frame: seconds from the start
    int max_pixels{};   // a video with larger frames is left alone (memory), 0: any
};

namespace detail {

struct StillFile {
    AVFormatContext* format{};
    AVIOContext* io{};
    AVCodecContext* codec{};
    AVFrame* frame{av_frame_alloc()};
    AVFrame* last{av_frame_alloc()};
    AVPacket* packet{av_packet_alloc()};

    StillFile() = default;
    StillFile(const StillFile&) = delete;
    ~StillFile() {
        avcodec_free_context(&codec);
        avformat_close_input(&format);
        CloseIo(io);
        av_frame_free(&frame);
        av_frame_free(&last);
        av_packet_free(&packet);
    }

    bool OpenCodec(const AVStream* stream, int threads) {
        avcodec_free_context(&codec);
        const auto decoder = avcodec_find_decoder(stream->codecpar->codec_id);
        codec = decoder ? avcodec_alloc_context3(decoder) : nullptr;
        if (!codec || avcodec_parameters_to_context(codec, stream->codecpar) < 0) {
            return false;
        }
        codec->pkt_timebase = stream->time_base;
        codec->thread_count = threads;
        return avcodec_open2(codec, decoder, nullptr) >= 0;
    }
};

// RGBA in the shape it is shown in: the shape of the pixels, the turn of a phone video, no side over max_side.
// ponytail: a HDR film gives a pale picture, the player's tone mapping is a GPU shader.
inline Still ToStill(AVFormatContext* format, AVStream* stream, AVFrame* frame, int rotation, int max_side) {
    if (frame->width <= 0 || frame->height <= 0) {
        return {};
    }
    const auto aspect = av_guess_sample_aspect_ratio(format, stream, frame);
    const double shown_w = frame->width * (aspect.num > 0 && aspect.den > 0 ? av_q2d(aspect) : 1.0);
    const double fit = std::min({1.0, max_side / shown_w, max_side / static_cast<double>(frame->height)});
    const int w = std::max(1, static_cast<int>(std::lround(shown_w * fit)));
    const int h = std::max(1, static_cast<int>(std::lround(frame->height * fit)));

    auto sws = sws_getContext(frame->width, frame->height, static_cast<AVPixelFormat>(frame->format), w, h, AV_PIX_FMT_RGBA,
        fit < 1.0 ? SWS_AREA : SWS_BICUBIC, nullptr, nullptr, nullptr);
    if (!sws) {
        return {};
    }
    // swscale takes every file for BT.601. Most files do not say what they are: the size tells, as in the player.
    const int matrix = frame->colorspace != AVCOL_SPC_UNSPECIFIED ? frame->colorspace
        : frame->height >= 720 || frame->width >= 1280 ? SWS_CS_ITU709 : SWS_CS_ITU601;
    sws_setColorspaceDetails(sws, sws_getCoefficients(matrix), frame->color_range == AVCOL_RANGE_JPEG,
        sws_getCoefficients(SWS_CS_DEFAULT), 0, 0, 1 << 16, 1 << 16);
    // swscale can write past the end of a row: rows of 64 bytes and some room behind the last one.
    const int stride = (w * 4 + 63) & ~63;
    std::vector<uint8_t> rows(static_cast<size_t>(stride) * h + 64);
    uint8_t* planes[4]{rows.data()};
    const int strides[4]{stride};
    const auto done = sws_scale(sws, frame->data, frame->linesize, 0, frame->height, planes, strides);
    sws_freeContext(sws);
    if (done <= 0) {
        return {};
    }

    Still out;
    const bool sideways = rotation % 180 != 0;
    out.w = sideways ? h : w;
    out.h = sideways ? w : h;
    out.rgba.resize(static_cast<size_t>(out.w) * out.h * 4);
    auto to = out.rgba.data();
    for (int y = 0; y < out.h; y++) {
        for (int x = 0; x < out.w; x++, to += 4) {
            const int from_x = rotation == 90 ? y : rotation == 180 ? w - 1 - x : rotation == 270 ? w - 1 - y : x;
            const int from_y = rotation == 90 ? h - 1 - x : rotation == 180 ? h - 1 - y : rotation == 270 ? x : y;
            std::memcpy(to, rows.data() + static_cast<size_t>(from_y) * stride + from_x * 4, 4);
        }
    }
    return out;
}

inline Still ReadAttached(StillFile& file, int max_side) {
    for (unsigned i = 0; i < file.format->nb_streams; i++) {
        const auto stream = file.format->streams[i];
        if (!(stream->disposition & AV_DISPOSITION_ATTACHED_PIC) || stream->attached_pic.size <= 0 || !file.OpenCodec(stream, 1)) {
            continue;
        }
        if (avcodec_send_packet(file.codec, &stream->attached_pic) < 0) {
            continue;
        }
        avcodec_send_packet(file.codec, nullptr);
        if (avcodec_receive_frame(file.codec, file.frame) < 0) {
            continue;
        }
        auto out = ToStill(file.format, stream, file.frame, 0, max_side);
        av_frame_unref(file.frame);
        if (out) {
            return out;
        }
    }
    return {};
}

} // namespace detail

inline Still ReadStill(const StillAsk& ask, const std::function<bool()>& stop) {
    using Kind = StillAsk::Kind;
    detail::StillFile file;
    Still failed;
    failed.failed = true;
    if (!file.frame || !file.last || !file.packet || !(file.format = avformat_alloc_context())) {
        return failed;
    }
    file.format->interrupt_callback = {[](void* p) -> int { return (*static_cast<const std::function<bool()>*>(p))() ? 1 : 0; },
        const_cast<std::function<bool()>*>(&stop)};
    if (NeedsIo(ask.path)) {
        file.io = OpenIo(ask.path);
        if (!file.io) {
            return failed;
        }
        file.format->pb = file.io;
        file.format->flags |= AVFMT_FLAG_CUSTOM_IO;
    }
    if (const auto rc = avformat_open_input(&file.format, ask.path, nullptr, nullptr); rc < 0) {
        Still out; // the name says video, the content does not
        out.failed = rc != AVERROR_INVALIDDATA || stop();
        return out;
    }
    if (ask.kind != Kind::Frame) {
        // the demuxers have it after the open already.
        if (auto cover = detail::ReadAttached(file, ask.max_side)) {
            return cover;
        }
        if (ask.kind == Kind::Cover) {
            return {};
        }
    }

    if (avformat_find_stream_info(file.format, nullptr) < 0) {
        return stop() ? failed : Still{};
    }
    const int video = av_find_best_stream(file.format, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
    if (video < 0 || (file.format->streams[video]->disposition & AV_DISPOSITION_ATTACHED_PIC)) {
        return {};
    }
    const auto stream = file.format->streams[video];
    if (ask.max_pixels > 0 && static_cast<int64_t>(stream->codecpar->width) * stream->codecpar->height > ask.max_pixels) {
        return {};
    }
    const bool exact = ask.kind == Kind::Frame;
    if (!file.OpenCodec(stream, exact ? 3 : 1)) {
        return {};
    }

    const double origin = file.format->start_time != AV_NOPTS_VALUE ? file.format->start_time / static_cast<double>(AV_TIME_BASE) : 0.0;
    const double duration = file.format->duration > 0 ? file.format->duration / static_cast<double>(AV_TIME_BASE) : 0.0;
    const double target = !exact ? duration / 10.0 : duration > 0 ? std::clamp(ask.time, 0.0, duration) : std::max(ask.time, 0.0);
    Packets packets;
    if (HasNoIndex(file.format)) {
        ReadFromKeyFrame({file.format, video, origin, target, false, 24 << 20}, packets, stop);
    } else if (target > 0) {
        av_seek_frame(file.format, -1, static_cast<int64_t>((target + origin) * AV_TIME_BASE), AVSEEK_FLAG_BACKWARD);
    }

    const auto tb = av_q2d(stream->time_base);
    const auto finish = [&](AVFrame* frame) { return detail::ToStill(file.format, stream, frame, RotationOf(stream), ask.max_side); };
    size_t next = 0;
    int64_t read = 0;
    bool have_last = false, end = false;
    while (!stop()) {
        if (!end) {
            av_packet_unref(file.packet);
            if (next < packets.list.size()) {
                av_packet_move_ref(file.packet, packets.list[next++]);
            } else if (const auto rc = av_read_frame(file.format, file.packet); rc == AVERROR(EAGAIN)) {
                continue;
            } else if (rc < 0) {
                end = true;
            }
            read += end ? 0 : file.packet->size;
            if (!end && file.packet->stream_index != video) {
                continue;
            }
            if (!exact && read > (64 << 20)) {
                break; // nothing the decoder can start with
            }
            avcodec_send_packet(file.codec, end ? nullptr : file.packet); // a broken packet: the next one can be good
        }
        int rc;
        while ((rc = avcodec_receive_frame(file.codec, file.frame)) >= 0) {
            const auto time = file.frame->best_effort_timestamp == AV_NOPTS_VALUE ? target : file.frame->best_effort_timestamp * tb - origin;
            if (!exact || time >= target - 0.001) {
                return finish(file.frame);
            }
            av_frame_unref(file.last);
            av_frame_move_ref(file.last, file.frame);
            have_last = true;
        }
        if (end && rc != AVERROR(EAGAIN)) {
            return have_last ? finish(file.last) : Still{}; // the time is behind the last frame
        }
    }
    return stop() ? failed : Still{};
}

} // namespace sphaira::video
