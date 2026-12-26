// The blur is done by the 2D engine alone: the picture under the panel is halved a few times
// with linear filtering, grown back the same way and copied over the original.

#include "ui/backdrop_blur.hpp"
#include "app.hpp"
#include "log.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>

#ifndef __SWITCH2__
#include <nanovg/dk_renderer.hpp>
#else
#include <GLES3/gl3.h>
#endif

namespace sphaira::ui::blur {

#ifdef __SWITCH2__
namespace {
// The GL implementation is diagnostic until it has been tested on Switch 2.
// All objects belong to the current EGL context and are destroyed by Exit().
struct GlBlur {
    GLuint program{}, vao{}, textures[2]{}, fbos[2]{};
    GLint source{}, direction{}, mode{}, panel{}, corner{}, output_size{};
    int width{}, height{};

    static GLuint Shader(GLenum type, const char* text) {
        const GLuint shader = glCreateShader(type);
        if (!shader) return 0;
        glShaderSource(shader, 1, &text, nullptr);
        glCompileShader(shader);
        GLint ok{};
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok) { glDeleteShader(shader); return 0; }
        return shader;
    }

    bool Init() {
        static const char* vs = R"(#version 300 es
precision highp float;
out vec2 uv;
void main() {
    vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    uv = p;
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
})";
        static const char* fs = R"(#version 300 es
precision highp float;
uniform sampler2D sourceTex;
uniform vec2 direction;
uniform int mode;
uniform vec4 panel;
uniform float corner;
uniform vec2 outputSize;
in vec2 uv;
out vec4 colour;
void main() {
    if (mode == 1) {
        vec2 p = gl_FragCoord.xy - panel.xy;
        vec2 q = abs(p - panel.zw * 0.5) - (panel.zw * 0.5 - vec2(corner));
        if (length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) > corner) discard;
        colour = texture(sourceTex, gl_FragCoord.xy / outputSize);
    } else {
        colour = texture(sourceTex, uv) * 0.227027;
        colour += (texture(sourceTex, uv + direction * 1.384615) + texture(sourceTex, uv - direction * 1.384615)) * 0.316216;
        colour += (texture(sourceTex, uv + direction * 3.230769) + texture(sourceTex, uv - direction * 3.230769)) * 0.070270;
    }
})";
        const GLuint vert = Shader(GL_VERTEX_SHADER, vs);
        const GLuint frag = Shader(GL_FRAGMENT_SHADER, fs);
        if (!vert || !frag) {
            if (vert) glDeleteShader(vert);
            if (frag) glDeleteShader(frag);
            return false;
        }
        program = glCreateProgram();
        if (program) {
            glAttachShader(program, vert); glAttachShader(program, frag); glLinkProgram(program);
        }
        glDeleteShader(vert); glDeleteShader(frag);
        GLint ok{};
        if (program) glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok) return false;
        source = glGetUniformLocation(program, "sourceTex");
        direction = glGetUniformLocation(program, "direction");
        mode = glGetUniformLocation(program, "mode");
        panel = glGetUniformLocation(program, "panel");
        corner = glGetUniformLocation(program, "corner");
        output_size = glGetUniformLocation(program, "outputSize");
        glGenVertexArrays(1, &vao);
        glGenTextures(2, textures);
        glGenFramebuffers(2, fbos);
        return vao && textures[0] && textures[1] && fbos[0] && fbos[1];
    }

    bool Resize(int w, int h) {
        if (w == width && h == height) return true;
        width = height = 0;
        for (int i = 0; i < 2; ++i) {
            glBindTexture(GL_TEXTURE_2D, textures[i]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            glBindFramebuffer(GL_FRAMEBUFFER, fbos[i]);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textures[i], 0);
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return false;
        }
        width = w; height = h;
        return true;
    }

    void Destroy() {
        if (program) glDeleteProgram(program);
        if (vao) glDeleteVertexArrays(1, &vao);
        glDeleteTextures(2, textures);
        glDeleteFramebuffers(2, fbos);
        *this = {};
    }
};

// Preserve state changed by the offscreen passes, including separate read/draw FBOs.
struct GlState {
    GLint draw_fbo{}, read_fbo{}, viewport[4]{}, program{}, vao{}, active_texture{}, texture{}, unpack_buffer{};
    GLboolean blend{}, depth{}, stencil{}, scissor{}, cull{}, dither{}, discard{}, colour_mask[4]{};
    GlState() {
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_fbo);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_fbo);
        glGetIntegerv(GL_VIEWPORT, viewport);
        glGetIntegerv(GL_CURRENT_PROGRAM, &program);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack_buffer);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &active_texture);
        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
        blend = glIsEnabled(GL_BLEND); depth = glIsEnabled(GL_DEPTH_TEST);
        stencil = glIsEnabled(GL_STENCIL_TEST); scissor = glIsEnabled(GL_SCISSOR_TEST);
        cull = glIsEnabled(GL_CULL_FACE); dither = glIsEnabled(GL_DITHER);
        discard = glIsEnabled(GL_RASTERIZER_DISCARD);
        glGetBooleanv(GL_COLOR_WRITEMASK, colour_mask);
    }
    static void Enable(GLenum cap, GLboolean value) { if (value) glEnable(cap); else glDisable(cap); }
    ~GlState() {
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, draw_fbo);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, read_fbo);
        glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
        glUseProgram(program); glBindVertexArray(vao); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, unpack_buffer);
        glBindTexture(GL_TEXTURE_2D, texture); glActiveTexture(active_texture);
        Enable(GL_BLEND, blend); Enable(GL_DEPTH_TEST, depth); Enable(GL_STENCIL_TEST, stencil);
        Enable(GL_SCISSOR_TEST, scissor); Enable(GL_CULL_FACE, cull); Enable(GL_DITHER, dither);
        Enable(GL_RASTERIZER_DISCARD, discard);
        glColorMask(colour_mask[0], colour_mask[1], colour_mask[2], colour_mask[3]);
    }
};

GlBlur s_gl_blur;
bool s_gl_failed{};

bool DrawGl(NVGcontext* vg, float x, float y, float w, float h, float radius) {
    if (s_gl_failed || !vg) return false;
    float transform[6];
    nvgCurrentTransform(vg, transform);
    if (transform[0] <= 0 || transform[3] <= 0 || transform[1] != 0 || transform[2] != 0) return false;

    // Flush submits the background first. NanoVG's GLES backend uses glBufferData
    // for each flush and resets its call list; GL orders subsequent commands.
    const auto params = nvgInternalParams(vg);
    params->renderFlush(params->userPtr);
    GlState saved;
    const int sw = saved.viewport[2], sh = saved.viewport[3];
    // The GLES backend currently renders to the EGL window framebuffer. Other
    // framebuffer layouts need their own read-buffer and multisample handling.
    if (sw <= 0 || sh <= 0 || saved.viewport[0] || saved.viewport[1] || saved.draw_fbo != 0) return false;
    GLint samples{};
    glGetIntegerv(GL_SAMPLES, &samples);
    if (samples > 0) return false;
    const float left = transform[4] + x * transform[0];
    const float top = transform[5] + y * transform[3];
    const float pw = w * transform[0], ph = h * transform[3];
    if (pw <= 0 || ph <= 0 || left < 0 || top < 0 || left + pw > sw || top + ph > sh) return false;

    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    if ((!s_gl_blur.program && !s_gl_blur.Init()) || !s_gl_blur.Resize(sw, sh)) {
        log_write("[blur] GLES resources unavailable; using fallback\n");
        s_gl_blur.Destroy(); s_gl_failed = true; return false;
    }
    // Copy the framebuffer to a separate texture: sampling an attached render
    // target would be an undefined feedback loop. Full size provides edge pixels.
    glBindFramebuffer(GL_READ_FRAMEBUFFER, saved.draw_fbo);
    glBindTexture(GL_TEXTURE_2D, s_gl_blur.textures[0]);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, sw, sh);
    glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST); glDisable(GL_STENCIL_TEST);
    glDisable(GL_SCISSOR_TEST); glDisable(GL_CULL_FACE); glDisable(GL_DITHER);
    glDisable(GL_RASTERIZER_DISCARD);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glUseProgram(s_gl_blur.program); glBindVertexArray(s_gl_blur.vao);
    glUniform1i(s_gl_blur.source, 0);
    glUniform1i(s_gl_blur.mode, 0);
    for (int pass = 0; pass < 2; ++pass) {
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, s_gl_blur.fbos[1 - pass]);
        glViewport(0, 0, sw, sh);
        glBindTexture(GL_TEXTURE_2D, s_gl_blur.textures[pass]);
        glUniform2f(s_gl_blur.direction, pass == 0 ? 2.f / sw : 0.f, pass == 1 ? 2.f / sh : 0.f);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
    if (glGetError() != GL_NO_ERROR) {
        log_write("[blur] GLES pass failed; using fallback\n");
        s_gl_failed = true; return false;
    }
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, saved.draw_fbo);
    glBindTexture(GL_TEXTURE_2D, s_gl_blur.textures[0]);
    glUniform1i(s_gl_blur.mode, 1);
    glUniform4f(s_gl_blur.panel, left, sh - top - ph, pw, ph);
    glUniform1f(s_gl_blur.corner, std::clamp(radius * std::min(transform[0], transform[3]), 0.f, std::min(pw, ph) * 0.5f));
    glUniform2f(s_gl_blur.output_size, sw, sh);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    if (glGetError() != GL_NO_ERROR) { s_gl_failed = true; return false; }
    return true;
}
} // namespace
#endif

#ifndef __SWITCH2__
namespace {

// the largest panel, in docked pixels
constexpr u32 MAX_W = 1536;
constexpr u32 MAX_H = 896;
constexpr u32 LEVELS = 5; // full size, then halved four times

struct Renderer {
    explicit Renderer(const App::DkTarget& target)
    : m_queue{target.queue}
    , m_data_pool{target.device, DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached, 64 * 1024}
    , m_image_pool{target.device, DkMemBlockFlags_GpuCached | DkMemBlockFlags_Image, 8 * 1024 * 1024} {
        for (u32 i = 0; i < LEVELS; i++) {
            dk::ImageLayout layout;
            dk::ImageLayoutMaker{target.device}
                .setFlags(DkImageFlags_Usage2DEngine)
                .setFormat(DkImageFormat_RGBA8_Unorm)
                .setDimensions(MAX_W >> i, MAX_H >> i)
                .initialize(layout);
            m_memory[i] = m_image_pool.allocate(layout.getSize(), layout.getAlignment());
            if (!m_memory[i]) {
                return;
            }
            m_images[i].initialize(layout, m_memory[i].getMemBlock(), m_memory[i].getOffset());
        }
        m_cmdbuf = dk::CmdBufMaker{target.device}.create();
        m_ok = m_cmdmem.allocate(m_data_pool, 0x4000);
    }

    ~Renderer() {
        m_queue.waitIdle();
        for (auto& mem : m_memory) {
            mem.destroy();
        }
    }

    void Draw(dk::Image& frame, const DkImageRect& rect, int radius) {
        m_cmdmem.begin(m_cmdbuf);
        // the drawing under the panel has to be in memory first
        m_cmdbuf.barrier(DkBarrier_Full, DkInvalidateFlags_Image | DkInvalidateFlags_L2Cache);

        dk::ImageView screen{frame};
        std::array<DkImageRect, LEVELS> size{};
        for (u32 i = 0; i < LEVELS; i++) {
            size[i] = {0, 0, 0, std::max(rect.width >> i, 1u), std::max(rect.height >> i, 1u), 1};
        }

        Copy(screen, rect, dk::ImageView{m_images[0]}, size[0]);
        for (u32 i = 1; i < LEVELS; i++) {
            Copy(dk::ImageView{m_images[i - 1]}, size[i - 1], dk::ImageView{m_images[i]}, size[i]);
        }
        for (u32 i = LEVELS - 1; i > 0; i--) {
            Copy(dk::ImageView{m_images[i]}, size[i], dk::ImageView{m_images[i - 1]}, size[i - 1]);
        }

        // back over the screen, row by row where the corners are round
        const auto back = [&](u32 y, u32 h, u32 inset) {
            const DkImageRect from{inset, y, 0, rect.width - inset * 2, h, 1};
            const DkImageRect to{rect.x + inset, rect.y + y, 0, rect.width - inset * 2, h, 1};
            m_cmdbuf.blitImage(dk::ImageView{m_images[0]}, from, screen, to);
        };
        const u32 r = radius;
        for (u32 y = 0; y < r; y++) {
            const float d = r - y - 0.5f;
            const u32 inset = r - static_cast<u32>(std::sqrt(r * r - d * d));
            back(y, 1, inset);
            back(rect.height - 1 - y, 1, inset);
        }
        back(r, rect.height - r * 2, 0);

        m_cmdbuf.barrier(DkBarrier_Full, DkInvalidateFlags_Image | DkInvalidateFlags_L2Cache);
        m_queue.submitCommands(m_cmdmem.end(m_cmdbuf));
    }

    bool m_ok{};

private:
    void Copy(const dk::ImageView& from, const DkImageRect& from_rect, const dk::ImageView& to, const DkImageRect& to_rect) {
        m_cmdbuf.blitImage(from, from_rect, to, to_rect, DkBlitFlag_FilterLinear);
        m_cmdbuf.barrier(DkBarrier_Full, DkInvalidateFlags_Image);
    }

    dk::Queue m_queue;
    CMemPool m_data_pool;
    CMemPool m_image_pool;
    std::array<CMemPool::Handle, LEVELS> m_memory{};
    std::array<dk::Image, LEVELS> m_images{};
    dk::UniqueCmdBuf m_cmdbuf{};
    CCmdMemRing<3> m_cmdmem{};
};

std::unique_ptr<Renderer> s_renderer;
bool s_failed{};

} // namespace
#endif

auto Draw(NVGcontext* vg, float x, float y, float w, float h, float radius) -> bool {
#ifdef __SWITCH2__
    return DrawGl(vg, x, y, w, h, radius);
#else
    auto target = App::GetDkTarget();
    if (!s_renderer && !s_failed) {
        s_renderer = std::make_unique<Renderer>(target);
        if (!s_renderer->m_ok) {
            log_write("[blur] no memory, the panel stays opaque\n");
            s_renderer.reset();
            s_failed = true;
        }
    }
    if (!s_renderer || !target.frame) {
        return false;
    }

    // to framebuffer pixels: the transforms of the menu are moves and scales only
    float m[6];
    nvgCurrentTransform(vg, m);
    const int left = std::max(0, static_cast<int>(std::lround(m[4] + x * m[0])));
    const int top = std::max(0, static_cast<int>(std::lround(m[5] + y * m[3])));
    const int right = std::min<int>(target.width, std::lround(m[4] + (x + w) * m[0]));
    const int bottom = std::min<int>(target.height, std::lround(m[5] + (y + h) * m[3]));
    const int width = std::min<int>(right - left, MAX_W);
    const int height = std::min<int>(bottom - top, MAX_H);
    const int corner = std::max(0, static_cast<int>(radius * m[0]));
    if (width <= corner * 2 || height <= corner * 2) {
        return false;
    }

    // NanoVG reuses its vertex and uniform buffers across flushes. Its command-ring
    // fences alone do not protect those buffers when a frame is flushed twice.
    // Finish the preceding frame before NanoVG writes them, then finish this flush
    // before the normal end-of-frame flush can overwrite them again.
    target.queue.waitIdle();
    const auto params = nvgInternalParams(vg);
    params->renderFlush(params->userPtr);
    target.queue.waitIdle();

    s_renderer->Draw(*target.frame, {static_cast<u32>(left), static_cast<u32>(top), 0,
        static_cast<u32>(width), static_cast<u32>(height), 1}, corner);
    return true;
#endif
}

void Exit() {
#ifdef __SWITCH2__
    s_gl_blur.Destroy();
#else
    s_renderer.reset();
#endif
}

} // namespace sphaira::ui::blur
