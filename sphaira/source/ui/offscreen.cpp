// nanovg draws into a picture: a pass of its own before the frame of the screen. No shaders and no 2D engine here (the
// live blur of backdrop_blur.cpp hung a Switch 1): only a render target, a clear and the normal nanovg commands.
#include "ui/offscreen.hpp"
#include "ui/nvg_onyx.hpp"
#include "ui/types.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "log.hpp"
#ifdef __SWITCH2__
#include <GLES3/gl3.h>
#define NANOVG_GLES3
#include "nanovg_gl.h"
#else
#include "nanovg/dk_renderer.hpp"
#include "nanovg/framework/CMemPool.h"
#include "nanovg/framework/CCmdMemRing.h"
#endif

#include <atomic>
#include <memory>
#include <utility>

namespace sphaira {
extern std::atomic<int> g_loop_stage; // app_loop.cpp: where the main thread is, for its watchdog
} // namespace sphaira

namespace sphaira::ui::offscreen {
namespace {

constexpr int LOOP_STAGE = 9;

#ifdef __SWITCH2__

struct Target {
    GLuint frame{}, stencil{};
    int w{}, h{};

    auto Begin(int image, int w_, int h_) -> bool {
        if (!frame) {
            glGenFramebuffers(1, &frame);
            glGenRenderbuffers(1, &stencil);
        }
        if (w != w_ || h != h_) { // the parts of a target may differ in size, but the smallest one limits the drawing
            w = w_;
            h = h_;
            glBindRenderbuffer(GL_RENDERBUFFER, stencil);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_STENCIL_INDEX8, w, h);
            glBindRenderbuffer(GL_RENDERBUFFER, 0);
        }
        glGetIntegerv(GL_VIEWPORT, m_screen);
        glBindFramebuffer(GL_FRAMEBUFFER, frame);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, nvglImageHandleGLES3(App::GetVg(), image), 0);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, stencil);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            return false;
        }
        glViewport(0, 0, w, h);
        glDisable(GL_SCISSOR_TEST);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glStencilMask(0xFF);
        glClearColor(0.f, 0.f, 0.f, 0.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        return true;
    }

    void End() {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(m_screen[0], m_screen[1], m_screen[2], m_screen[3]);
    }

private:
    GLint m_screen[4]{};
};

// GL has the first row at the bottom
constexpr int IMAGE_FLAGS = NVG_IMAGE_PREMULTIPLIED | NVG_IMAGE_FLIPY;

#else

struct Target {
    explicit Target(const App::DkTarget& screen)
    : m_queue{screen.queue}
    , m_device{screen.device}
    , m_data{screen.device, DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached, 64 * 1024}
    , m_images{screen.device, DkMemBlockFlags_GpuCached | DkMemBlockFlags_Image, 4 * 1024 * 1024}
    , m_cmdbuf{dk::CmdBufMaker{screen.device}.create()} {
        m_cmdmem.allocate(m_data, 0x1000);
    }

    ~Target() {
        m_queue.waitIdle();
        m_stencil_memory.destroy();
    }

    auto Begin(int image, u32 w, u32 h) -> bool {
        const auto screen = App::GetDkTarget();
        auto* colour = screen.renderer->GetRenderTarget(image);
        const bool full = w == screen.width && h == screen.height;
        if (!colour || (full && !MakeStencil(w, h))) {
            return false;
        }
        m_cmdmem.begin(m_cmdbuf);
        const dk::ImageView view{*colour};
        if (full) {
            const dk::ImageView stencil{m_stencil};
            m_cmdbuf.bindRenderTargets(&view, &stencil);
        } else {
            m_cmdbuf.bindRenderTargets(&view);
        }
        m_cmdbuf.setViewports(0, {{0.f, 0.f, float(w), float(h), 0.f, 1.f}});
        m_cmdbuf.setScissors(0, {{0, 0, w, h}});
        m_cmdbuf.clearColor(0, DkColorMask_RGBA, 0.f, 0.f, 0.f, 0.f);
        if (full) {
            m_cmdbuf.clearDepthStencil(true, 1.f, 0xFF, 0);
        }
        m_cmdbuf.bindRasterizerState(dk::RasterizerState{});
        m_cmdbuf.bindColorState(dk::ColorState{});
        m_cmdbuf.bindColorWriteState(dk::ColorWriteState{});
        m_queue.submitCommands(m_cmdmem.end(m_cmdbuf));
        screen.renderer->UpdateViewSize(w, h);
        return true;
    }

    void End() {
        const auto screen = App::GetDkTarget();
        screen.renderer->UpdateViewSize(screen.width, screen.height);
        // the picture is read by what is drawn next
        m_cmdmem.begin(m_cmdbuf);
        m_cmdbuf.barrier(DkBarrier_Fragments, DkInvalidateFlags_Image);
        m_queue.submitCommands(m_cmdmem.end(m_cmdbuf));
        // nanovg has one vertex buffer and waits on the CPU for the GPU to leave it: without this the commands are not
        // on their way yet, and that wait would never end
        m_queue.waitIdle();
    }

private:
    auto MakeStencil(u32 w, u32 h) -> bool {
        if (m_stencil_memory && m_w == w && m_h == h) {
            return true;
        }
        m_stencil_memory.destroy();
        dk::ImageLayout layout;
        dk::ImageLayoutMaker{m_device}
            .setFlags(DkImageFlags_UsageRender)
            .setFormat(DkImageFormat_S8)
            .setDimensions(w, h)
            .initialize(layout);
        m_stencil_memory = m_images.allocate(layout.getSize(), layout.getAlignment());
        if (!m_stencil_memory) {
            return false;
        }
        m_stencil.initialize(layout, m_stencil_memory.getMemBlock(), m_stencil_memory.getOffset());
        m_w = w;
        m_h = h;
        return true;
    }

    dk::Queue m_queue;
    dk::Device m_device;
    CMemPool m_data;
    CMemPool m_images;
    dk::UniqueCmdBuf m_cmdbuf;
    CCmdMemRing<2> m_cmdmem{};
    CMemPool::Handle m_stencil_memory{};
    dk::Image m_stencil{};
    u32 m_w{}, m_h{};
};

constexpr int IMAGE_FLAGS = NVG_IMAGE_PREMULTIPLIED;

#endif

std::unique_ptr<Target> s_target;

auto GetTarget() -> Target& {
    if (!s_target) {
#ifdef __SWITCH2__
        s_target = std::make_unique<Target>();
#else
        s_target = std::make_unique<Target>(App::GetDkTarget());
#endif
    }
    return *s_target;
}

} // namespace

auto Create(int w, int h) -> int {
    return nvgCreateImageRGBA(App::GetVg(), w, h, IMAGE_FLAGS, nullptr);
}

auto Draw(int image, float page_w, float page_h, const DrawFunc& draw) -> bool {
    auto* vg = App::GetVg();
    int w{}, h{};
    if (image) {
        nvgImageSize(vg, image, &w, &h);
    }
    if (!w || !h) {
        return false;
    }
    const int stage = g_loop_stage.exchange(LOOP_STAGE);
    ON_SCOPE_EXIT(g_loop_stage = stage);
    auto& target = GetTarget();
    if (!target.Begin(image, w, h)) {
        log_write("[offscreen] cannot draw into a picture of %dx%d\n", w, h);
        return false;
    }
    nvgBeginFrame(vg, w, h, 1.f);
    nvgScale(vg, w / page_w, h / page_h);
    gfx::useThemeFont(vg, App::GetApp()->m_theme);
    draw(vg);
    nvgEndFrame(vg);
    target.End();
    return true;
}

auto Scale() -> float {
#ifdef __SWITCH2__
    GLint screen[4]{};
    glGetIntegerv(GL_VIEWPORT, screen);
    return screen[3] / SCREEN_HEIGHT;
#else
    return App::GetDkTarget().height / SCREEN_HEIGHT;
#endif
}

void Exit() {
    s_target.reset();
}

} // namespace sphaira::ui::offscreen
