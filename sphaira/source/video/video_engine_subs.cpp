// The subtitle part of the engine: text subtitles from the container and .srt files next to the video.

#include "video_engine.hpp"
#include "defines.hpp"
#include "log.hpp"

#include <dirent.h>

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
}

namespace sphaira::video {

// movie.srt, movie.en.srt, ... next to the video.
void Engine::LoadExternalSubs() {
    const auto slash = m_path.find_last_of('/');
    const auto dir = slash == std::string::npos ? std::string{"."} : m_path.substr(0, slash + 1);
    const auto name = slash == std::string::npos ? m_path : m_path.substr(slash + 1);
    const auto stem = name.substr(0, name.find_last_of('.'));
    const auto handle = opendir(dir.c_str());
    if (!handle) {
        return;
    }
    int count = 0;
    while (const auto entry = readdir(handle)) {
        const std::string file = entry->d_name;
        if (count >= 8 || file.size() < stem.size() + 4 || file.compare(0, stem.size(), stem) != 0) {
            continue;
        }
        auto ext = file.substr(file.size() - 4);
        for (auto& c : ext) {
            c = std::tolower(static_cast<unsigned char>(c));
        }
        if (ext != ".srt") {
            continue;
        }
        std::string data;
        if (const auto f = std::fopen((dir + file).c_str(), "rb")) {
            char buf[4096];
            size_t got;
            while (data.size() < (4u << 20) && (got = std::fread(buf, 1, sizeof(buf), f)) > 0) {
                data.append(buf, got);
            }
            std::fclose(f);
        }
        auto cues = ParseSrt(data);
        if (!cues.empty()) {
            const int id = EXTERNAL_BASE + count++;
            SCOPED_MUTEX(&m_mutex);
            m_cues[id] = std::move(cues);
            m_sub_tracks.push_back({id, file});
        }
    }
    closedir(handle);
}

void Engine::HandleSubPacket(AVPacket* packet, int stream, double base) {
    AVSubtitle sub{};
    int got = 0;
    const auto tb = av_q2d(m_format->streams[stream]->time_base);
    if (avcodec_decode_subtitle2(m_sub_decoders[stream], &sub, &got, packet) < 0 || !got) {
        return;
    }
    const auto start = base + sub.start_display_time / 1000.0;
    double end = start + 4.0;
    if (sub.end_display_time && sub.end_display_time != UINT32_MAX) {
        end = base + sub.end_display_time / 1000.0;
    } else if (packet->duration > 0) {
        end = start + packet->duration * tb;
    }
    std::string text;
    for (unsigned i = 0; i < sub.num_rects; i++) {
        const auto r = sub.rects[i];
        if (r->type == SUBTITLE_ASS && r->ass) {
            text += AssEventText(r->ass) + "\n";
        } else if (r->type == SUBTITLE_TEXT && r->text) {
            text += StripMarkup(r->text) + "\n";
        }
    }
    avsubtitle_free(&sub);
    while (!text.empty() && text.back() == '\n') {
        text.pop_back();
    }
    if (!text.empty() && end > start) {
        SCOPED_MUTEX(&m_mutex);
        InsertCue(m_cues[stream], {start, end, std::move(text)});
    }
}

} // namespace sphaira::video
