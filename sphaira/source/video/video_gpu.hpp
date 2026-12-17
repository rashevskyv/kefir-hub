#pragma once

// Switch 1 video output of the engine: the hardware decoder (nvtegra) and the pictures for the GPU.
// Everything here is used by the video thread only (Hardware() is read by the demux thread for the log).
//   hardware: h264, hevc, vp8, vp9, mpeg1/2/4, vc1, wmv3; the picture stays in the decoder's memory.
//   software: every other codec, and a hardware codec after repeated errors; the picture goes
//             through swscale to NV12 or P010 (a cheap interleave, no RGBA).

#include "video_frame.hpp"

#include <switch.h>

#include <atomic>

struct AVBufferPool;
struct AVCodecContext;
struct AVFormatContext;
struct AVFrame;
struct AVStream;
struct SwsContext;

namespace sphaira::video {

// the threads that FFmpeg starts while true get a larger stack and every core (video_threads.cpp).
void SetFfmpegThreads(bool on);
// the thread may run on every core that we have (homebrew threads stay on the core they started on).
void UseAllCores(Handle thread);

class GpuOut {
public:
    GpuOut() = default;
    ~GpuOut();

    // the decoder for the stream: hardware when the codec has it and it is still allowed.
    auto OpenDecoder(AVStream* stream, AVFormatContext* format) -> AVCodecContext*;
    bool Hardware() const { return m_hardware; }

    // hardware that cannot go on: its profile is not supported, or too many packets in a row failed.
    bool WantsSoftware() const { return m_hardware && (m_lost || m_errors >= MAX_ERRORS); }
    void Failed() { m_errors++; }
    void Worked() { m_errors = 0; }
    void UseSoftware() { m_allow = false; }
    void Lost() { m_lost = true; } // from the format callback of the decoder

    // how many pictures may wait for the screen: they hold decoder memory.
    static auto Limit(const GpuFrame& frame, bool applet) -> size_t;

    bool Make(AVFrame* frame, const AVStream* stream, const AVFormatContext* format, GpuFrame& out);

private:
    static constexpr int MAX_ERRORS = 8;

    bool MakeHardware(AVFrame* frame, GpuFrame& out);
    bool MakeSoftware(AVFrame* frame, GpuFrame& out);

    AVBufferRef* m_device{};
    AVBufferPool* m_surfaces{};
    size_t m_surface_size{};
    SwsContext* m_scaler{};
    const void* m_key{};
    u64 m_shape{};
    u32 m_generation{};
    int m_errors{};
    bool m_allow{true};
    bool m_lost{};
    std::atomic<bool> m_hardware{};
};

} // namespace sphaira::video
