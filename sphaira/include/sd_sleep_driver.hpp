#pragma once

#include <cstddef>
#include <algorithm>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira {

// The emuMMC driver of Kefir that sleeps while the card writes carries this text.
inline constexpr std::string_view SD_SLEEP_MARKER = "KEFIR:SDSLEEP1";

// true if the file holds the marker. Reads in blocks; a marker cut by a block end is found too.
inline auto HasSdSleepMarker(std::FILE* f) -> bool {
    std::vector<char> buf(0x10000 + SD_SLEEP_MARKER.size());
    std::size_t kept = 0;
    for (std::size_t n; (n = std::fread(buf.data() + kept, 1, 0x10000, f)) > 0;) {
        const std::string_view block{buf.data(), kept + n};
        if (block.find(SD_SLEEP_MARKER) != std::string_view::npos) {
            return true;
        }
        kept = std::min(block.size(), SD_SLEEP_MARKER.size() - 1);
        std::char_traits<char>::move(buf.data(), block.data() + block.size() - kept, kept);
    }
    return false;
}

} // namespace sphaira
