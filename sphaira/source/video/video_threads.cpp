// Switch 1: the threads that FFmpeg starts for the CPU decoder (frame and slice threads).
// Linked with -Wl,--wrap=pthread_create. Homebrew threads start on the core of the thread that made them and stay
// there, and the default stack is small for FFmpeg: while a decoder is being opened (SetFfmpegThreads) its threads
// get 256 KB and every core that we have. All other pthread users keep what they had.

#include "video_gpu.hpp"

#include <switch.h>

#include <errno.h>
#include <pthread.h>

#include <atomic>
#include <new>

extern "C" int __real_pthread_create(pthread_t* thread, const pthread_attr_t* attr, void* (*entry)(void*), void* arg);

namespace sphaira::video {
namespace {

std::atomic<bool> g_ffmpeg_threads{};

struct Start {
    void* (*entry)(void*);
    void* arg;
};

} // namespace

void SetFfmpegThreads(bool on) {
    g_ffmpeg_threads = on;
}

void UseAllCores(Handle thread) {
    u64 process{};
    if (R_SUCCEEDED(svcGetInfo(&process, InfoType_CoreMask, CUR_PROCESS_HANDLE, 0))) {
        const auto mask = process & 0x7; // the 4th core is not ours in every mode
        svcSetThreadCoreMask(thread, -1, mask ? mask : process);
    }
}

} // namespace sphaira::video

extern "C" int __wrap_pthread_create(pthread_t* thread, const pthread_attr_t* attr, void* (*entry)(void*), void* arg) {
    using namespace sphaira::video;
    if (!g_ffmpeg_threads) {
        return __real_pthread_create(thread, attr, entry, arg);
    }

    auto start = new(std::nothrow) Start{entry, arg};
    if (!start) {
        return ENOMEM;
    }
    // a caller with its own attributes (libdav1d) keeps them; the others get the larger stack.
    pthread_attr_t larger;
    pthread_attr_init(&larger);
    pthread_attr_setstacksize(&larger, 256 * 1024);
    const auto rc = __real_pthread_create(thread, attr ? attr : &larger, [](void* user) -> void* {
        const auto s = *static_cast<Start*>(user);
        delete static_cast<Start*>(user);
        UseAllCores(CUR_THREAD_HANDLE);
        return s.entry(s.arg);
    }, start);
    pthread_attr_destroy(&larger);
    if (rc) {
        delete start;
    }
    return rc;
}
