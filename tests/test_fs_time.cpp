// Host test for sphaira/include/fs_time.hpp

#include "fs_time.hpp"

#include <cassert>
#include <cstdio>
#include <cstring>

using namespace sphaira::fstime;

int main() {
    // 2026-12-12 10:05:09 as a local-clock FS value
    const std::int64_t local = 1797069909; // 2026-12-12 10:05:09 read as UTC digits
    char buf[32];

    FormatLocal(static_cast<std::uint64_t>(local), buf, sizeof(buf));
    assert(!std::strcmp(buf, "12/12/2026 10:05"));
    FormatLocal(static_cast<std::uint64_t>(local), buf, sizeof(buf), true);
    assert(!std::strcmp(buf, "12/12/2026 10:05:09"));

    // access time: midnight (FAT) shows the date only, any other time shows the full time
    FormatAccessed(static_cast<std::uint64_t>(local - local % 86400), buf, sizeof(buf));
    assert(!std::strcmp(buf, "12/12/2026"));
    FormatAccessed(static_cast<std::uint64_t>(local), buf, sizeof(buf));
    assert(!std::strcmp(buf, "12/12/2026 10:05:09"));

    // Kyiv winter: local 10:05:09 is 08:05:09 UTC (offset +2 h)
    const std::int64_t utc_candidates[] = {local - 2 * 3600};
    const auto utc = LocalToUtc(local, utc_candidates, 1);
    assert(utc == local - 7200);

    // no answer from the time service: the value is kept
    assert(LocalToUtc(local, nullptr, 0) == local);

    // a directory (no time, 0) must not end up before 1970 when the zone is taken off it
    const std::int64_t before_1970[] = {-2 * 3600};
    assert(LocalToUtc(0, before_1970, 1) == NO_TIME_UTC);
    assert(LocalToUtc(0, nullptr, 0) == NO_TIME_UTC);

    std::puts("ok  fs_time");
    return 0;
}
