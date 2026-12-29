#pragma once

// Switch 2: draws an NV12 picture of the hardware decoder with GLES3, under the nanovg UI.
// Draw() is called between nvgBeginFrame() and nvgEndFrame(): nanovg draws at its end, so over the picture.

#include "video_engine.hpp"
#include "ui/types.hpp"

namespace sphaira::video {

class Nv12Picture {
public:
    Nv12Picture() = default;
    ~Nv12Picture();
    Nv12Picture(const Nv12Picture&) = delete;
    void operator=(const Nv12Picture&) = delete;

    void Upload(const Frame& frame);
    // clears the screen to black and draws into rect (1280x720 coordinates).
    void Draw(const Vec4& rect);
    // the size to show: the pixel shape, and the turn of a phone video.
    auto Size() const -> Vec2;

private:
    unsigned m_program{};
    unsigned m_textures[2]{};
    int m_w{}, m_h{};       // of the picture
    int m_rotation{};
    float m_aspect{1.f};
    Matrix m_matrix{};
    bool m_full_range{};
};

} // namespace sphaira::video
