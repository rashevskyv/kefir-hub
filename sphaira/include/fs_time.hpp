#pragma once

// File times. Switch FS timestamps are local wall-clock seconds (not UTC), so they are read with
// gmtime_r: no zone is applied a second time. FTP times (LIST, MDTM) are UTC: LocalToUtc undoes the zone.
// No libnx: host-tested by tests/test_fs_time.cpp.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>

namespace sphaira::fstime {

// "23/11/2026 14:05" (with_seconds: "23/11/2026 14:05:09") from a local-time FS timestamp.
inline void FormatLocal(std::uint64_t local, char* out, std::size_t size, bool with_seconds = false) {
    const auto t = static_cast<time_t>(local);
    struct tm tm{};
    if (!gmtime_r(&t, &tm)) {
        std::snprintf(out, size, "-");
        return;
    }
    if (with_seconds) {
        std::snprintf(out, size, "%02d/%02d/%04d %02d:%02d:%02d", tm.tm_mday, tm.tm_mon + 1, tm.tm_year + 1900, tm.tm_hour, tm.tm_min, tm.tm_sec);
    } else {
        std::snprintf(out, size, "%02d/%02d/%04d %02d:%02d", tm.tm_mday, tm.tm_mon + 1, tm.tm_year + 1900, tm.tm_hour, tm.tm_min);
    }
}

// Last access: FAT keeps only the date, so a value at midnight shows the date alone.
inline void FormatAccessed(std::uint64_t local, char* out, std::size_t size) {
    FormatLocal(local, out, size, true);
    if (local % 86400 == 0 && std::strlen(out) > 10) {
        out[10] = '\0';
    }
}

// A directory has no time on the Switch: the value is 0. Some clients (Arke) drop entries dated before 1970, and
// a zone shift takes 0 there. Such a time is reported as FAT's zero, 1980-01-01.
constexpr std::int64_t NO_TIME_UTC = 315532800;

// Several UTC instants can show the same local clock (DST end) and none can (DST start gap).
// The caller asks the time service for them; the first one wins, none leaves the value as it was.
inline std::int64_t LocalToUtc(std::int64_t local, const std::int64_t* candidates, int count) {
    if (local < 86400) {
        return NO_TIME_UTC;
    }
    return count > 0 ? candidates[0] : local;
}

} // namespace sphaira::fstime
