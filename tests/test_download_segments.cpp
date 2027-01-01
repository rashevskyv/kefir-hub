#include "download_segments.hpp"
#include <cassert>
#include <cstring>
#include <iostream>

int main() {
    using namespace sphaira::segments;

    // only 502-504 are the server's own trouble; 0 is "no answer", 404 and 500 are real answers
    for (const long s : {502L, 503L, 504L}) assert(IsGatewayError(s));
    for (const long s : {0L, 200L, 404L, 500L, 501L, 505L}) assert(!IsGatewayError(s));

    // the last segment is the short one; the segments tile the file exactly
    {
        const Plan p{10ull * SEGMENT_SIZE + 123};
        assert(p.Count() == 11);
        assert(p.Begin(10) == 10ull * SEGMENT_SIZE && p.End(10) == p.size);
        std::uint64_t sum = 0;
        for (std::uint32_t i = 0; i < p.Count(); i++) {
            assert(p.End(i) > p.Begin(i));
            sum += p.End(i) - p.Begin(i);
        }
        assert(sum == p.size);
        assert((Plan{SEGMENT_SIZE}.Count() == 1) && (Plan{SEGMENT_SIZE + 1}.Count() == 2));
    }

    // a map written as the downloader writes it (header, then one u32 per finished segment) reads back
    {
        const Plan p{5ull * SEGMENT_SIZE + 7};
        auto map = MapHeader(p);
        for (std::uint32_t i : {3u, 0u, 5u}) {
            const auto at = map.size();
            map.resize(at + 4);
            std::memcpy(map.data() + at, &i, 4);
        }
        const auto m = ParseMap(map.data(), map.size(), p);
        assert(m.valid && m.bytes == map.size());
        assert(m.done[0] && !m.done[1] && !m.done[2] && m.done[3] && !m.done[4] && m.done[5]);
        assert(DoneBytes(m.done, p) == 2 * SEGMENT_SIZE + 7); // segments 0 and 3 are whole, 5 is the 7-byte tail
    }

    // a cut last entry (power loss while appending) is dropped; new entries go where the whole ones end
    {
        const Plan p{4ull * SEGMENT_SIZE};
        auto map = MapHeader(p);
        const std::uint32_t one = 1;
        map.resize(MAP_HEADER + 4);
        std::memcpy(map.data() + MAP_HEADER, &one, 4);
        map.push_back(2); // 1 byte of the next entry
        const auto m = ParseMap(map.data(), map.size(), p);
        assert(m.valid && m.bytes == MAP_HEADER + 4);
        assert(m.done[1] && !m.done[2]);
    }

    // a map of another file (the size or the segment size differs), a short file or garbage: nothing is trusted
    {
        const Plan p{4ull * SEGMENT_SIZE};
        const auto other = MapHeader(Plan{5ull * SEGMENT_SIZE});
        assert(!ParseMap(other.data(), other.size(), p).valid);
        const auto seg = MapHeader(Plan{4ull * SEGMENT_SIZE, SEGMENT_SIZE / 2});
        assert(!ParseMap(seg.data(), seg.size(), p).valid);
        const std::uint8_t junk[8] = {1, 2, 3};
        const auto m = ParseMap(junk, sizeof(junk), p);
        assert(!m.valid && m.done.size() == 4 && DoneBytes(m.done, p) == 0);
    }

    // an entry past the end of the plan is ignored
    {
        const Plan p{2ull * SEGMENT_SIZE};
        auto map = MapHeader(p);
        const std::uint32_t bad = 99;
        map.resize(MAP_HEADER + 4);
        std::memcpy(map.data() + MAP_HEADER, &bad, 4);
        const auto m = ParseMap(map.data(), map.size(), p);
        assert(m.valid && DoneBytes(m.done, p) == 0);
    }

    // the slow limit follows the run: half of a connection's average, within 32..512 KiB/s
    assert(SlowRate(0) == 32 * 1024);                   // no average yet: only a nearly dead connection
    assert(SlowRate(1 << 20) == (1 << 20) / 2);         // 1 MiB/s each: under 512 KiB/s is slow
    assert(SlowRate(50 * 1024) == 32 * 1024);           // all connections slow: the floor, no pointless restarts
    assert(SlowRate(100ull << 20) == 512 * 1024);       // a fast link stays at the ceiling

    std::cout << "download segments: ok\n";
    return 0;
}
