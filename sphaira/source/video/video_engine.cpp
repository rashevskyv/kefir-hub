#include "video_engine.hpp"
#include "defines.hpp"
#include "log.hpp"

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
    if (start > 0) {
        Seek(start);
    }
    const auto spawn = [this](int bit, Thread& thread, void(*fn)(void*)) {
        if (R_SUCCEEDED(threadCreate(&thread, fn, this, nullptr, STACK, 0x2C, -2))) {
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
void Engine::AudioSync(double heard) {
    heard += m_audio_delay;
    SCOPED_MUTEX(&m_mutex);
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
    if (m_video_index >= 0 && codec) {
        m_vcodec = avcodec_alloc_context3(codec);
        if (m_vcodec && avcodec_parameters_to_context(m_vcodec, format->streams[m_video_index]->codecpar) >= 0) {
            m_vcodec->thread_count = 6;
            m_vcodec->thread_type = FF_THREAD_FRAME | FF_THREAD_SLICE;
            if (avcodec_open2(m_vcodec, codec, nullptr) < 0) {
                avcodec_free_context(&m_vcodec);
            }
        } else {
            avcodec_free_context(&m_vcodec);
        }
    }
    if (!m_vcodec) {
        Fail("no video this build can decode");
        return false;
    }

    m_origin = format->start_time != AV_NOPTS_VALUE ? format->start_time / static_cast<double>(AV_TIME_BASE) : 0.0;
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
        std::snprintf(info, sizeof(info), "%s %dx%d, %.0f fps", m_vcodec->codec->name, m_vcodec->width, m_vcodec->height,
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

// movie.srt, movie.en.srt, ... next to the video.
void Engine::LoadExternalSubs() {
    const auto slash = m_path.find_last_of('/');
    const auto dir = slash == std::string::npos ? std::string{"."} : m_path.substr(0, slash + 1);
    const auto name = slash == std::string::npos ? m_path : m_path.substr(slash + 1);
    const auto stem = name.substr(0, name.find_last_of('.'));
    const auto handle = opendir(dir.c_str());
    if (!handle) {
        return;
    }
    int count = 0;
    while (const auto entry = readdir(handle)) {
        const std::string file = entry->d_name;
        if (count >= 8 || file.size() < stem.size() + 4 || file.compare(0, stem.size(), stem) != 0) {
            continue;
        }
        auto ext = file.substr(file.size() - 4);
        for (auto& c : ext) {
            c = std::tolower(static_cast<unsigned char>(c));
        }
        if (ext != ".srt") {
            continue;
        }
        std::string data;
        if (const auto f = std::fopen((dir + file).c_str(), "rb")) {
            char buf[4096];
            size_t got;
            while (data.size() < (4u << 20) && (got = std::fread(buf, 1, sizeof(buf), f)) > 0) {
                data.append(buf, got);
            }
            std::fclose(f);
        }
        auto cues = ParseSrt(data);
        if (!cues.empty()) {
            const int id = EXTERNAL_BASE + count++;
            SCOPED_MUTEX(&m_mutex);
            m_cues[id] = std::move(cues);
            m_sub_tracks.push_back({id, file});
        }
    }
    closedir(handle);
}

void Engine::HandleSubPacket(AVPacket* packet, int stream, double base) {
    AVSubtitle sub{};
    int got = 0;
    const auto tb = av_q2d(m_format->streams[stream]->time_base);
    if (avcodec_decode_subtitle2(m_sub_decoders[stream], &sub, &got, packet) < 0 || !got) {
        return;
    }
    const auto start = base + sub.start_display_time / 1000.0;
    double end = start + 4.0;
    if (sub.end_display_time && sub.end_display_time != UINT32_MAX) {
        end = base + sub.end_display_time / 1000.0;
    } else if (packet->duration > 0) {
        end = start + packet->duration * tb;
    }
    std::string text;
    for (unsigned i = 0; i < sub.num_rects; i++) {
        const auto r = sub.rects[i];
        if (r->type == SUBTITLE_ASS && r->ass) {
            text += AssEventText(r->ass) + "\n";
        } else if (r->type == SUBTITLE_TEXT && r->text) {
            text += StripMarkup(r->text) + "\n";
        }
    }
    avsubtitle_free(&sub);
    while (!text.empty() && text.back() == '\n') {
        text.pop_back();
    }
    if (!text.empty() && end > start) {
        SCOPED_MUTEX(&m_mutex);
        InsertCue(m_cues[stream], {start, end, std::move(text)});
    }
}

void Engine::DoSeek(double target) {
    // flags first: Ended() must not see the old end while the seek is on its way.
    m_demux_eof = false;
    m_video_done = false;
    m_audio_done = m_audio_stream < 0;
    m_seek_pending = false;
    // exact: from the key frame before the target, the frames up to it are decoded and not shown.
    // fast (L/R, scrub, a tap on the bar): the nearest key frame in the direction of the jump is shown
    // at once, as a 1080p H.264 file can need seconds to decode up to an exact target.
    const auto ts = static_cast<int64_t>((target + m_origin) * AV_TIME_BASE);
    const bool exact = m_seek_exact;
    const auto rc = exact ? av_seek_frame(m_format, -1, ts, AVSEEK_FLAG_BACKWARD)
        : m_seek_forward ? avformat_seek_file(m_format, -1, ts, ts, INT64_MAX, 0)
        : avformat_seek_file(m_format, -1, INT64_MIN, ts, ts, 0);
    if (rc < 0 && (exact || av_seek_frame(m_format, -1, ts, AVSEEK_FLAG_BACKWARD) < 0)) {
        log_write("[video] seek to %.1f failed\n", target);
        return;
    }
    m_skip_until = exact ? target : -1.0;
    m_aq.Flush();
    m_vq.Flush();
    SCOPED_MUTEX(&m_mutex);
    m_frames.clear();
}

void Engine::LogSecond() {
    const auto now = armGetSystemTick();
    if (Seconds(now - m_log_tick) < 1.0) {
        return;
    }
    m_log_tick = now;
    const auto ms = [](std::atomic<u64>& t) { return armTicksToNs(t.exchange(0)) / 1e6; };
    log_write("[video] t=%.1f queue a %.1f s v %.1f s (%zu pkts), shown %d dropped %d late %d, ms/s read %.0f decode %.0f scale %.0f audio %.0f wait %.0f\n",
        Clock(), m_aq.Seconds(), m_vq.Seconds(), m_vq.Size(), m_shown.exchange(0), m_dropped.exchange(0), m_late.exchange(0),
        ms(m_t_read), ms(m_t_decode), ms(m_t_scale), ms(m_t_audio), ms(m_t_wait));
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
            DoSeek(m_seek_target);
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

        const auto index = packet->stream_index;
        const auto stream = m_format->streams[index];
        const auto ts = packet->pts != AV_NOPTS_VALUE ? packet->pts : packet->dts;
        const auto time = ts == AV_NOPTS_VALUE ? std::nan("") : ts * av_q2d(stream->time_base) - m_origin;
        if (index == m_video_index) {
            m_vq.Push(packet, time);
        } else if (index == m_audio_stream && m_audio_active) {
            m_aq.Push(packet, time);
        } else if (m_sub_decoders.count(index)) {
            HandleSubPacket(packet, index, std::isnan(time) ? 0.0 : time);
        }
        av_packet_unref(packet);
    }
}

} // namespace sphaira::video
