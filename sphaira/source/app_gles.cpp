// Switch 2 only (libounce + OunceVK): nanovg draws through GLES3 on EGL, in place of deko3d.
// The EGL sequence follows ounce-devkit's examples/gles-triangle.
#include "app.hpp"
#include "log.hpp"

#include <atomic>

#include <GLES3/gl3.h>
#define NANOVG_GLES3
#include "nanovg_gl.h"

namespace sphaira {

extern std::atomic<int> g_loop_stage;

namespace {

EGLConfig g_egl_config{};

} // namespace

void App::GlesInit() {
    egl_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (!eglInitialize(egl_display, nullptr, nullptr)) {
        log_write("[GLES] eglInitialize failed 0x%x\n", eglGetError());
        return;
    }
    eglBindAPI(EGL_OPENGL_ES_API);

    // nanovg fills paths through the stencil buffer (NVG_STENCIL_STROKES).
    const EGLint config_attributes[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_STENCIL_SIZE, 8,
        EGL_NONE,
    };
    EGLint config_count{};
    if (!eglChooseConfig(egl_display, config_attributes, &g_egl_config, 1, &config_count) || !config_count) {
        log_write("[GLES] eglChooseConfig failed 0x%x\n", eglGetError());
        return;
    }

    const EGLint context_attributes[] = { EGL_CONTEXT_MAJOR_VERSION, 3, EGL_NONE };
    egl_context = eglCreateContext(egl_display, g_egl_config, EGL_NO_CONTEXT, context_attributes);
    if (egl_context == EGL_NO_CONTEXT) {
        log_write("[GLES] eglCreateContext failed 0x%x\n", eglGetError());
        return;
    }

    createFramebufferResources();
    this->vg = nvgCreateGLES3(NVG_ANTIALIAS | NVG_STENCIL_STROKES);
}

// The window surface follows the NWindow size, so a dock/undock recreates it at the new size.
void App::createFramebufferResources() {
    nwindowSetDimensions(nwindowGetDefault(), s_width, s_height);
    egl_surface = eglCreateWindowSurface(egl_display, g_egl_config, nwindowGetDefault(), nullptr);
    if (egl_surface == EGL_NO_SURFACE) {
        log_write("[GLES] eglCreateWindowSurface failed 0x%x\n", eglGetError());
        return;
    }
    eglMakeCurrent(egl_display, egl_surface, egl_surface, egl_context);
    // 120 frames a second where the display allows it (the handheld screen); without this the window stays at 60
    if (const auto rc = nwindowSetFrameRates(nwindowGetDefault(), 120, 60, true); R_FAILED(rc)) {
        log_write("[GLES] nwindowSetFrameRates failed 0x%x\n", rc);
    }
}

void App::destroyFramebufferResources() {
    if (egl_surface == EGL_NO_SURFACE) {
        return;
    }
    glFinish();
    // keep the context current (surfaceless) so nanovg can still free its textures.
    eglMakeCurrent(egl_display, EGL_NO_SURFACE, EGL_NO_SURFACE, egl_context);
    eglDestroySurface(egl_display, egl_surface);
    egl_surface = EGL_NO_SURFACE;
}

void App::GlesBeginFrame() {
    glViewport(0, 0, s_width, s_height);
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
}

void App::GlesEndFrame() {
    g_loop_stage = 4;
    eglSwapBuffers(egl_display, egl_surface);
    g_loop_stage = 3;
}

void App::GlesExit() {
    if (this->vg) {
        nvgDeleteGLES3(this->vg);
        this->vg = nullptr;
    }
    destroyFramebufferResources();
    eglMakeCurrent(egl_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    if (egl_context != EGL_NO_CONTEXT) {
        eglDestroyContext(egl_display, egl_context);
    }
    eglTerminate(egl_display);
}

} // namespace sphaira

extern "C" {

// Every ioctl of OunceVK comes here (--wrap=nvIoctl). The refused query is the size of the ZCULL context buffer:
// without it the driver leaves ZCULL off, which a 2D screen does not need.
// With ZCULL on, about half of the exits ended with a GPU error and the system closed the process, so the program
// that the Hub had launched did not start (OunceVK 20261123.1, Mesa git-97d70925dc). The likely mechanism: eglTerminate
// unmaps the buffer while the GPU channel that saves its state there is still open.
// A driver from 20261117.1 or older has no ZCULL. https://github.com/ouncebrew/ouncevk/issues/7 looks like the same fault.
Result __real_nvIoctl(u32 fd, u32 request, void* argp);
__attribute__((used)) Result __wrap_nvIoctl(u32 fd, u32 request, void* argp) {
    constexpr u32 ZCULL_CONTEXT_SIZE = 0x80044701;
    return request == ZCULL_CONTEXT_SIZE ? MAKERESULT(Module_Libnx, LibnxError_NotFound) : __real_nvIoctl(fd, request, argp);
}

} // extern "C"
