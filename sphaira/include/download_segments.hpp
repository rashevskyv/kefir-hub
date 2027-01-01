#pragma once

// Pure logic of the multi-connection download (source/download_parallel.cpp): the file is cut into
// fixed segments, several connections fetch segments at once, and a sidecar map remembers which
// segments are complete, so a stopped download goes on where it stopped. No libnx here: host-tested.

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

namespace sphaira::segments {

// archive.org gives a file to many connections at once (24 at the same time were served without a refusal)
// but each connection is slow (about 0.5-1 MiB/s), so the speed grows with the number of connections.
inline constexpr int CONNECTIONS = 6; // one per bsd session (main.cpp asks for 6); 8 gave no more on a PC link of 5 MiB/s
inline constexpr std::uint64_t SEGMENT_SIZE = 4ull << 20; // a stopped segment is fetched again from its last written byte
inline constexpr std::uint64_t MIN_SIZE = 32ull << 20;    // smaller files are not worth the extra connections

// bytes a second below which a connection is "slow" and is opened again: half of what a connection reaches on average
// in this run (`each_bps`), kept between 32 KiB/s and 512 KiB/s. Until a first average exists (0) only a nearly dead one counts.
inline std::int64_t SlowRate(std::uint64_t each_bps) {
    return std::clamp<std::int64_t>(static_cast<std::int64_t>(each_bps / 2), 32 * 1024, 512 * 1024);
}

// 502, 503, 504: the server in front works, the one behind it does not (a busy or broken CDN). Worth a retry.
inline constexpr bool IsGatewayError(long http_status) {
    return http_status >= 502 && http_status <= 504;
}

struct Plan {
    std::uint64_t size{};
    std::uint64_t seg{SEGMENT_SIZE};

    std::uint32_t Count() const { return static_cast<std::uint32_t>((size + seg - 1) / seg); }
    std::uint64_t Begin(std::uint32_t i) const { return static_cast<std::uint64_t>(i) * seg; }
    std::uint64_t End(std::uint32_t i) const { return std::min(size, Begin(i) + seg); } // exclusive
};

// the map file: magic, size, segment size (3 x u64) and then one u32 per finished segment, appended as they finish
inline constexpr std::uint64_t MAP_MAGIC = 0x31504D4C4B52ull; // "RKLMP1"
inline constexpr std::size_t MAP_HEADER = 24;

inline auto MapHeader(const Plan& p) -> std::vector<std::uint8_t> {
    std::vector<std::uint8_t> out(MAP_HEADER);
    const std::uint64_t v[3] = {MAP_MAGIC, p.size, p.seg};
    std::memcpy(out.data(), v, sizeof(v));
    return out;
}

// `done[i]` for each segment of the plan; `valid` is false when the map is of another file (size or segment
// size differs) or is not a map: then every segment is to be fetched. A cut last entry is dropped.
struct Map {
    std::vector<bool> done;
    bool valid{};
    std::size_t bytes{}; // length of the part of the map to keep: new entries are appended there
};

inline auto ParseMap(const std::uint8_t* data, std::size_t len, const Plan& p) -> Map {
    Map m;
    m.done.assign(p.Count(), false);
    std::uint64_t v[3]{};
    if (len < MAP_HEADER) {
        return m;
    }
    std::memcpy(v, data, sizeof(v));
    if (v[0] != MAP_MAGIC || v[1] != p.size || v[2] != p.seg) {
        return m;
    }
    m.valid = true;
    m.bytes = MAP_HEADER + (len - MAP_HEADER) / 4 * 4;
    for (std::size_t off = MAP_HEADER; off + 4 <= m.bytes; off += 4) {
        std::uint32_t i{};
        std::memcpy(&i, data + off, 4);
        if (i < m.done.size()) {
            m.done[i] = true;
        }
    }
    return m;
}

inline auto DoneBytes(const std::vector<bool>& done, const Plan& p) -> std::uint64_t {
    std::uint64_t n = 0;
    for (std::uint32_t i = 0; i < done.size(); i++) {
        if (done[i]) {
            n += p.End(i) - p.Begin(i);
        }
    }
    return n;
}

} // namespace sphaira::segments
