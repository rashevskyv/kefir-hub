// Switch 2: the hardware decoder (video_hw2.hpp) and what the video thread does with it.

#include "video_engine.hpp"
#include "defines.hpp"
#include "log.hpp"

#include <cmath>
#include <cstdlib>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavcodec/bsf.h>
#include <libavformat/avformat.h>
}

namespace sphaira::video {
namespace {

// the H.264, VP8 and VP9 decoder stops without an error on more than this.
constexpr int MAX_WIDTH = 1920, MAX_HEIGHT = 1088;
constexpr int MAX_AV1_WIDTH = 3840, MAX_AV1_HEIGHT = 2160;
constexpr u64 MAX_SAMPLE_SIZE = 16 * 1024 * 1024;
constexpr u64 WAIT_NS = 5'000'000;
constexpr u64 STUCK_NS = 2'000'000'000; // nothing taken and no picture for this long
constexpr u64 ENDED_NS = 300'000'000;   // after the last packet, silence is the end
constexpr int MAX_UNANSWERED = 100;     // this many packets without a picture: none will come
constexpr int MAX_SKIPPED = 300;        // no key frame for this long: the file does not say which they are
constexpr int MAX_ERRORS = 8;           // damaged packets in a row
constexpr double TIME_SHIFT = 10.0;     // files can start a little before 0, the decoder wants no negative time
constexpr s64 TIME_TOLERANCE = 2000;    // us
constexpr s64 MAX_SENT_AGE = 1'000'000; // us
constexpr double RETRY_AFTER = 10.0;    // s: two failures closer than this are the file's fault

// SPS and PPS, each after a 00 00 00 01 start code, out of Annex B extradata.
auto H264Headers(const u8* data, int size, std::vector<u8>& out) -> bool {
    const auto zeros = [&](int i) { return i + 2 < size && !data[i] && !data[i + 1]; };
    bool sps{}, pps{};
    for (int i = 0; i < size;) {
        if (!zeros(i) || data[i + 2] != 1) {
            i++;
            continue;
        }
        const auto start = i + 3;
        for (i = start; i < size && !(zeros(i) && data[i + 2] <= 1); i++) {}
        const auto type = start < size ? data[start] & 0x1F : 0;
        if (type != 7 && type != 8) {
            continue;
        }
        sps |= type == 7;
        pps |= type == 8;
        out.insert(out.end(), {0, 0, 0, 1});
        out.insert(out.end(), data + start, data + i);
    }
    return sps && pps;
}

auto Rate(AVRational rate) -> double { return rate.num > 0 && rate.den > 0 ? av_q2d(rate) : 0.0; }

} // namespace

auto HwDecoder::Open(AVFormatContext* format, AVStream* stream, double origin) -> std::string {
    Close();
    const auto par = stream->codecpar;
    const char* filter_name = "null";
    switch (par->codec_id) {
        case AV_CODEC_ID_H264: m_config.codec = ViddecCodec_H264; filter_name = "h264_mp4toannexb"; break;
        case AV_CODEC_ID_VP8: m_config.codec = ViddecCodec_Vp8; break;
        case AV_CODEC_ID_VP9: m_config.codec = ViddecCodec_Vp9; filter_name = "vp9_superframe_split"; break;
        case AV_CODEC_ID_AV1: m_config.codec = ViddecCodec_Av1; break;
        default: return "no hardware decoder for this codec";
    }
    if (par->format != AV_PIX_FMT_YUV420P && par->format != AV_PIX_FMT_YUVJ420P) {
        return "not 8-bit 4:2:0";
    }
    if (par->field_order > AV_FIELD_PROGRESSIVE) {
        return "interlaced";
    }

    // files without a fixed rate (phones) guess a lot more than there is: the average is lower then.
    auto rate = Rate(av_guess_frame_rate(format, stream, nullptr));
    if (const auto average = Rate(stream->avg_frame_rate); average > 0 && average < rate) {
        rate = average;
    }
    const bool large = par->width > MAX_WIDTH || par->height > MAX_HEIGHT;
    const bool av1 = par->codec_id == AV_CODEC_ID_AV1;
    if (large && (!av1 || par->width > MAX_AV1_WIDTH || par->height > MAX_AV1_HEIGHT)) {
        return "too large for the decoder";
    }
    if (!large && rate > VIDEO_DECODER_MAX_FRAME_RATE + 0.5) {
        return "too many frames per second for the decoder";
    }

    const auto filter = av_bsf_get_by_name(filter_name);
    if (!filter || av_bsf_alloc(filter, &m_filter) < 0 || avcodec_parameters_copy(m_filter->par_in, par) < 0) {
        Close();
        return std::string{"no packet filter "} + filter_name;
    }
    m_filter->time_base_in = stream->time_base;
    if (av_bsf_init(m_filter) < 0) {
        Close();
        return std::string{"packet filter "} + filter_name + " failed";
    }

    m_h264 = par->codec_id == AV_CODEC_ID_H264;
    m_headers.clear();
    if (m_h264 && !H264Headers(m_filter->par_out->extradata, m_filter->par_out->extradata_size, m_headers)) {
        Close();
        return "no H.264 headers";
    }

    // H.264 is made of blocks of 16: 1080 lines are 1088, without room for them it gets stuck.
    const int align = m_h264 ? 16 : 2;
    m_config.width = (par->width + align - 1) / align * align;
    m_config.height = (par->height + align - 1) / align * align;
    m_config.max_sample_size = MAX_SAMPLE_SIZE;
    m_config.codec_config = m_headers.empty() ? nullptr : m_headers.data();
    m_config.codec_config_size = m_headers.size();
    m_config.frame_rate = rate >= 1.0 && rate <= VIDEO_DECODER_MAX_FRAME_RATE + 0.5 ? std::lround(rate) : 0;
    m_tb = av_q2d(stream->time_base);
    m_origin = origin;

    if (!Create()) {
        char why[64];
        std::snprintf(why, sizeof(why), "the decoder does not open: 0x%X", m_rc);
        Close();
        return why;
    }
    return {};
}

auto HwDecoder::Create() -> bool {
    m_rc = videoDecoderCreate(&m_decoder, &m_config);
    if (R_FAILED(m_rc) && m_config.frame_rate) {
        // more than there is for this size: 0 takes what there is.
        m_config.frame_rate = 0;
        m_rc = videoDecoderCreate(&m_decoder, &m_config);
    }
    m_open = R_SUCCEEDED(m_rc);
    return m_open;
}

bool HwDecoder::Reopen() {
    Clear();
    m_worked = false;
    if (m_open) {
        videoDecoderClose(&m_decoder);
        m_open = false;
    }
    av_bsf_flush(m_filter);
    return Create();
}

void HwDecoder::Close() {
    Clear();
    m_worked = false;
    if (m_open) {
        videoDecoderClose(&m_decoder); // waits for the service to give the work memory back
        m_open = false;
    }
    av_bsf_free(&m_filter);
}

void HwDecoder::Clear() {
    Release();
    for (auto& packet : m_queue) {
        av_packet_free(&packet);
    }
    m_queue.clear();
    m_sent.clear();
    m_submitted = 0;
    m_unanswered = m_skipped = m_empty = 0;
    m_has_key = m_complete = m_finished = m_last = m_used = m_has_picture = false;
}

void HwDecoder::Flush() {
    const bool used = m_used;
    Clear();
    av_bsf_flush(m_filter);
    // videoDecoderFlush() would also forget the image that is waited for, which is not used again then.
    if (used) {
        m_rc = viddecDecoderFlush(&m_decoder.decoder);
        if (R_FAILED(m_rc)) {
            log_write("[video] the decoder does not flush: 0x%X\n", m_rc);
        }
    }
}

int HwDecoder::Send(const AVPacket* packet) {
    auto in = packet ? av_packet_clone(packet) : nullptr;
    if (packet && !in) {
        return AVERROR(ENOMEM);
    }
    auto rc = av_bsf_send_packet(m_filter, in);
    av_packet_free(&in);

    while (rc >= 0) {
        auto out = av_packet_alloc();
        rc = out ? av_bsf_receive_packet(m_filter, out) : AVERROR(ENOMEM);
        m_has_key |= rc >= 0 && (out->flags & AV_PKT_FLAG_KEY);
        // some are only side data.
        if (rc < 0 || !out->size) {
            av_packet_free(&out);
        } else if (!m_has_key) {
            // what comes before the first key frame cannot be decoded.
            av_packet_free(&out);
            rc = ++m_skipped > MAX_SKIPPED ? AVERROR_INVALIDDATA : 0;
        } else {
            m_queue.push_back(out);
        }
    }

    m_complete |= !packet;
    return rc == AVERROR(EAGAIN) || rc == AVERROR_EOF ? 0 : rc;
}

int HwDecoder::Submit() {
    // it has to be told which one is the last, so one is always kept back.
    if (m_queue.size() < (m_complete ? 1u : 2u)) {
        return 1;
    }
    auto packet = m_queue.front();
    auto pts = packet->pts;
    if (pts == AV_NOPTS_VALUE) {
        if (m_h264) {
            return AVERROR(ENOSYS); // the pictures are not in the order of dts
        }
        pts = packet->dts != AV_NOPTS_VALUE ? packet->dts : 0; // a hidden part of a VP9 superframe
    }

    const auto time = pts * m_tb - m_origin;
    const auto us = std::max<s64>(std::llround((time + TIME_SHIFT) * 1e6), 0);
    const bool last = m_complete && m_queue.size() == 1;
    const auto session = &m_decoder.decoder;
    while (true) {
        u64 taken{};
        const auto left = static_cast<size_t>(packet->size) - m_submitted;
        m_rc = viddecDecoderSubmit(session, packet->data + m_submitted, left, us * 1000, last, &taken);
        if (R_SUCCEEDED(m_rc)) {
            m_used = true;
            if (taken && taken < left) { // 0 is all of it too
                m_submitted += taken;
                continue;
            }
            break;
        }
        if (m_rc == VIDDEC_RESULT_SUBMIT_BUSY) {
            eventWait(&session->submission_ready, WAIT_NS);
            return AVERROR(EAGAIN);
        }
        log_write("[video] the decoder takes no data: 0x%X\n", m_rc);
        return AVERROR_EXTERNAL;
    }
    m_submitted = 0;

    // some are only there for those that follow, such as what was cut off.
    if (packet->pts != AV_NOPTS_VALUE) {
        m_sent.push_back({us, time, !(packet->flags & AV_PKT_FLAG_DISCARD)});
    }
    m_unanswered++;
    m_finished |= last;
    av_packet_free(&packet);
    m_queue.pop_front();
    return 0;
}

int HwDecoder::Receive(const std::function<bool()>& abort) {
    Release();
    auto progress = armGetSystemTick();
    while (!abort()) {
        if (m_last) {
            return AVERROR_EOF;
        }

        VideoFrame frame;
        const auto rc = videoDecoderGetFrame(&m_decoder, &frame, m_finished ? WAIT_NS : 0);
        if (R_SUCCEEDED(rc)) {
            m_empty = 0;
            const s64 us = frame.timestamp_ns / 1000;
            int found = -1;
            for (int i = 0; i < static_cast<int>(m_sent.size()); i++) {
                const auto distance = std::llabs(m_sent[i].us - us);
                if (distance <= TIME_TOLERANCE && (found < 0 || distance < std::llabs(m_sent[found].us - us))) {
                    found = i;
                }
            }
            // unknown: from before a flush, it must never be shown.
            Sent sent{};
            if (found >= 0) {
                sent = m_sent[found];
                m_sent.erase(m_sent.begin() + found);
                std::erase_if(m_sent, [us](const Sent& e) { return e.us + MAX_SENT_AGE <= us; });
                m_unanswered = 0;
            }
            // the last one that it was given is not always the last one to be shown.
            m_last = m_finished && frame.end_of_stream && std::ranges::none_of(m_sent, &Sent::shown);
            if (found >= 0 && sent.shown && frame.width && frame.height) {
                m_frame = frame;
                m_held = true;
                m_time = sent.time;
                m_worked = m_has_picture = true;
                return 0;
            }
            videoDecoderReleaseFrame(&m_decoder, &frame);
            progress = armGetSystemTick();
        } else if (R_VALUE(rc) != KERNELRESULT(TimedOut)) {
            m_rc = rc;
            log_write("[video] no picture from the decoder: 0x%X\n", rc);
            if (++m_empty > VIDDEC_MAX_IMAGES) {
                return AVERROR_EXTERNAL;
            }
        }
        if (m_unanswered > MAX_UNANSWERED) {
            return AVERROR(ETIMEDOUT);
        }

        if (!m_finished) {
            const auto submitted = Submit();
            if (submitted == 0) {
                progress = armGetSystemTick();
                continue;
            }
            if (submitted == 1) {
                return AVERROR(EAGAIN);
            }
            if (submitted != AVERROR(EAGAIN)) {
                return submitted;
            }
        }

        const auto idle = armTicksToNs(armGetSystemTick() - progress);
        if (m_finished && idle >= ENDED_NS) {
            return AVERROR_EOF;
        }
        if (idle >= STUCK_NS) {
            return AVERROR(ETIMEDOUT);
        }
    }
    return AVERROR(EAGAIN);
}

bool HwDecoder::Copy(std::vector<u8>& out) {
    // two pixels share their colour, the last one of an odd size too.
    auto frame = m_frame;
    frame.width = (frame.width + 1) / 2 * 2;
    frame.height = (frame.height + 1) / 2 * 2;
    const auto luma = static_cast<size_t>(frame.width) * frame.height;
    out.resize(luma + luma / 2);
    m_rc = videoDecoderCopyFrame(&m_decoder, &frame, out.data(), frame.width, out.data() + luma, frame.width);
    if (R_FAILED(m_rc)) {
        log_write("[video] cannot copy a picture: 0x%X\n", m_rc);
        return false;
    }
    return true;
}

void HwDecoder::Release() {
    if (m_held) {
        videoDecoderReleaseFrame(&m_decoder, &m_frame);
        m_held = false;
    }
}

// the CPU decoder: m_vcodec stays null when it does not open.
void Engine::OpenCpu() {
    const auto par = m_format->streams[m_video_index]->codecpar;
    const auto codec = avcodec_find_decoder(par->codec_id);
    m_vcodec = codec ? avcodec_alloc_context3(codec) : nullptr;
    if (m_vcodec && avcodec_parameters_to_context(m_vcodec, par) >= 0) {
        m_vcodec->thread_count = 6;
        m_vcodec->thread_type = FF_THREAD_FRAME | FF_THREAD_SLICE;
        if (avcodec_open2(m_vcodec, codec, nullptr) < 0) {
            avcodec_free_context(&m_vcodec);
        }
    } else {
        avcodec_free_context(&m_vcodec);
    }
}

// The video thread while the hardware decodes. false: the player closes (or nothing can show the file).
// true: the CPU decoder is open and a jump to the same place is on the way; serial is the one of now.
bool Engine::HardwareLoop(int& serial) {
    const auto stream = m_format->streams[m_video_index];
    const auto aspect_ratio = av_guess_sample_aspect_ratio(m_format, stream, nullptr);
    const float aspect = aspect_ratio.num > 0 && aspect_ratio.den > 0 ? static_cast<float>(av_q2d(aspect_ratio)) : 1.f;
    const auto rotation = GetRotation(stream);
    const auto par = stream->codecpar;
    // most files do not say what they are: the size tells, as for the CPU decoder.
    const auto matrix = par->color_space == AVCOL_SPC_BT2020_NCL || par->color_space == AVCOL_SPC_BT2020_CL ? Matrix::BT2020
        : par->color_space == AVCOL_SPC_BT709 ? Matrix::BT709
        : par->color_space != AVCOL_SPC_UNSPECIFIED ? Matrix::BT601
        : par->height >= 720 || par->width >= 1280 ? Matrix::BT709 : Matrix::BT601;
    const bool full_range = par->color_range == AVCOL_RANGE_JPEG || par->format == AV_PIX_FMT_YUVJ420P;
    // a 4K picture is 12 MB.
    const size_t limit = par->width * par->height > MAX_WIDTH * MAX_HEIGHT ? 4 : 8;

    int late_run{}, errors{};
    bool drained{}, can_flush{true};
    double failed_at{-RETRY_AFTER * 2};

    const auto stop = [&] { return m_quit || serial != m_vq.serial; };

    while (!m_quit && !m_failed) {
        const bool eof = m_demux_eof; // before the pop: eof then empty means nothing more comes
        PacketQueue::Item item;
        const bool got = m_vq.Pop(item);
        ON_SCOPE_EXIT(av_packet_free(&item.pkt));
        if (!got && (!eof || drained)) {
            svcSleepThread(5'000'000);
            continue;
        }

        bool failed{};
        if (got && item.serial != serial) {
            serial = item.serial;
            drained = false;
            late_run = errors = 0;
            m_video_done = false;
            if (m_hw.Finished() || !can_flush) {
                failed = !m_hw.Reopen(); // opened again for the packet
            } else {
                m_hw.Flush();
            }
        }
        drained |= !got;

        int rc = AVERROR(EAGAIN);
        if (!failed) {
            if (const auto sent = m_hw.Send(got ? item.pkt : nullptr); sent < 0 && ++errors >= MAX_ERRORS) {
                rc = sent;
                failed = true;
            }
        }

        while (!failed && !stop()) {
            auto t0 = armGetSystemTick();
            rc = m_hw.Receive(stop);
            m_t_decode += armGetSystemTick() - t0;
            if (rc < 0) {
                failed = rc != AVERROR(EAGAIN) && rc != AVERROR_EOF;
                break;
            }
            errors = 0;

            const auto time = m_hw.Time();
            if (time < m_skip_until) {
                continue; // between the key frame and the target of a jump
            }
            // too late to be shown is not worth copying, but a picture now and then must show.
            if (!m_paused && time < Clock() - 0.2) {
                m_late++;
                if (++late_run < 8) {
                    m_dropped++;
                    continue;
                }
            }
            late_run = 0;

            t0 = armGetSystemTick();
            Frame out{time, m_hw.Width(), m_hw.Height(), serial, TakeBuffer(), rotation};
            out.nv12 = true;
            out.aspect = aspect;
            out.matrix = matrix;
            out.full_range = full_range;
            if (!m_hw.Copy(out.rgba)) {
                failed = true;
                break;
            }
            m_hw.Release(); // the decoder has few pictures
            m_t_scale += armGetSystemTick() - t0;
            m_shown++;
            PushFrame(out, limit, serial);
        }

        if (!failed) {
            if (!got && !stop()) {
                m_video_done = true;
            }
            continue;
        }

        const auto position = Clock();
        const auto result = m_hw.LastResult();
        // it does work, but the console may have slept, or it did not get over a jump: once more.
        if (m_hw.Worked() && std::abs(position - failed_at) > RETRY_AFTER) {
            failed_at = position;
            can_flush &= rc != AVERROR(ETIMEDOUT) || m_hw.HasPicture();
            if (m_hw.Reopen()) {
                log_write("[video] hardware decoding failed (error %d, result 0x%X), the decoder is open again at %.1f s\n", rc, result, position);
                errors = 0;
                Seek(position, true);
                continue;
            }
        }

        log_write("[video] hardware decoding failed (error %d, result 0x%X), software from %.1f s\n", rc, result, position);
        m_hw.Close();
        m_hw_on = false;
        OpenCpu();
        if (!m_vcodec) {
            Fail("no video this build can decode");
            return false;
        }
        Seek(position, true);
        return true;
    }
    return false;
}

} // namespace sphaira::video
