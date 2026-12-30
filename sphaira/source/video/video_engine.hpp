#pragma once

// The decoder of the video player (Switch 2, FFmpeg on the CPU). Three threads:
//   demux  reads packets into two bounded queues (audio, video) and decodes text subtitles,
//   audio  decodes, resamples and feeds audout; the sound is the master clock,
//   video  decodes and makes the pictures that the menu takes with TakeFrame():
//          Switch 2: the console's decoder (video_hw2.hpp) and NV12 (video_draw2.hpp), else sws to RGBA
//          on the CPU; Switch 1: nvtegra hardware decode when the codec has it, and NV12/P010 planes for
//          the GPU (video_gpu.hpp), no RGBA.
// A seek flushes the queues (their serial number changes) and every thread follows the serial.
// Everything public is safe to call from the UI thread.

#include "video_frame.hpp"
#include "video_subs.hpp"
#ifndef __SWITCH2__
#include "video_gpu.hpp"
#else
#include "video_hw2.hpp"
#endif

#include <switch.h>

#include <algorithm>
#include <atomic>
#include <deque>
#include <map>
#include <string>
#include <vector>

struct AVFormatContext;
struct AVCodecContext;
struct AVPacket;
struct AVIOContext;

namespace sphaira::video {

struct Track {
    int stream{-1};
    std::string label;
};

struct Chapter {
    double start{};
    std::string title;
};

struct Frame {
    double time{};
    int w{}, h{};
    int serial{};
    std::vector<u8> rgba; // Switch 2: RGBA of the CPU decoder, or NV12 when nv12 is set
    int rotation{};       // Switch 2: w and h are the size before the turn
    GpuFrame gpu;         // Switch 1: w and h are the size to show, the planes are in gpu
    // Switch 2, hardware decoder: w and h are the picture, the pixel shape is in aspect.
    bool nv12{};
    bool full_range{};
    Matrix matrix{};
    float aspect{1.f};
};

// packets between the demux thread and one decoder, bounded by bytes and by seconds.
struct PacketQueue {
    struct Item {
        AVPacket* pkt{};
        int serial{};
    };

    PacketQueue(size_t max_bytes, double max_seconds) : m_max_bytes{max_bytes}, m_max_seconds{max_seconds} {}
    ~PacketQueue() { Clear(); }
    bool Over();

    void SetLimits(size_t max_bytes, double max_seconds);
    bool Full();
    void Push(AVPacket* pkt, double time); // takes the packet's data
    bool Pop(Item& out);
    void Flush();                          // serial++
    size_t Size();
    double Seconds();                      // of the content
    std::atomic<int> serial{0};

private:
    void Clear();

    Mutex m_mutex{};
    std::deque<Item> m_items;
    std::deque<double> m_times;
    size_t m_bytes{};
    size_t m_max_bytes;
    double m_max_seconds;
};

class Engine {
public:
    Engine() = default;
    ~Engine();

    // opens the file in the demux thread: Opened() / Error() tell how it went.
    void Start(const char* path, double start);

    bool Opened() const { return m_opened; }
    auto Error() -> std::string;
    auto Clock() -> double;
    auto Duration() const -> double { return m_duration; }
    void Seek(double position, bool exact = true); // absolute, seconds; !exact = the nearest key frame
    void SetPaused(bool paused);
    bool Paused() const { return m_paused; }
    void SetSpeed(double speed);         // the pitch changes with it (no atempo filter in this build)
    auto Speed() const -> double { return m_speed; }
    void SetVolume(int percent) { m_volume = std::clamp(percent, 0, 200); }
    auto Volume() const -> int { return m_volume; }
    void SetAudioDelay(double seconds) { m_audio_delay = seconds; }
    auto AudioDelay() const -> double { return m_audio_delay; }
    void SetSubDelay(double seconds) { m_sub_delay = seconds; }
    auto SubDelay() const -> double { return m_sub_delay; }

    auto AudioTracks() -> std::vector<Track>;
    auto SubTracks() -> std::vector<Track>;
    auto Chapters() -> std::vector<Chapter>;
    auto Info() -> std::string;          // "H.264 1920x1080, 24 fps"
    auto AudioStream() const -> int { return m_audio_stream; }
    auto SubStream() const -> int { return m_sub_stream; }
    void SelectAudio(int stream);        // jumps back to the clock: the sound of the other track starts there
    void SelectSub(int stream);          // -1 = off

    // The frame to show now (the last one whose time has come), false when the picture is the same.
    bool TakeFrame(Frame& out);
    auto SubtitleText() -> std::string;
    bool Buffering();                    // the queues are dry and the file is not over
    bool Ended();                        // everything played
    auto FrameRate() const -> double { return m_frame_rate; }
    bool ShowNext();                     // paused: on to the next picture. false: it is not decoded yet
    bool Seeking() const { return m_seek_pending || (m_resync && !m_video_done); } // no picture of the new place yet
#ifndef __SWITCH2__
    bool Hardware() const { return m_gpu.Hardware(); } // the pictures come from the hardware decoder
#else
    bool Hardware() const { return m_hw_on; }
    void Recycle(std::vector<u8>&& buffer); // the pixels of a taken frame, for the next one
#endif

private:
    static constexpr int EXTERNAL_BASE = 1000; // stream numbers of .srt files next to the video

    void DemuxLoop();
    void AudioLoop();
    void VideoLoop();
    void PushFrame(Frame& frame, size_t limit, int serial); // waits for room, gives up at a jump
#ifdef __SWITCH2__
    void OpenCpu();                      // video_hw2.cpp
    bool HardwareLoop(int& serial);      // video_hw2.cpp
    auto TakeBuffer() -> std::vector<u8>;
#endif
    bool OpenFile();
    void DoSeek();
    void Dispatch(AVPacket* packet);    // to the queue of its stream, takes the packet's data
    void HandleSubPacket(AVPacket* packet, int stream, double base);
    void LoadExternalSubs();
    void Fail(const char* what);
    void SetClock(double t);             // m_mutex held
    auto ClockLocked() const -> double;  // m_mutex held
    void AudioSync(double heard, int serial);
    void LogSecond();

    std::string m_path;
    double m_start{};

    Thread m_demux{}, m_audio{}, m_video{};
    int m_started{};
    std::atomic<bool> m_quit{};
    std::atomic<bool> m_opened{};
    std::atomic<bool> m_failed{};
    std::atomic<bool> m_demux_eof{};
    std::atomic<bool> m_video_done{};
    std::atomic<bool> m_audio_done{true};
    std::atomic<bool> m_audio_active{};

    AVFormatContext* m_format{};
    AVCodecContext* m_vcodec{};
#ifndef __SWITCH2__
    GpuOut m_gpu;                          // Switch 1 only
#else
    HwDecoder m_hw;                        // Switch 2 only
    std::atomic<bool> m_hw_on{};
    std::vector<std::vector<u8>> m_spare;  // m_mutex
#endif
    bool m_applet{};                       // an applet has little memory: smaller queues
    AVIOContext* m_avio{};                 // network, USB: our own reader (read-ahead of 1 MB)
    int m_video_index{-1};
    double m_origin{};
    std::map<int, AVCodecContext*> m_sub_decoders;

    PacketQueue m_aq{8u << 20, 10.0};
    PacketQueue m_vq{24u << 20, 6.0};

    std::atomic<double> m_duration{};
    std::atomic<double> m_frame_rate{25.0};
    std::atomic<double> m_skip_until{};
    std::atomic<bool> m_seek_pending{};
    std::atomic<double> m_seek_target{};
    std::atomic<bool> m_seek_exact{true};
    std::atomic<bool> m_seek_forward{true};
    std::atomic<bool> m_paused{};
    std::atomic<double> m_speed{1.0};
    std::atomic<int> m_volume{100};
    std::atomic<double> m_audio_delay{};
    std::atomic<double> m_sub_delay{};
    std::atomic<int> m_audio_stream{-1};
    std::atomic<int> m_sub_stream{-1};

    Mutex m_mutex{};                        // everything below
    std::deque<Frame> m_frames;
    std::map<int, std::vector<Cue>> m_cues;
    std::vector<Track> m_audio_tracks, m_sub_tracks;
    std::vector<Chapter> m_chapters;
    std::string m_info, m_error;
    double m_clock_pts{};
    u64 m_clock_tick{};
    std::atomic<bool> m_resync{true};       // the clock waits for the first sound or picture
    u64 m_resync_tick{};

    // per second, for the log line
    std::atomic<u64> m_t_read{}, m_t_decode{}, m_t_scale{}, m_t_audio{}, m_t_wait{};
    std::atomic<int> m_shown{}, m_dropped{}, m_late{};
    u64 m_log_tick{};
};

} // namespace sphaira::video
