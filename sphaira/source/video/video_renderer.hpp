#pragma once

// Switch 1: draws the pictures of the video engine (video_frame.hpp) with deko3d, below the nanovg pass.
// The GPU reads the pictures from the memory they were decoded to, nothing is copied.
// Ported from Fire 1.1.4 (sphaira/source/video/renderer.cpp), in our engine.

#include "video_frame.hpp"
#include "ui/types.hpp"
#include "app.hpp"
#include "nanovg/dk_renderer.hpp"
#include "nanovg/framework/CMemPool.h"
#include "nanovg/framework/CDescriptorSet.h"
#include "nanovg/framework/CCmdMemRing.h"

#include <vector>

namespace sphaira::video {

struct Renderer final {
    explicit Renderer(const App::DkTarget& target);
    ~Renderer();

    Renderer(const Renderer&) = delete;
    void operator=(const Renderer&) = delete;

    // takes over the picture; the one before is kept until the GPU cannot be reading it.
    void SetFrame(const GpuFrame& frame);
    auto HasFrame() const -> bool { return static_cast<bool>(m_frame); }

    // the size that the picture is meant to be shown with (pixel shape and turn included).
    auto GetSize() const -> Vec2;

    // clears the screen and draws the picture to rect, in the 1280 x 720 space of the menus.
    void Draw(const Vec4& rect);

private:
    // a block of memory that the decoder uses, there are only a few of them.
    struct Import {
        void* memory;
        void* ref;
        dk::MemBlock block;
    };

    // a picture that the GPU may still be reading.
    struct Retired {
        GpuFrame frame;
        u32 draws;
    };

    // a shader: the code in GPU memory (the .dksh that uam made).
    struct Shader {
        dk::Shader shader{};
        CMemPool::Handle code{};
        bool Load(CMemPool& pool, const u8* data, size_t size);
        ~Shader() { code.destroy(); }
    };

    auto GetImport(const GpuFrame& frame, dk::CmdBuf cmdbuf) -> int;
    void InitLayouts(const GpuFrame& frame);
    void ClearImports();
    void ReleaseRetired(u32 draws);

    static constexpr u32 MAX_IMPORTS = 64;
    static constexpr u32 CMD_SIZE = 0x4000;

    nvg::DkRenderer* m_nvg;
    dk::Device m_device;
    dk::Queue m_queue;

    CMemPool m_code_pool;
    CMemPool m_data_pool;
    Shader m_vertex_shader;
    Shader m_fragment_shader;
    bool m_shaders_ok{};
    CMemPool::Handle m_uniforms{};
    CDescriptorSet<MAX_IMPORTS * 2> m_images{};
    CDescriptorSet<1> m_samplers{};
    dk::UniqueCmdBuf m_cmdbuf{};
    CCmdMemRing<3> m_cmdmem{};
    bool m_has_sampler{};

    GpuFrame m_frame{};
    bool m_frame_drawn{}; // the GPU may still read it, see SetFrame()
    std::vector<Retired> m_retired{};
    std::vector<Import> m_imports{};
    u32 m_generation{};
    dk::ImageLayout m_layouts[2]{};
    Vec2 m_texels[2]{};
};

} // namespace sphaira::video
