// Called from the patched ftpsrv unpack_time (cmake/patch_ftpsrv.cmake, step 5):
// every file time ftpsrv prints (LIST, MDTM) goes through it.
#include "fs_time.hpp"

#include <switch.h>

extern "C" long long sphaira_ftp_local_to_utc(long long local) {
    using namespace sphaira;

    // FS time is local wall-clock seconds: read its calendar fields, then ask the
    // time service which UTC instants show that clock (the zone rule handles DST).
    const auto t = static_cast<time_t>(local);
    struct tm tm{};
    if (!gmtime_r(&t, &tm)) {
        return local;
    }

    TimeCalendarTime cal{};
    cal.year = static_cast<u16>(tm.tm_year + 1900);
    cal.month = static_cast<u8>(tm.tm_mon + 1);
    cal.day = static_cast<u8>(tm.tm_mday);
    cal.hour = static_cast<u8>(tm.tm_hour);
    cal.minute = static_cast<u8>(tm.tm_min);
    cal.second = static_cast<u8>(tm.tm_sec);

    u64 list[2]{};
    s32 count{};
    std::int64_t utc[2]{};
    if (R_SUCCEEDED(timeToPosixTimeWithMyRule(&cal, list, 2, &count)) && count > 0) {
        for (s32 i = 0; i < count && i < 2; i++) {
            utc[i] = static_cast<std::int64_t>(list[i]);
        }
    } else {
        count = 0;
    }

    return fstime::LocalToUtc(local, utc, count);
}
