// The few libnx names that sphaira/source/sd_name.cpp uses, for tests/test_sd_name_wrap.cpp on the host.
#pragma once

#include <cstdint>

using s64 = std::int64_t;
using u32 = std::uint32_t;
using Handle = u32;
using Result = u32;
using Mutex = int;

#define R_SUCCEEDED(rc) ((rc) == 0)
#define FS_MAX_PATH 0x301

struct Service {
    Handle session;
    u32 object_id;
};
struct FsFileSystem {
    Service s;
};
struct FsFile {};
struct FsDir {};
struct FsTimeStampRaw {};
enum FsDirEntryType { FsDirEntryType_Dir, FsDirEntryType_File };

inline void mutexLock(Mutex*) {}
inline void mutexUnlock(Mutex*) {}
FsFileSystem* fsdevGetDeviceFileSystem(const char* name);
