#include "video_engine.hpp"
#include "video_keyframe.hpp"
#include "defines.hpp"
#include "log.hpp"
#include "utils/thread.hpp"

#include <dirent.h>

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/pixdesc.h>
}

namespace sphaira::video {
namespace {

constexpr size_t STACK = 1024 * 512;

auto Seconds(u64 ticks) -> double { return armTicksToNs(ticks) / 1e9; }

auto StreamLabel(const AVStream* st, bool audio, int number) -> std::string {
    const auto lang = av_dict_get(st->metadata, "language", nullptr, 0);
    const auto title = av_dict_get(st->metadata, "title", nullptr, 0);
    std::string label;
    if (title && *title->value) {
        label = title->value;
    } else if (lang && *lang->value) {
        label = lang->value;
    } else {
        label = "#" + std::to_string(number);
    }
    if (title && *title->value && lang && *lang->value) {
        label += std::string{" ("} + lang->value + ")";
    }
    label += std::string{" · "} + avcodec_get_name(st->codecpar->codec_id);
    if (audio && st->codecpar->ch_layout.nb_channels > 0) {
        label += " " + std::to_string(st->codecpar->ch_layout.nb_channels) + " ch";
    }
    return label;
}

struct FileIo {
    FILE* f;
    int64_t size;
};

int ReadIo(void* opaque, uint8_t* buf, int size) {
    const auto io = static_cast<FileIo*>(opaque);
    const auto got = std::fread(buf, 1, static_cast<size_t>(size), io->f);
    if (got == 0) {
        return std::feof(io->f) ? AVERROR_EOF : AVERROR(EIO);
    }
    return static_cast<int>(got);
}

int64_t SeekIo(void* opaque, int64_t offset, int whence) {
    const auto io = static_cast<FileIo*>(opaque);
    if (whence & AVSEEK_SIZE) {
        return io->size;
    }
    if (std::fseek(io->f, static_cast<long>(offset), whence & ~AVSEEK_FORCE) != 0) {
        return AVERROR(EIO);
    }
    return std::ftell(io->f);
}

auto IsTextSub(AVCodecID id) -> bool {
    const auto desc = avcodec_descriptor_get(id);
    return desc && (desc->props & AV_CODEC_PROP_TEXT_SUB);
}

} // namespace

void PacketQueue::SetLimits(size_t max_bytes, double max_seconds) {
    SCOPED_MUTEX(&m_mutex);
    m_max_bytes = max_bytes;
    m_max_seconds = max_seconds;
}

bool PacketQueue::Full() {
    SCOPED_MUTEX(&m_mutex);
    return m_bytes >= m_max_bytes || (m_times.size() > 1 && m_times.back() - m_times.front() >= m_max_seconds);
}

// the memory ceiling: twice the normal limit, for a file that stores one stream far ahead of the other.
bool PacketQueue::Over() {
    SCOPED_MUTEX(&m_mutex);
    return m_bytes >= m_max_bytes * 2;
}

void PacketQueue::Push(AVPacket* pkt, double time) {
    auto copy = av_packet_alloc();
    if (!copy) {
        av_packet_unref(pkt);
        return;
    }
    av_packet_move_ref(copy, pkt);
    SCOPED_MUTEX(&m_mutex);
    if (std::isnan(time)) {
        time = m_times.empty() ? 0.0 : m_times.back();
    }
    m_bytes += copy->size;
    m_items.push_back({copy, serial.load()});
    m_times.push_back(time);
}

bool PacketQueue::Pop(Item& out) {
    SCOPED_MUTEX(&m_mutex);
    if (m_items.empty()) {
        return false;
    }
    out = m_items.front();
    m_items.pop_front();
    m_times.pop_front();
    m_bytes -= out.pkt->size;
    return true;
}

void PacketQueue::Clear() {
    SCOPED_MUTEX(&m_mutex);
    for (auto& item : m_items) {
        av_packet_free(&item.pkt);
    }
    m_items.clear();
    m_times.clear();
    m_bytes = 0;
}

void PacketQueue::Flush() {
    Clear();
    serial++;
}

size_t PacketQueue::Size() {
    SCOPED_MUTEX(&m_mutex);
    return m_items.size();
}

double PacketQueue::Seconds() {
    SCOPED_MUTEX(&m_mutex);
    return m_times.size() > 1 ? m_times.back() - m_times.front() : 0.0;
}

Engine::~Engine() {
    m_quit = true;
    for (auto [bit, thread] : {std::pair{1, &m_demux}, std::pair{2, &m_audio}, std::pair{4, &m_video}}) {
        if (m_started & bit) {
            threadWaitForExit(thread);
            threadClose(thread);
        }
    }
    for (auto& [stream, codec] : m_sub_decoders) {
        avcodec_free_context(&codec);
    }
    avcodec_free_context(&m_vcodec);
    avformat_close_input(&m_format); // our own reader is not closed by it
    if (m_avio) {
        av_freep(&m_avio->buffer);
        avio_context_free(&m_avio);
    }
    if (const auto io = static_cast<FileIo*>(m_io)) {
        std::fclose(io->f);
        delete io;
    }
}

void Engine::Start(const char* path, double start) {
    m_path = path;
#ifndef __SWITCH2__
    const auto applet_type = appletGetAppletType();
    m_applet = applet_type != AppletType_Application && applet_type != AppletType_SystemApplication;
#endif
    if (start > 0) {
        Seek(start);
    }
    const auto spawn = [this](int bit, Thread& thread, void(*fn)(void*)) {
        // on every core: they would all stay on the one of the UI thread.
#ifdef __SWITCH2__
        if (R_SUCCEEDED(utils::CreateThread(&thread, fn, this, STACK, 0x2C))) {
#else
        if (R_SUCCEEDED(threadCreate(&thread, fn, this, nullptr, STACK, 0x2C, -2))) {
            UseAllCores(thread.handle);
#endif
            if (R_SUCCEEDED(threadStart(&thread))) {
                m_started |= bit;
            } else {
                threadClose(&thread);
            }
        }
    };
    spawn(1, m_demux, [](void* p){ static_cast<Engine*>(p)->DemuxLoop(); });
    spawn(2, m_audio, [](void* p){ static_cast<Engine*>(p)->AudioLoop(); });
    spawn(4, m_video, [](void* p){ static_cast<Engine*>(p)->VideoLoop(); });
    if (m_started != 7) {
        Fail("cannot start the threads");
    }
}

void Engine::Fail(const char* what) {
    log_write("[video] %s: %s\n", what, m_path.c_str());
    SCOPED_MUTEX(&m_mutex);
    m_error = what;
    m_failed = true;
}

auto Engine::Error() -> std::string {
    SCOPED_MUTEX(&m_mutex);
    return m_error;
}

auto Engine::ClockLocked() const -> double {
    if (m_resync || m_paused) {
        return m_clock_pts;
    }
    return m_clock_pts + Seconds(armGetSystemTick() - m_clock_tick) * m_speed;
}

void Engine::SetClock(double t) {
    m_clock_pts = t;
    m_clock_tick = armGetSystemTick();
}

auto Engine::Clock() -> double {
    SCOPED_MUTEX(&m_mutex);
    return ClockLocked();
}

void Engine::SetPaused(bool paused) {
    SCOPED_MUTEX(&m_mutex);
    SetClock(ClockLocked());
    m_paused = paused;
}

void Engine::SetSpeed(double speed) {
    SCOPED_MUTEX(&m_mutex);
    SetClock(ClockLocked());
    m_speed = std::clamp(speed, 0.25, 4.0);
}

void Engine::Seek(double position, bool exact) {
    position = std::max(position, 0.0);
    if (m_duration > 0) {
        position = std::min<double>(position, m_duration);
    }
    SCOPED_MUTEX(&m_mutex);
    m_seek_forward = position >= ClockLocked();
    m_seek_exact = exact;
    m_seek_target = position;
    m_seek_pending = true;
    SetClock(position);
    m_resync = true;
    m_resync_tick = armGetSystemTick();
}

void Engine::SelectAudio(int stream) {
    if (stream != m_audio_stream) {
        m_audio_stream = stream;
        Seek(Clock());
    }
}

void Engine::SelectSub(int stream) {
    m_sub_stream = stream;
}

auto Engine::AudioTracks() -> std::vector<Track> {
    SCOPED_MUTEX(&m_mutex);
    return m_audio_tracks;
}

auto Engine::SubTracks() -> std::vector<Track> {
    SCOPED_MUTEX(&m_mutex);
    return m_sub_tracks;
}

auto Engine::Chapters() -> std::vector<Chapter> {
    SCOPED_MUTEX(&m_mutex);
    return m_chapters;
}

auto Engine::Info() -> std::string {
    SCOPED_MUTEX(&m_mutex);
    return m_info;
}

bool Engine::TakeFrame(Frame& out) {
    SCOPED_MUTEX(&m_mutex);
    if (m_seek_pending) {
        return false; // the pictures here are of the old place, they must not set the clock
    }
    const auto serial = m_vq.serial.load();
    while (!m_frames.empty() && m_frames.front().serial != serial) {
        m_frames.pop_front();
    }
    // the first picture after a jump sets the clock when no sound will (paused, no track, or the
    // sound has not come within a second).
    if (m_resync && !m_frames.empty() && (m_paused || !m_audio_active || Seconds(armGetSystemTick() - m_resync_tick) > 1.0)) {
        SetClock(m_frames.front().time);
        m_resync = false;
    }
    const auto clock = ClockLocked();
    bool got = false;
    while (!m_frames.empty() && m_frames.front().time <= clock) {
        out = std::move(m_frames.front());
        m_frames.pop_front();
        got = true;
    }
    return got;
}

auto Engine::SubtitleText() -> std::string {
    const int stream = m_sub_stream;
    SCOPED_MUTEX(&m_mutex);
    const auto it = m_cues.find(stream);
    return it == m_cues.end() ? std::string{} : ActiveText(it->second, ClockLocked() - m_sub_delay);
}

bool Engine::Buffering() {
    if (!m_opened || m_failed || m_paused || m_demux_eof) {
        return false;
    }
    {
        SCOPED_MUTEX(&m_mutex);
        if (!m_frames.empty()) {
            return false;
        }
    }
    return m_vq.Size() == 0;
}

bool Engine::Ended() {
    if (m_seek_pending || !m_demux_eof || !m_video_done || !m_audio_done) {
        return false;
    }
    SCOPED_MUTEX(&m_mutex);
    return m_frames.empty();
}

// the sound that is heard now: the picture follows it.
void Engine::AudioSync(double heard, int serial) {
    heard += m_audio_delay;
    SCOPED_MUTEX(&m_mutex);
    if (m_seek_pending || serial != m_aq.serial) {
        return; // sound of the place before the jump
    }
    if (m_resync || std::abs(heard - ClockLocked()) > 0.1) {
        SetClock(heard);
        m_resync = false;
    }
}

bool Engine::OpenFile() {
    auto format = avformat_alloc_context();
    if (!format) {
        Fail("out of memory");
        return false;
    }
    format->interrupt_callback = {[](void* p) -> int { return static_cast<Engine*>(p)->m_quit ? 1 : 0; }, this};
    // A path that does not start with '/' lives on a devoptab mount (smb2:, webdav:, ftp:, nfs:, ums0:): FFmpeg would
    // read "smb2:/x" as a protocol name, so the file is opened by stdio and handed over with a 1 MB read-ahead buffer.
    // The packet queues hold more seconds there: they are the buffer against a slow network.
    if (!m_path.empty() && m_path[0] != '/') {
        if (const auto f = std::fopen(m_path.c_str(), "rb")) {
            std::setvbuf(f, nullptr, _IONBF, 0);
            std::fseek(f, 0, SEEK_END);
            const auto size = static_cast<int64_t>(std::ftell(f));
            std::fseek(f, 0, SEEK_SET);
            m_io = new FileIo{f, size};
            constexpr int buffer_size = 1 << 20;
            m_avio = avio_alloc_context(static_cast<unsigned char*>(av_malloc(buffer_size)), buffer_size, 0, m_io, ReadIo, nullptr, SeekIo);
        }
        if (!m_avio) {
            avformat_free_context(format);
            Fail("cannot open");
            return false;
        }
        format->pb = m_avio;
        format->flags |= AVFMT_FLAG_CUSTOM_IO;
        m_aq.SetLimits(8u << 20, 20.0);
        m_vq.SetLimits(32u << 20, 20.0);
    }
    // an applet (the Album) has far less memory than a game: 4 MB of sound, 8 MB of picture.
    if (m_applet) {
        const bool network = !m_path.empty() && m_path[0] != '/';
        m_aq.SetLimits(4u << 20, network ? 20.0 : 10.0);
        m_vq.SetLimits(8u << 20, network ? 20.0 : 6.0);
    }
    if (avformat_open_input(&format, m_path.c_str(), nullptr, nullptr) < 0) {
        Fail("cannot open");
        return false;
    }
    m_format = format;
    if (avformat_find_stream_info(format, nullptr) < 0) {
        Fail("unknown format");
        return false;
    }

    const AVCodec* codec{};
    m_video_index = av_find_best_stream(format, AVMEDIA_TYPE_VIDEO, -1, -1, &codec, 0);
#ifndef __SWITCH2__
    if (m_video_index >= 0 && codec) {
        m_vcodec = m_gpu.OpenDecoder(format->streams[m_video_index], format);
    }
#endif
    m_origin = format->start_time != AV_NOPTS_VALUE ? format->start_time / static_cast<double>(AV_TIME_BASE) : 0.0;
#ifdef __SWITCH2__
    if (m_video_index >= 0) {
        const auto st = format->streams[m_video_index];
        const auto why = m_hw.Open(format, st, m_origin);
        m_hw_on = why.empty();
        log_write("[video] %s %dx%d %.2f fps: %s%s\n", avcodec_get_name(st->codecpar->codec_id), st->codecpar->width, st->codecpar->height,
            st->avg_frame_rate.den ? av_q2d(st->avg_frame_rate) : 0.0, why.empty() ? "hardware" : "software, ", why.c_str());
        if (!m_hw_on) {
            OpenCpu();
        }
    }
    if (!m_vcodec && !m_hw_on) {
#else
    if (!m_vcodec) {
#endif
        Fail("no video this build can decode");
        return false;
    }

    if (format->duration > 0) {
        m_duration = format->duration / static_cast<double>(AV_TIME_BASE);
    }

    const auto best_audio = av_find_best_stream(format, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
    m_audio_stream = best_audio >= 0 ? best_audio : -1;
    m_audio_active = best_audio >= 0;
    m_audio_done = best_audio < 0;

    {
        SCOPED_MUTEX(&m_mutex);
        const auto vs = format->streams[m_video_index];
        char info[160];
        // no FFmpeg context when the decoder of the Switch 2 has the stream.
        std::snprintf(info, sizeof(info), "%s %dx%d, %.0f fps", m_vcodec ? m_vcodec->codec->name : avcodec_get_name(vs->codecpar->codec_id),
            m_vcodec ? m_vcodec->width : vs->codecpar->width, m_vcodec ? m_vcodec->height : vs->codecpar->height,
            vs->avg_frame_rate.den ? av_q2d(vs->avg_frame_rate) : 0.0);
        m_info = info;
        for (unsigned i = 0; i < format->nb_streams; i++) {
            const auto st = format->streams[i];
            if (st->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
                m_audio_tracks.push_back({static_cast<int>(i), StreamLabel(st, true, m_audio_tracks.size() + 1)});
            } else if (st->codecpar->codec_type == AVMEDIA_TYPE_SUBTITLE && IsTextSub(st->codecpar->codec_id)) {
                const auto sub = avcodec_find_decoder(st->codecpar->codec_id);
                auto context = sub ? avcodec_alloc_context3(sub) : nullptr;
                if (context && avcodec_parameters_to_context(context, st->codecpar) >= 0 && avcodec_open2(context, sub, nullptr) >= 0) {
                    m_sub_decoders[i] = context;
                    m_sub_tracks.push_back({static_cast<int>(i), StreamLabel(st, false, m_sub_tracks.size() + 1)});
                } else {
                    avcodec_free_context(&context);
                }
            }
        }
        for (unsigned i = 0; i < format->nb_chapters; i++) {
            const auto ch = format->chapters[i];
            const auto title = av_dict_get(ch->metadata, "title", nullptr, 0);
            m_chapters.push_back({ch->start * av_q2d(ch->time_base) - m_origin, title ? title->value : "Chapter " + std::to_string(i + 1)});
        }
    }
    LoadExternalSubs();
    log_write("[video] %s, %s, audio %s, %zu sub tracks, %zu chapters\n", m_path.c_str(), m_info.c_str(),
        best_audio >= 0 ? avcodec_get_name(format->streams[best_audio]->codecpar->codec_id) : "none", m_sub_tracks.size(), m_chapters.size());
    return true;
}

void Engine::DoSeek() {
    double target;
    bool exact, forward;
    {
        // in one step: a jump can take seconds on a slow network, and nothing of the old place may play or
        // move the clock meanwhile. m_seek_pending last: Ended() must not see the old end.
        SCOPED_MUTEX(&m_mutex);
        target = m_seek_target;
        exact = m_seek_exact;
        forward = m_seek_forward;
        m_aq.Flush();
        m_vq.Flush();
        m_frames.clear();
        m_demux_eof = false;
        m_video_done = false;
        m_audio_done = m_audio_stream < 0;
        m_seek_pending = false;
    }
    // exact: from the key frame before the target, the frames up to it are decoded and not shown.
    // fast (L/R, scrub, a tap on the bar): the nearest key frame in the direction of the jump is shown
    // at once, as a 1080p H.264 file can need seconds to decode up to an exact target.
    const auto ts = static_cast<int64_t>((target + m_origin) * AV_TIME_BASE);
    if (HasNoIndex(m_format)) {
        Packets packets;
        const auto key = ReadFromKeyFrame({m_format, m_video_index, m_origin, target, !exact && forward, m_applet ? 8 << 20 : 24 << 20},
            packets, [this] { return m_quit || m_seek_pending; });
        if (m_quit || m_seek_pending) {
            return;
        }
        if (!std::isnan(key)) {
            // no key frame ahead (the end of the file): do not jump back to the one before it.
            m_skip_until = exact || (forward && key < target) ? target : -1.0;
            for (const auto packet : packets.list) {
                Dispatch(packet);
            }
            return;
        }
    }
    const auto rc = exact ? av_seek_frame(m_format, -1, ts, AVSEEK_FLAG_BACKWARD)
        : forward ? avformat_seek_file(m_format, -1, ts, ts, INT64_MAX, 0)
        : avformat_seek_file(m_format, -1, INT64_MIN, ts, ts, 0);
    if (rc < 0 && (exact || av_seek_frame(m_format, -1, ts, AVSEEK_FLAG_BACKWARD) < 0)) {
        log_write("[video] seek to %.1f failed\n", target);
        return;
    }
    m_skip_until = exact ? target : -1.0;
}

void Engine::LogSecond() {
    const auto now = armGetSystemTick();
    if (Seconds(now - m_log_tick) < 1.0) {
        return;
    }
    m_log_tick = now;
    const auto ms = [](std::atomic<u64>& t) { return armTicksToNs(t.exchange(0)) / 1e6; };
    log_write("[video] t=%.1f %s queue a %.1f s v %.1f s (%zu pkts), shown %d dropped %d late %d, ms/s read %.0f decode %.0f scale %.0f audio %.0f wait %.0f\n",
        Clock(), Hardware() ? "hw" : "sw", m_aq.Seconds(), m_vq.Seconds(), m_vq.Size(), m_shown.exchange(0), m_dropped.exchange(0), m_late.exchange(0),
        ms(m_t_read), ms(m_t_decode), ms(m_t_scale), ms(m_t_audio), ms(m_t_wait));
}

void Engine::Dispatch(AVPacket* packet) {
    const auto index = packet->stream_index;
    const auto ts = packet->pts != AV_NOPTS_VALUE ? packet->pts : packet->dts;
    const auto time = ts == AV_NOPTS_VALUE ? std::nan("") : ts * av_q2d(m_format->streams[index]->time_base) - m_origin;
    if (index == m_video_index) {
        m_vq.Push(packet, time);
    } else if (index == m_audio_stream && m_audio_active) {
        m_aq.Push(packet, time);
    } else if (m_sub_decoders.count(index)) {
        HandleSubPacket(packet, index, std::isnan(time) ? 0.0 : time);
    }
    av_packet_unref(packet);
}

void Engine::DemuxLoop() {
    if (!OpenFile()) {
        return;
    }
    m_opened = true;
    auto packet = av_packet_alloc();
    ON_SCOPE_EXIT(av_packet_free(&packet));
    m_log_tick = armGetSystemTick();

    while (!m_quit) {
        LogSecond();
        if (m_seek_pending) {
            DoSeek();
            continue; // a newer jump can wait already
        }
        // as ffplay: stop reading only when both streams have enough, so a file that stores the picture
        // far ahead of the sound (or the reverse) does not starve the other stream; Over() caps the memory.
        const bool enough = (!m_audio_active || m_aq.Full()) && m_vq.Full();
        if (m_demux_eof || enough || m_aq.Over() || m_vq.Over()) {
            svcSleepThread(m_demux_eof ? 20'000'000 : 5'000'000);
            continue;
        }

        const auto t0 = armGetSystemTick();
        const auto rc = av_read_frame(m_format, packet);
        m_t_read += armGetSystemTick() - t0;
        if (rc < 0) {
            if (rc != AVERROR(EAGAIN)) {
                m_demux_eof = true;
            }
            continue;
        }

        Dispatch(packet);
    }
}

} // namespace sphaira::video
