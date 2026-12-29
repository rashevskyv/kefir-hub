#pragma once

// Switch 2 only: the console's video decoder (libounce), used like a decoder of FFmpeg.
// H.264, VP8, VP9 and AV1, 8-bit 4:2:0, progressive. The limits and the steps follow Fire 1.1.7 (GPLv3).
// Open() is called by the demux thread before the video thread starts, everything else by the video thread.

#include <switch.h>

#include <deque>
#include <functional>
#include <string>
#include <vector>

struct AVBSFContext;
struct AVFormatContext;
struct AVPacket;
struct AVStream;

namespace sphaira::video {

class HwDecoder {
public:
    HwDecoder() = default;
    ~HwDecoder() { Close(); }
    HwDecoder(const HwDecoder&) = delete;
    void operator=(const HwDecoder&) = delete;

    // empty on success, else why the decoder of the console is not used for this stream.
    auto Open(AVFormatContext* format, AVStream* stream, double origin) -> std::string;
    bool Reopen();          // the same stream on a new session: after the end of the stream, or a failure
    void Close();
    void Flush();           // after a jump: forgets everything that was queued

    // queues a packet, nullptr = the end of the stream. 0 or an AVERROR (damaged data).
    int Send(const AVPacket* packet);
    // 0: a picture is held. EAGAIN: it needs a packet (or abort() said stop). EOF: the last picture is out.
    // Anything else: the decoder does not work.
    int Receive(const std::function<bool()>& abort);

    // of the held picture
    auto Time() const -> double { return m_time; }
    auto Width() const -> int { return static_cast<int>(m_frame.width); }
    auto Height() const -> int { return static_cast<int>(m_frame.height); }
    // NV12, both planes one after the other, rows of the width rounded up to even.
    bool Copy(std::vector<u8>& out);
    void Release();         // gives the held picture back

    bool Finished() const { return m_finished; }     // the end was submitted: only Reopen() takes more
    bool Worked() const { return m_worked; }         // a picture came since Open() / Reopen()
    bool HasPicture() const { return m_has_picture; } // ... since the last Flush()
    auto LastResult() const -> Result { return m_rc; }

private:
    struct Sent {
        s64 us;             // what the decoder was told
        double time;        // of the picture, seconds from the start of the file
        bool shown;
    };

    auto Create() -> bool;
    void Clear();           // queue and bookkeeping, not the session
    int Submit();           // 0 taken, 1 no packet to give, EAGAIN busy, else failed

    VideoDecoder m_decoder{};
    VideoDecoderConfig m_config{};
    bool m_open{};
    AVBSFContext* m_filter{};
    std::vector<u8> m_headers;
    double m_tb{}, m_origin{};
    bool m_h264{};

    std::deque<AVPacket*> m_queue;
    std::vector<Sent> m_sent;
    VideoFrame m_frame{};
    bool m_held{};
    double m_time{};
    size_t m_submitted{};   // of the first packet of the queue
    int m_unanswered{};     // submitted since the last picture
    int m_skipped{};        // packets before the first key frame
    int m_empty{};          // failed pictures in a row
    bool m_has_key{}, m_complete{}, m_finished{}, m_last{}, m_used{}, m_worked{}, m_has_picture{};
    Result m_rc{};
};

} // namespace sphaira::video
