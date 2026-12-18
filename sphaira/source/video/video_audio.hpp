#pragma once

// audout output of the video player. Every call is on the audio thread.

#include <switch.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <malloc.h> // memalign: the CI devkitPro image has no std::aligned_alloc

namespace sphaira::video {

struct AudioHost {
    std::function<bool()> abort;          // quit, or a seek happened: stop writing
    std::function<bool()> paused;
    std::function<void(double)> heard;    // the file time that is heard now
};

struct Audio {
    static constexpr int BUFFERS = 4;
    static constexpr size_t BUFFER_BYTES = 0x4000; // audout wants whole pages.

    AudioOutBuffer buffers[BUFFERS]{};
    void* data[BUFFERS]{};
    u32 rate{48000};
    size_t fill{};
    int free{BUFFERS};
    int next{};
    bool open{};
    bool stopped{};

    bool Open() {
        for (auto& p : data) {
            if (!(p = memalign(0x1000, BUFFER_BYTES))) {
                return false;
            }
        }
        if (R_FAILED(audoutInitialize())) {
            return false;
        }
        if (audoutGetChannelCount() != 2 || audoutGetPcmFormat() != PcmFormat_Int16 || R_FAILED(audoutStartAudioOut())) {
            audoutExit();
            return false;
        }
        rate = audoutGetSampleRate();
        return open = true;
    }

    ~Audio() {
        if (open) {
            audoutStopAudioOut();
            audoutExit();
        }
        for (auto p : data) {
            std::free(p);
        }
    }

    void Pause(bool pause) {
        if (open && pause != stopped) {
            stopped = pause;
            pause ? audoutStopAudioOut() : audoutStartAudioOut();
        }
    }

    // drops what is queued, after a jump.
    void Flush() {
        if (open) {
            bool flushed{};
            audoutStopAudioOut();
            audoutFlushAudioOutBuffers(&flushed);
            audoutStartAudioOut();
            stopped = false;
            free = BUFFERS;
            fill = 0;
            next = 0;
        }
    }

    // time: where pcm starts in the file; speed: file seconds per heard second. The sound is the
    // master clock: each time a buffer ends, host.heard() gets what is heard now.
    void Write(const u8* pcm, size_t bytes, double time, double speed, const AudioHost& host) {
        while (open && bytes && !host.abort()) {
            Pause(host.paused());
            if (stopped) {
                svcSleepThread(10'000'000);
                continue;
            }
            if (!free) {
                AudioOutBuffer* released{};
                u32 count{};
                if (R_SUCCEEDED(audoutWaitPlayFinish(&released, &count, 20'000'000)) && count) {
                    free += count;
                    host.heard(time - ((BUFFERS - free) * BUFFER_BYTES + fill) / (rate * 4.0) * speed);
                }
                continue;
            }

            const auto size = std::min(bytes, BUFFER_BYTES - fill);
            std::memcpy(static_cast<u8*>(data[next]) + fill, pcm, size);
            fill += size;
            pcm += size;
            bytes -= size;
            time += size / (rate * 4.0) * speed;
            if (fill == BUFFER_BYTES) {
                auto& buffer = buffers[next];
                buffer = {.next = nullptr, .buffer = data[next], .buffer_size = BUFFER_BYTES, .data_size = fill, .data_offset = 0};
                armDCacheFlush(data[next], fill);
                if (R_SUCCEEDED(audoutAppendAudioOutBuffer(&buffer))) {
                    free--;
                    next = (next + 1) % BUFFERS;
                }
                fill = 0;
            }
        }
    }
};

} // namespace sphaira::video
