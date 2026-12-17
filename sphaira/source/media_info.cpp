#include "media_info.hpp"

#ifdef __SWITCH2__
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/dict.h>
#include <libavutil/rational.h>
}
#include <cstdio>

namespace sphaira::media {

namespace {

auto Fmt(const char* f, auto... args) -> std::string {
    char buf[96];
    snprintf(buf, sizeof(buf), f, args...);
    return buf;
}

} // namespace

auto Probe(const char* path) -> Info {
    Info info;
    AVDictionary* opts{};
    av_dict_set(&opts, "probesize", "5000000", 0);
    av_dict_set(&opts, "analyzeduration", "5000000", 0); // microseconds

    AVFormatContext* fmt{};
    const int rc = avformat_open_input(&fmt, path, nullptr, &opts);
    av_dict_free(&opts);
    if (rc < 0) {
        return info;
    }
    if (avformat_find_stream_info(fmt, nullptr) < 0) {
        avformat_close_input(&fmt);
        return info;
    }

    info.container = fmt->iformat && fmt->iformat->name ? fmt->iformat->name : "?";
    if (fmt->duration > 0) {
        const long long s = fmt->duration / AV_TIME_BASE;
        info.duration = s >= 3600 ? Fmt("%lld:%02lld:%02lld", s / 3600, s / 60 % 60, s % 60) : Fmt("%lld:%02lld", s / 60, s % 60);
    }
    if (fmt->bit_rate > 0) {
        info.bitrate = fmt->bit_rate >= 1000000 ? Fmt("%.1f Mb/s", fmt->bit_rate / 1e6) : Fmt("%lld kb/s", (long long)(fmt->bit_rate / 1000));
    }

    for (unsigned i = 0; i < fmt->nb_streams; i++) {
        const auto* st = fmt->streams[i];
        const auto* par = st->codecpar;
        std::string codec = avcodec_get_name(par->codec_id);
        if (par->codec_type == AVMEDIA_TYPE_VIDEO) {
            if (const char* profile = avcodec_profile_name(par->codec_id, par->profile)) {
                codec += std::string(" (") + profile + ")";
            }
            std::string s = codec + Fmt(" %dx%d", par->width, par->height);
            const auto fr = av_guess_frame_rate(fmt, const_cast<AVStream*>(st), nullptr);
            if (fr.num > 0 && fr.den > 0) {
                s += Fmt(" %.2f fps", av_q2d(fr));
            }
            info.video.push_back(std::move(s));
        } else if (par->codec_type == AVMEDIA_TYPE_AUDIO) {
            std::string s = codec + Fmt(" %d Hz %d ch", par->sample_rate, par->ch_layout.nb_channels);
            if (const auto* lang = av_dict_get(st->metadata, "language", nullptr, 0)) {
                s += std::string(" ") + lang->value;
            }
            info.audio.push_back(std::move(s));
        } else if (par->codec_type == AVMEDIA_TYPE_SUBTITLE) {
            info.subtitles++;
        }
    }

    avformat_close_input(&fmt);
    return info;
}

} // namespace sphaira::media

#else

namespace sphaira::media {

auto Probe(const char*) -> Info { return {}; }

} // namespace sphaira::media

#endif
