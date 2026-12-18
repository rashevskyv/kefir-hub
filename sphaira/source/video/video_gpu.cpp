// Switch 1 video output of the engine (see video_gpu.hpp). The decoder setup and the picture layout
// follow Fire 1.1.4 (plugins/video/source/player_video.cpp), in our engine.

#include "video_gpu.hpp"
#include "log.hpp"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/buffer.h>
#include <libavutil/display.h>
#include <libavutil/hwcontext.h>
#include <libavutil/hwcontext_nvtegra.h>
#include <libavutil/pixdesc.h>
#include <libswscale/swscale.h>
}

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <malloc.h>

namespace sphaira::video {
namespace {

// a 4k frame is 12 MiB, or twice that in hdr.
constexpr size_t FRAMES = 5, FRAMES_BIG = 3, FRAMES_APPLET = 3;

auto MakeRef(AVBufferRef* owner, AVBufferRef* memory, AVBufferRef* context = nullptr) -> std::shared_ptr<FrameRef> {
    auto ref = std::make_shared<FrameRef>();
    ref->owner = av_buffer_ref(owner);
    ref->memory = av_buffer_ref(memory);
    ref->context = context ? av_buffer_ref(context) : nullptr;
    if (!ref->owner || !ref->memory || (context && !ref->context)) {
        return nullptr; // ~FrameRef gives back what was taken
    }
    return ref;
}

// a buffer of the pool only holds a reference to the memory, as the memory of a pool's buffer cannot
// be kept without keeping the buffer from being used again.
auto AllocSurface(size_t size) -> AVBufferRef* {
    const auto free_memory = [](void*, uint8_t* data) {
        std::free(data);
    };
    const auto free_surface = [](void*, uint8_t* data) {
        av_buffer_unref(reinterpret_cast<AVBufferRef**>(data));
        av_free(data);
    };

    auto surface = static_cast<AVBufferRef**>(av_mallocz(sizeof(AVBufferRef*)));
    auto data = static_cast<uint8_t*>(memalign(0x1000, size));
    if (surface && data) {
        std::memset(data, 0, size);
        *surface = av_buffer_create(data, size, free_memory, nullptr, 0);
    }
    if (!surface || !*surface) {
        std::free(data);
        av_free(surface);
        return nullptr;
    }

    auto out = av_buffer_create(reinterpret_cast<uint8_t*>(surface), sizeof(AVBufferRef*), free_surface, nullptr, 0);
    if (!out) {
        free_surface(nullptr, reinterpret_cast<uint8_t*>(surface));
    }
    return out;
}

auto HasHardware(const AVCodec* decoder) -> bool {
    // the console does not let us use its jpeg engine.
    if (decoder->id == AV_CODEC_ID_MJPEG) {
        return false;
    }
    for (int i = 0; const auto config = avcodec_get_hw_config(decoder, i); i++) {
        if (config->device_type == AV_HWDEVICE_TYPE_NVTEGRA && (config->methods & AV_CODEC_HW_CONFIG_METHOD_HW_DEVICE_CTX)) {
            return true;
        }
    }
    return false;
}

auto GetFormat(AVCodecContext* codec, const AVPixelFormat* formats) -> AVPixelFormat {
    for (auto format = formats; *format != AV_PIX_FMT_NONE; format++) {
        if (*format == AV_PIX_FMT_NVTEGRA && codec->hw_device_ctx) {
            return *format;
        }
    }

    // a profile that the hardware does not have.
    if (codec->hw_device_ctx) {
        static_cast<GpuOut*>(codec->opaque)->Lost();
    }
    for (auto format = formats; *format != AV_PIX_FMT_NONE; format++) {
        const auto descriptor = av_pix_fmt_desc_get(*format);
        if (descriptor && !(descriptor->flags & AV_PIX_FMT_FLAG_HWACCEL)) {
            return *format;
        }
    }
    return AV_PIX_FMT_NONE;
}

auto GetRotation(const AVStream* stream) -> int {
    const auto parameters = stream->codecpar;
    const auto data = av_packet_side_data_get(parameters->coded_side_data, parameters->nb_coded_side_data, AV_PKT_DATA_DISPLAYMATRIX);
    if (!data || data->size < sizeof(int32_t) * 9) {
        return 0;
    }
    // the matrix turns counterclockwise.
    const auto angle = -av_display_rotation_get(reinterpret_cast<const int32_t*>(data->data));
    return std::isnan(angle) ? 0 : ((static_cast<int>(std::lrint(angle / 90.0)) % 4 + 4) % 4) * 90;
}

} // namespace

FrameRef::~FrameRef() {
    av_buffer_unref(&owner);
    av_buffer_unref(&memory);
    av_buffer_unref(&context); // last, the pool of owner may be its.
}

auto RefMemory(const GpuFrame& frame) -> void* {
    return av_buffer_ref(frame.ref->memory);
}

void UnrefMemory(void* ref) {
    auto buffer = static_cast<AVBufferRef*>(ref);
    av_buffer_unref(&buffer);
}

GpuOut::~GpuOut() {
    sws_freeContext(m_scaler);
    av_buffer_pool_uninit(&m_surfaces);
    av_buffer_unref(&m_device);
}

auto GpuOut::Limit(const GpuFrame& frame, bool applet) -> size_t {
    if (applet) {
        return FRAMES_APPLET;
    }
    return static_cast<u64>(frame.width) * frame.height > 2048 * 1152 ? FRAMES_BIG : FRAMES;
}

auto GpuOut::OpenDecoder(AVStream* stream, AVFormatContext* format) -> AVCodecContext* {
    const auto decoder = avcodec_find_decoder(stream->codecpar->codec_id);
    auto codec = decoder ? avcodec_alloc_context3(decoder) : nullptr;
    if (!codec || avcodec_parameters_to_context(codec, stream->codecpar) < 0) {
        avcodec_free_context(&codec);
        return nullptr;
    }

    codec->pkt_timebase = stream->time_base;
    codec->framerate = av_guess_frame_rate(format, stream, nullptr);
    codec->opaque = this;
    codec->get_format = GetFormat;
    m_lost = false;
    m_errors = 0;

    bool hardware = m_allow && HasHardware(decoder);
    if (hardware && !m_device) {
        if (const auto rc = av_hwdevice_ctx_create(&m_device, AV_HWDEVICE_TYPE_NVTEGRA, nullptr, nullptr, 0); rc < 0) {
            log_write("[video] no hardware decoding: %d\n", rc);
            m_allow = hardware = false;
        }
    }
    if (hardware) {
        codec->hw_device_ctx = av_buffer_ref(m_device);
        codec->thread_count = 1;
    } else {
        // one for each core that homebrew has.
        codec->thread_count = 3;
    }

    SetFfmpegThreads(true);
    const auto rc = avcodec_open2(codec, decoder, nullptr);
    SetFfmpegThreads(false);
    if (rc < 0) {
        log_write("[video] cannot open the video decoder %s: %d\n", decoder->name, rc);
        avcodec_free_context(&codec);
        if (hardware) {
            m_allow = false; // as Fire: a decoder that will not open (low memory, no channel) falls to the CPU
            return OpenDecoder(stream, format);
        }
        return nullptr;
    }
    log_write("[video] decoder %s, %s\n", decoder->name, hardware ? "hardware" : "software");
    m_hardware = hardware;
    return codec;
}

bool GpuOut::Make(AVFrame* frame, const AVStream* stream, const AVFormatContext* format, GpuFrame& out) {
    out.rotation = GetRotation(stream);
    const auto aspect = av_guess_sample_aspect_ratio(const_cast<AVFormatContext*>(format), const_cast<AVStream*>(stream), frame);
    out.pixel_aspect = aspect.num > 0 && aspect.den > 0 ? static_cast<float>(av_q2d(aspect)) : 1.f;

    out.full_range = frame->color_range == AVCOL_RANGE_JPEG;
    switch (frame->color_trc) {
        case AVCOL_TRC_SMPTE2084: out.transfer = Transfer::PQ; break;
        case AVCOL_TRC_ARIB_STD_B67: out.transfer = Transfer::HLG; break;
        default: out.transfer = Transfer::SDR; break;
    }
    switch (frame->colorspace) {
        case AVCOL_SPC_BT709: out.matrix = Matrix::BT709; break;
        case AVCOL_SPC_BT2020_NCL:
        case AVCOL_SPC_BT2020_CL: out.matrix = Matrix::BT2020; break;
        case AVCOL_SPC_FCC:
        case AVCOL_SPC_BT470BG:
        case AVCOL_SPC_SMPTE170M:
        case AVCOL_SPC_SMPTE240M: out.matrix = Matrix::BT601; break;
        default:
            // most files do not say, this is what they mean.
            if (out.transfer != Transfer::SDR) {
                out.matrix = Matrix::BT2020;
            } else {
                out.matrix = frame->height >= 720 || frame->width >= 1280 ? Matrix::BT709 : Matrix::BT601;
            }
            break;
    }

    return frame->format == AV_PIX_FMT_NVTEGRA ? MakeHardware(frame, out) : MakeSoftware(frame, out);
}

bool GpuOut::MakeHardware(AVFrame* frame, GpuFrame& out) {
    const auto frames = reinterpret_cast<const AVHWFramesContext*>(frame->hw_frames_ctx->data);
    if (frames->sw_format != AV_PIX_FMT_NV12 && frames->sw_format != AV_PIX_FMT_P010) {
        return false;
    }

    const auto surface = reinterpret_cast<const AVNVTegraFrame*>(frame->buf[0]->data);
    const auto map = av_nvtegra_frame_get_fbuf_map(frame);
    auto ref = MakeRef(frame->buf[0], surface->map_ref, frame->hw_frames_ctx);
    if (!ref) {
        return false;
    }

    // a new size can get a frames context at the same address, the layout depends on what it holds too.
    const auto shape = (static_cast<u64>(frames->width) << 40) | (static_cast<u64>(frames->height) << 16) |
        (static_cast<u64>(frames->sw_format) << 1) | static_cast<u64>(map->is_linear);
    if (m_key != frames || m_shape != shape) {
        m_key = frames;
        m_shape = shape;
        m_generation++;
    }

    out.ref = std::move(ref);
    out.generation = m_generation;
    out.p010 = frames->sw_format == AV_PIX_FMT_P010;
    out.memory = av_nvtegra_map_get_addr(map);
    out.memory_size = av_nvtegra_map_get_size(map);
    out.is_linear = map->is_linear;
    for (int i = 0; i < 2; i++) {
        out.offset[i] = frame->data[i] - static_cast<const uint8_t*>(out.memory);
        out.pitch[i] = frame->linesize[i];
    }
    out.x = frame->crop_left;
    out.y = frame->crop_top;
    out.width = frame->width - frame->crop_left;
    out.height = frame->height - frame->crop_top;
    out.plane_height = FFALIGN(frames->height, 2);
    return true;
}

bool GpuOut::MakeSoftware(AVFrame* frame, GpuFrame& out) {
    auto format = static_cast<AVPixelFormat>(frame->format);
    // these are the same, but swscale would change their range.
    switch (format) {
        case AV_PIX_FMT_YUVJ420P: format = AV_PIX_FMT_YUV420P; out.full_range = true; break;
        case AV_PIX_FMT_YUVJ422P: format = AV_PIX_FMT_YUV422P; out.full_range = true; break;
        case AV_PIX_FMT_YUVJ444P: format = AV_PIX_FMT_YUV444P; out.full_range = true; break;
        default: break;
    }

    const auto descriptor = av_pix_fmt_desc_get(format);
    if (!descriptor || (descriptor->flags & AV_PIX_FMT_FLAG_HWACCEL)) {
        return false;
    }
    if (descriptor->flags & (AV_PIX_FMT_FLAG_RGB | AV_PIX_FMT_FLAG_PAL)) {
        out.matrix = Matrix::BT601;
        out.full_range = false;
    }

    const auto is_10bit = descriptor->comp[0].depth > 8;
    const auto target = is_10bit ? AV_PIX_FMT_P010 : AV_PIX_FMT_NV12;
    const auto pitch = FFALIGN(FFALIGN(frame->width, 2) * (is_10bit ? 2 : 1), 256);
    const auto height = FFALIGN(frame->height, 2);
    const auto size = FFALIGN(static_cast<size_t>(pitch) * height * 3 / 2, 0x1000);

    if (!m_surfaces || m_surface_size != size) {
        av_buffer_pool_uninit(&m_surfaces);
        m_surfaces = av_buffer_pool_init2(size, nullptr, [](void*, size_t bytes) { return AllocSurface(bytes); }, nullptr);
        m_surface_size = size;
        m_key = nullptr;
    }

    m_scaler = sws_getCachedContext(m_scaler, frame->width, frame->height, format,
        frame->width, frame->height, target, SWS_BILINEAR, nullptr, nullptr, nullptr);
    auto surface = m_surfaces ? av_buffer_pool_get(m_surfaces) : nullptr;
    if (!m_scaler || !surface) {
        av_buffer_unref(&surface);
        return false;
    }

    const auto memory = *reinterpret_cast<AVBufferRef**>(surface->data);
    uint8_t* const planes[4]{memory->data, memory->data + static_cast<size_t>(pitch) * height};
    const int pitches[4]{pitch, pitch};
    sws_scale(m_scaler, frame->data, frame->linesize, 0, frame->height, planes, pitches);

    auto ref = MakeRef(surface, memory);
    av_buffer_unref(&surface);
    if (!ref) {
        return false;
    }

    // the layout depends on more than the size of the memory.
    const auto key = reinterpret_cast<const void*>((static_cast<uintptr_t>(frame->width) << 32) | (static_cast<uintptr_t>(frame->height) << 1) | is_10bit);
    if (m_key != key) {
        m_key = key;
        m_shape = 0;
        m_generation++;
    }

    out.ref = std::move(ref);
    out.generation = m_generation;
    out.p010 = is_10bit;
    out.memory = memory->data;
    out.memory_size = size;
    out.is_linear = true;
    out.offset[1] = pitch * height;
    out.pitch[0] = out.pitch[1] = pitch;
    out.width = frame->width;
    out.height = frame->height;
    out.plane_height = height;
    return true;
}

} // namespace sphaira::video
