#pragma once

// A jump in .ts, .m2ts, .mpg and .vob files. They have no list of key frames: FFmpeg lands on any frame, and the
// picture stands still until the next key frame. So the key frame is looked for here.
// Only FFmpeg is used: tests/test_video_keyframe.sh runs this on the PC.

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

extern "C" {
#include <libavformat/avformat.h>
}

namespace sphaira::video {

struct Packets {
    std::vector<AVPacket*> list;

    ~Packets() { Clear(); }
    void Clear() {
        for (auto& packet : list) {
            av_packet_free(&packet);
        }
        list.clear();
    }
};

inline bool HasNoIndex(const AVFormatContext* format) {
    return !std::strcmp(format->iformat->name, "mpegts") || !std::strcmp(format->iformat->name, "mpeg");
}

struct KeyFrameSearch {
    AVFormatContext* format{};
    int video{};         // stream
    double origin{};     // the time of the file at its start, seconds
    double target{};     // seconds from the start
    bool forward{};      // the first key frame from the target on, if there is one. Else the last one up to it.
    int64_t max_bytes{}; // of the packets to keep. The demuxer gives the rest.
};

// Reads the packets from the key frame on, up to the target. The demuxer stands behind them after that.
// Returns the time of the key frame, NAN if there is none (or if stop() says so).
template <typename Stop>
double ReadFromKeyFrame(const KeyFrameSearch& s, Packets& out, Stop&& stop) {
    const auto tb = av_q2d(s.format->streams[s.video]->time_base);
    int64_t total = 0; // of all scans: a file with broken times is not read to its end

    const auto scan = [&](double from, bool after) -> double {
        // a jump by time to the start of a file can land behind its first key frame.
        if (from <= 0) {
            av_seek_frame(s.format, -1, 0, AVSEEK_FLAG_BYTE);
        } else {
            const auto ts = static_cast<int64_t>((from + s.origin) * AV_TIME_BASE);
            if (avformat_seek_file(s.format, -1, INT64_MIN, ts, ts, 0) < 0) {
                av_seek_frame(s.format, -1, ts, AVSEEK_FLAG_BACKWARD);
            }
        }
        out.Clear();
        double found = NAN, time = from;
        int64_t kept = 0;
        while (total < 256 * 1024 * 1024 && !stop()) {
            auto packet = av_packet_alloc();
            const auto rc = packet ? av_read_frame(s.format, packet) : AVERROR(ENOMEM);
            if (rc < 0) {
                av_packet_free(&packet);
                if (rc == AVERROR(EAGAIN)) {
                    continue;
                }
                break;
            }
            total += packet->size;
            bool done = false;
            if (packet->stream_index == s.video) {
                const auto ts = packet->pts != AV_NOPTS_VALUE ? packet->pts : packet->dts;
                if (ts != AV_NOPTS_VALUE) { // else the time of the frame before it
                    time = ts * tb - s.origin;
                }
                const bool past = after ? time >= s.target : time > s.target;
                if ((packet->flags & AV_PKT_FLAG_KEY) && past == after) {
                    out.Clear();
                    kept = 0;
                    found = time;
                }
                done = past && (!after || !std::isnan(found));
            }
            if (std::isnan(found)) {
                av_packet_free(&packet);
            } else {
                kept += packet->size;
                out.list.push_back(packet);
            }
            if (done || kept >= s.max_bytes) {
                break;
            }
        }
        return found;
    };

    if (s.forward) {
        if (const auto found = scan(s.target, true); !std::isnan(found)) {
            return found;
        }
    }
    // most files have a key frame each second or two.
    for (const auto margin : {2.0, 12.0, 40.0}) {
        if (const auto found = scan(s.target - margin, false); !std::isnan(found)) {
            return found;
        }
        if (s.target <= margin) {
            return scan(0, true); // the file starts with other frames
        }
    }
    return NAN;
}

} // namespace sphaira::video
