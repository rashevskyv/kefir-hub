#pragma once

#include <string>
#include <vector>

namespace sphaira::media {

// Plain strings about a media file, for the Properties box. Empty `container` = not readable.
// Only the Switch 2 build links FFmpeg; elsewhere Probe() returns an empty result.
struct Info {
    std::string container;          // "matroska,webm"
    std::string duration;           // "1:23:45"
    std::string bitrate;            // "5.2 Mb/s"
    std::vector<std::string> video; // "h264 (High) 1920x1080 23.98 fps"
    std::vector<std::string> audio; // "aac 48000 Hz 2 ch eng"
    int subtitles{};
};

// Reads only the head of the file (probe limits: 5 MB, 5 s), so it is quick on big files.
auto Probe(const char* path) -> Info;

} // namespace sphaira::media
