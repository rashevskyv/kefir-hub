#pragma once

// A decoded picture that the GPU draws (Switch 1): NV12 or P010 planes in memory the GPU reads as it is.
// The memory belongs to the hardware decoder (nvtegra) or to our own surface pool, never copied again.
// Switch 2 does not use this: its frames are RGBA in Frame::rgba.

#include <switch.h>

#include <cstddef>
#include <memory>

struct AVBufferRef;
struct AVStream;

namespace sphaira::video {

// keeps the memory of a picture alive: owner stops the decoder from using it again, memory can outlive
// owner, context is the frames context that owner's pool belongs to (the decoder can drop it while
// the picture is still on screen).
struct FrameRef {
    AVBufferRef* owner{};
    AVBufferRef* memory{};
    AVBufferRef* context{};

    FrameRef() = default;
    FrameRef(const FrameRef&) = delete;
    void operator=(const FrameRef&) = delete;
    ~FrameRef();
};

enum class Matrix : u8 { BT601, BT709, BT2020 };
enum class Transfer : u8 { SDR, PQ, HLG };

struct GpuFrame {
    std::shared_ptr<FrameRef> ref;
    void* memory{};
    size_t memory_size{};
    u32 generation{};      // the layout of the planes: changes with the size and the format
    bool p010{};           // 10 bit, else NV12
    bool is_linear{};      // pitch linear, else the block linear layout of the decoder
    bool full_range{};
    Matrix matrix{};
    Transfer transfer{};
    u32 offset[2]{};       // the luma plane, the chroma plane (from memory)
    u32 pitch[2]{};
    u32 x{}, y{}, width{}, height{}, plane_height{}; // the visible part of the picture
    float pixel_aspect{1.f};
    int rotation{};        // 0, 90, 180, 270

    explicit operator bool() const { return ref != nullptr; }
};

// the GPU maps this memory: it holds one more reference to it until the mapping goes away.
auto RefMemory(const GpuFrame& frame) -> void*;
void UnrefMemory(void* ref);

// how far the picture is turned to show it, clockwise: 0, 90, 180, 270 (the videos of a phone). Both consoles.
auto GetRotation(const AVStream* stream) -> int;

} // namespace sphaira::video
