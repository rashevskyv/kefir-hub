// The "Topography" background of Onyx Shell, and its "Contours" as the light version.
// Ported from Onyx Shell (GPLv3): https://github.com/dmhol/onyxshell by Uzu, fork https://github.com/rashevskyv/onyxshell.
//
// The height map (noise) is expensive, so it is computed rarely: at half resolution, a few rows per frame. What runs over
// the whole screen in every frame is a cheap shader that blends two maps and draws the lines.
#include "ui/topo_background.hpp"
#include "ui/nvg_onyx.hpp"
#include "ui/types.hpp"
#include "app.hpp"
#include "log.hpp"
#ifndef __SWITCH2__
#include "nanovg/dk_renderer.hpp"
#include "nanovg/framework/CMemPool.h"
#include "nanovg/framework/CDescriptorSet.h"
#include "nanovg/framework/CCmdMemRing.h"
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <memory>
#include <utility>

namespace sphaira::ui::topo {
namespace {

constexpr float START_TIME = 20.f;
float s_time{START_TIME};
bool s_requested{true}; // from the very first frame
bool s_active{};

#ifndef __SWITCH2__
constexpr u8 VERTEX_SHADER[]{
    #embed "topo_vsh.dksh"
};
constexpr u8 FIELD_SHADER[]{
    #embed "topo_field_fsh.dksh"
};
constexpr u8 LINES_SHADER[]{
    #embed "topo_lines_fsh.dksh"
};

constexpr u32 FIELD_W = 640;
constexpr u32 FIELD_H = 360;
constexpr float STEP = 0.5f; // seconds between two maps

struct DkshHeader {
    u32 magic, header_size, control_size, code_size, programs_offset, num_programs;
};

struct Renderer {
    explicit Renderer(const App::DkTarget& target);
    ~Renderer();

    void DrawField(float t);
    void DrawLines();

    bool m_ok{};

private:
    struct Shader {
        dk::Shader shader{};
        CMemPool::Handle code{};
        bool Load(CMemPool& pool, const u8* data);
        ~Shader() { code.destroy(); }
    };

    void Bind(const Shader& fragment, float t, float k);
    void Rows(u32 map, float t, u32 from, u32 to);

    nvg::DkRenderer* m_nvg;
    dk::Queue m_queue;
    CMemPool m_code_pool;
    CMemPool m_data_pool;
    CMemPool m_image_pool;
    Shader m_vertex, m_field, m_lines;
    CMemPool::Handle m_uniforms{};
    std::array<CMemPool::Handle, 3> m_memory{};
    std::array<dk::Image, 3> m_maps{};
    CDescriptorSet<3> m_images{};
    CDescriptorSet<1> m_samplers{};
    dk::UniqueCmdBuf m_cmdbuf{};
    CCmdMemRing<6> m_cmdmem{}; // two submissions per frame
    bool m_has_descriptors{};

    // the lines go from map A to map B, map N is filled for the step after it
    u32 m_a{0}, m_b{1}, m_n{2};
    u32 m_rows{};
    float m_t0{-1e9f};
    float m_t{}, m_k{};
};

std::unique_ptr<Renderer> s_renderer;
bool s_failed{};

bool Renderer::Shader::Load(CMemPool& pool, const u8* data) {
    DkshHeader header;
    std::memcpy(&header, data, sizeof(header));
    code = pool.allocate(header.code_size, DK_SHADER_CODE_ALIGNMENT);
    if (!code) {
        return false;
    }
    std::memcpy(code.getCpuAddr(), data + header.control_size, header.code_size);
    dk::ShaderMaker{code.getMemBlock(), code.getOffset()}.setControl(data).setProgramId(0).initialize(shader);
    return true;
}

Renderer::Renderer(const App::DkTarget& target)
: m_nvg{target.renderer}
, m_queue{target.queue}
, m_code_pool{target.device, DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached | DkMemBlockFlags_Code, 64 * 1024}
, m_data_pool{target.device, DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached, 64 * 1024}
, m_image_pool{target.device, DkMemBlockFlags_GpuCached | DkMemBlockFlags_Image, 4 * 1024 * 1024} {
    m_ok = m_vertex.Load(m_code_pool, VERTEX_SHADER) && m_field.Load(m_code_pool, FIELD_SHADER) && m_lines.Load(m_code_pool, LINES_SHADER);

    // 32 bit: with 16, a flat slope changes by less than one step from pixel to pixel and the lines break into dashes
    dk::ImageLayout layout;
    dk::ImageLayoutMaker{target.device}
        .setFlags(DkImageFlags_UsageRender)
        .setFormat(DkImageFormat_R32_Float)
        .setDimensions(FIELD_W, FIELD_H)
        .initialize(layout);
    for (u32 i = 0; i < m_maps.size() && m_ok; i++) {
        m_memory[i] = m_image_pool.allocate(layout.getSize(), layout.getAlignment());
        m_ok = static_cast<bool>(m_memory[i]);
        if (m_ok) {
            m_maps[i].initialize(layout, m_memory[i].getMemBlock(), m_memory[i].getOffset());
        }
    }

    m_uniforms = m_data_pool.allocate(sizeof(float) * 4, DK_UNIFORM_BUF_ALIGNMENT);
    m_ok = m_ok && m_uniforms && m_images.allocate(m_data_pool) && m_samplers.allocate(m_data_pool);
    m_cmdbuf = dk::CmdBufMaker{target.device}.create();
    m_ok = m_ok && m_cmdmem.allocate(m_data_pool, 0x1000);
}

Renderer::~Renderer() {
    m_queue.waitIdle();
    m_uniforms.destroy();
    for (auto& e : m_memory) {
        e.destroy();
    }
}

void Renderer::Bind(const Shader& fragment, float t, float k) {
    m_cmdbuf.bindColorState(dk::ColorState{});
    m_cmdbuf.bindColorWriteState(dk::ColorWriteState{});
    m_cmdbuf.bindRasterizerState(dk::RasterizerState{}.setCullMode(DkFace_None));
    m_cmdbuf.bindDepthStencilState(dk::DepthStencilState{}.setDepthTestEnable(false).setDepthWriteEnable(false));
    m_cmdbuf.bindVtxAttribState({});
    m_cmdbuf.bindVtxBufferState({});
    m_cmdbuf.bindShaders(DkStageFlag_GraphicsMask, {&m_vertex.shader, &fragment.shader});
    const float params[4]{t, k, 0.f, 0.f};
    m_cmdbuf.pushConstants(m_uniforms.getGpuAddr(), m_uniforms.getSize(), 0, sizeof(params), params);
    m_cmdbuf.bindUniformBuffer(DkStage_Fragment, 0, m_uniforms.getGpuAddr(), m_uniforms.getSize());
}

// rows [from, to) of the height map of the moment t
void Renderer::Rows(u32 map, float t, u32 from, u32 to) {
    if (from >= to) {
        return;
    }
    const dk::ImageView view{m_maps[map]};
    m_cmdbuf.bindRenderTargets(&view);
    m_cmdbuf.setViewports(0, {{0.f, 0.f, float(FIELD_W), float(FIELD_H), 0.f, 1.f}});
    m_cmdbuf.setScissors(0, {{0, FIELD_H - to, FIELD_W, to - from}});
    Bind(m_field, t, 0.f);
    m_cmdbuf.draw(DkPrimitive_Triangles, 3, 1, 0, 0);
}

void Renderer::DrawField(float t) {
    m_cmdmem.begin(m_cmdbuf);
    if (t < m_t0 || t >= m_t0 + 2.f * STEP) { // the first frame, or a jump in time
        m_t0 = t;
        m_rows = 0;
        Rows(m_a, t, 0, FIELD_H);
        Rows(m_b, t + STEP, 0, FIELD_H);
    } else if (t >= m_t0 + STEP) { // reached B: next is B to N
        Rows(m_n, m_t0 + 2.f * STEP, m_rows, FIELD_H);
        m_a = std::exchange(m_b, std::exchange(m_n, m_a));
        m_t0 += STEP;
        m_rows = 0;
    }
    m_t = t;
    m_k = std::clamp((t - m_t0) / STEP, 0.f, 1.f);
    const auto rows = std::min<u32>(FIELD_H, static_cast<u32>(std::ceil(m_k * 1.1f * FIELD_H)));
    Rows(m_n, m_t0 + 2.f * STEP, m_rows, rows);
    m_rows = std::max(m_rows, rows);
    m_queue.submitCommands(m_cmdmem.end(m_cmdbuf));
}

void Renderer::DrawLines() {
    m_cmdmem.begin(m_cmdbuf);
    if (!m_has_descriptors) {
        m_has_descriptors = true;
        std::array<dk::ImageDescriptor, 3> images;
        for (size_t i = 0; i < images.size(); i++) {
            images[i].initialize(dk::ImageView{m_maps[i]});
        }
        m_images.update(m_cmdbuf, 0, images);
        dk::SamplerDescriptor sampler;
        sampler.initialize(dk::Sampler{}
            .setFilter(DkFilter_Linear, DkFilter_Linear)
            .setWrapMode(DkWrapMode_ClampToEdge, DkWrapMode_ClampToEdge));
        m_samplers.update(m_cmdbuf, 0, sampler);
    }
    // the maps written before this point are complete
    m_cmdbuf.barrier(DkBarrier_Fragments, DkInvalidateFlags_Image | DkInvalidateFlags_Descriptors);
    m_images.bindForImages(m_cmdbuf);
    m_samplers.bindForSamplers(m_cmdbuf);
    Bind(m_lines, m_t, m_k);
    m_cmdbuf.bindTextures(DkStage_Fragment, 0, {dkMakeTextureHandle(m_a, 0), dkMakeTextureHandle(m_b, 0)});
    m_cmdbuf.draw(DkPrimitive_Triangles, 3, 1, 0, 0);

    // the menus are drawn next, nanovg sets up everything but these (see video_renderer.cpp).
    m_cmdbuf.bindRasterizerState(dk::RasterizerState{});
    m_nvg->BindDescriptorSets(m_cmdbuf);
    m_queue.submitCommands(m_cmdmem.end(m_cmdbuf));
}

// nullptr where the lines come from nanovg
auto GetRenderer() -> Renderer* {
    if (!s_renderer && !s_failed && !App::IsApplet()) {
        s_renderer = std::make_unique<Renderer>(App::GetDkTarget());
        if (!s_renderer->m_ok) {
            log_write("[topo] no memory for the background, using the simple one\n");
            s_renderer.reset();
            s_failed = true;
        }
    }
    return s_renderer.get();
}
#else
auto GetRenderer() -> void* {
    return nullptr;
}
#endif

} // namespace

void BeginFrame(bool onyx_theme) {
    s_active = std::exchange(s_requested, false) && onyx_theme && App::GetAnimatedBackgroundEnable();
    if (s_active) {
        s_time += motion::FrameDelta(); // stands still while it is not on screen
        if (s_time > 3600.f) { // hours of running must not cost the precision of a float
            s_time = START_TIME;
        }
    }
}

void DrawField() {
#ifndef __SWITCH2__
    if (s_active) {
        if (auto* renderer = GetRenderer()) {
            renderer->DrawField(s_time);
        }
    }
#endif
}

void DrawLines() {
#ifndef __SWITCH2__
    if (s_active) {
        if (auto* renderer = GetRenderer()) {
            renderer->DrawLines();
        }
    }
#endif
}

void DrawFallback(NVGcontext* vg) {
    if (!s_active || GetRenderer()) {
        return;
    }

    const auto ground = nvgRadialGradient(vg, 640.f, 340.f, 60.f, 760.f, nvgRGB(21, 38, 52), nvgRGB(11, 21, 29));
    nvgBeginPath(vg);
    nvgRect(vg, 0.f, 0.f, SCREEN_WIDTH, SCREEN_HEIGHT);
    nvgFillPaint(vg, ground);
    nvgFill(vg);

    // the sines along x never change: a line needs only its own three phases per frame
    constexpr int POINTS = 81;
    struct Basis { float s[3], c[3]; };
    static const auto basis = [] {
        std::array<Basis, POINTS> out{};
        constexpr float FREQ[3]{0.0045f, 0.011f, 0.023f};
        for (int i = 0; i < POINTS; i++) {
            for (int j = 0; j < 3; j++) {
                out[i].s[j] = std::sin(i * 16.f * FREQ[j]);
                out[i].c[j] = std::cos(i * 16.f * FREQ[j]);
            }
        }
        return out;
    }();

    nvgBeginPath(vg);
    for (int k = 0; k < 14; k++) {
        const float p1 = k * 0.7f + s_time * 0.16f, p2 = -k * 1.15f - s_time * 0.11f, p3 = k * 0.4f + s_time * 0.2f;
        const float a1 = 58.f * std::cos(p1), b1 = 58.f * std::sin(p1);
        const float a2 = 28.f * std::cos(p2), b2 = -28.f * std::sin(p2);
        const float a3 = 11.f * std::cos(p3), b3 = 11.f * std::sin(p3);
        for (int i = 0; i < POINTS; i++) {
            const auto& e = basis[i];
            const float y = -80.f + k * 68.f + e.s[0] * a1 + e.c[0] * b1 + e.c[1] * a2 + e.s[1] * b2 + e.s[2] * a3 + e.c[2] * b3;
            if (i) {
                nvgLineTo(vg, i * 16.f, y);
            } else {
                nvgMoveTo(vg, 0.f, y);
            }
        }
    }
    nvgStrokeWidth(vg, 1.6f);
    nvgStrokeColor(vg, nvgRGBA(159, 179, 189, 41));
    nvgStroke(vg);
}

auto Request() -> bool {
    s_requested = true;
    return s_active;
}

void Exit() {
#ifndef __SWITCH2__
    s_renderer.reset();
#endif
    s_active = s_requested = false;
}

} // namespace sphaira::ui::topo
