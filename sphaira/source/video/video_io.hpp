#pragma once

// What the player and the still pictures (video_still.hpp) share. Only FFmpeg and the C library are used:
// tests/test_video_still.sh runs this on the PC.

#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdio>

extern "C" {
#include <libavformat/avformat.h>
#include <libavutil/display.h>
}

namespace sphaira::video {

struct FileIo {
    FILE* f;
    int64_t size;
};

inline int ReadIo(void* opaque, uint8_t* buf, int size) {
    const auto io = static_cast<FileIo*>(opaque);
    const auto got = std::fread(buf, 1, static_cast<size_t>(size), io->f);
    if (got == 0) {
        return std::feof(io->f) ? AVERROR_EOF : AVERROR(EIO);
    }
    return static_cast<int>(got);
}

inline int64_t SeekIo(void* opaque, int64_t offset, int whence) {
    const auto io = static_cast<FileIo*>(opaque);
    if (whence & AVSEEK_SIZE) {
        return io->size;
    }
    if (std::fseek(io->f, static_cast<long>(offset), whence & ~AVSEEK_FORCE) != 0) {
        return AVERROR(EIO);
    }
    return std::ftell(io->f);
}

// A path that does not start with '/' lives on a devoptab mount (smb2:, webdav:, ftp:, nfs:, ums0:): FFmpeg would
// read "smb2:/x" as a protocol name, so the file is opened by stdio and handed over with a 1 MB read-ahead buffer.
inline bool NeedsIo(const char* path) {
    return path[0] && path[0] != '/';
}

// null: the file does not open. CloseIo() comes after avformat_close_input(), which leaves our own reader open.
inline AVIOContext* OpenIo(const char* path) {
    const auto f = std::fopen(path, "rb");
    if (!f) {
        return nullptr;
    }
    std::setvbuf(f, nullptr, _IONBF, 0);
    std::fseek(f, 0, SEEK_END);
    const auto size = static_cast<int64_t>(std::ftell(f));
    std::fseek(f, 0, SEEK_SET);
    constexpr int buffer_size = 1 << 20;
    auto buffer = static_cast<unsigned char*>(av_malloc(buffer_size));
    auto io = new FileIo{f, size};
    auto out = buffer ? avio_alloc_context(buffer, buffer_size, 0, io, ReadIo, nullptr, SeekIo) : nullptr;
    if (!out) {
        av_free(buffer);
        std::fclose(f);
        delete io;
    }
    return out;
}

inline void CloseIo(AVIOContext*& context) {
    if (!context) {
        return;
    }
    const auto io = static_cast<FileIo*>(context->opaque);
    av_freep(&context->buffer);
    avio_context_free(&context);
    std::fclose(io->f);
    delete io;
}

// how far the picture is turned to show it, clockwise: 0, 90, 180, 270 (the videos of a phone).
inline int RotationOf(const AVStream* stream) {
    const auto parameters = stream->codecpar;
    const auto data = av_packet_side_data_get(parameters->coded_side_data, parameters->nb_coded_side_data, AV_PKT_DATA_DISPLAYMATRIX);
    if (!data || data->size < sizeof(int32_t) * 9) {
        return 0;
    }
    // the matrix turns counterclockwise.
    const auto angle = -av_display_rotation_get(reinterpret_cast<const int32_t*>(data->data));
    return std::isnan(angle) ? 0 : ((static_cast<int>(std::lrint(angle / 90.0)) % 4 + 4) % 4) * 90;
}

} // namespace sphaira::video
