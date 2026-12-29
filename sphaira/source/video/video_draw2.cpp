#include "video_draw2.hpp"
#include "log.hpp"

#include <GLES3/gl3.h>

#include <utility>

namespace sphaira::video {
namespace {

// corners: xy on the screen, zw in the picture (0..1 of its visible part).
constexpr const char* VERTEX = R"(#version 300 es
uniform vec4 corners[4];
out vec2 tcoord;
void main() {
    vec4 corner = corners[gl_VertexID];
    tcoord = corner.zw;
    gl_Position = vec4(corner.xy, 0.0, 1.0);
}
)";

constexpr const char* FRAGMENT = R"(#version 300 es
precision highp float;
uniform sampler2D luma;
uniform sampler2D chroma;
uniform vec4 matrix[3];
in vec2 tcoord;
out vec4 color;
void main() {
    // the colour of two pixels belongs to the left one of them.
    vec2 shift = vec2(0.25 / float(textureSize(chroma, 0).x), 0.0);
    vec4 c = vec4(texture(luma, tcoord).r, texture(chroma, tcoord + shift).rg, 1.0);
    color = vec4(dot(matrix[0], c), dot(matrix[1], c), dot(matrix[2], c), 1.0);
}
)";

auto Compile(GLenum type, const char* source) -> GLuint {
    const auto shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok{};
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char info[256]{};
        glGetShaderInfoLog(shader, sizeof(info), nullptr, info);
        log_write("[video] shader: %s\n", info);
    }
    return shader;
}

auto Link() -> GLuint {
    const auto vertex = Compile(GL_VERTEX_SHADER, VERTEX);
    const auto fragment = Compile(GL_FRAGMENT_SHADER, FRAGMENT);
    const auto program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    GLint ok{};
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        log_write("[video] the picture program does not link\n");
    }
    return program;
}

// the same numbers as GetMatrix() of video_renderer.cpp, for 8 bits.
void GetMatrix(Matrix matrix, bool full_range, float (&out)[3][4]) {
    float kr{0.299f}, kb{0.114f};
    if (matrix == Matrix::BT709) {
        kr = 0.2126f, kb = 0.0722f;
    } else if (matrix == Matrix::BT2020) {
        kr = 0.2627f, kb = 0.0593f;
    }
    const auto kg = 1.f - kr - kb;
    const auto luma = full_range ? 1.f : 255.f / 219.f;
    const auto chroma = full_range ? 1.f : 255.f / 224.f;
    const auto luma_offset = full_range ? 0.f : -16.f / 255.f * luma;
    const auto chroma_offset = -128.f / 255.f * chroma;

    const float u[3]{0.f, -2.f * kb * (1.f - kb) / kg, 2.f * (1.f - kb)};
    const float v[3]{2.f * (1.f - kr), -2.f * kr * (1.f - kr) / kg, 0.f};
    for (int i = 0; i < 3; i++) {
        out[i][0] = luma;
        out[i][1] = u[i] * chroma;
        out[i][2] = v[i] * chroma;
        out[i][3] = luma_offset + (u[i] + v[i]) * chroma_offset;
    }
}

auto Get(GLenum what) -> GLint {
    GLint value{};
    glGetIntegerv(what, &value);
    return value;
}

} // namespace

Nv12Picture::~Nv12Picture() {
    glDeleteTextures(2, m_textures);
    glDeleteProgram(m_program);
}

auto Nv12Picture::Size() const -> Vec2 {
    auto size = Vec2{m_w * m_aspect, static_cast<float>(m_h)};
    if (m_rotation % 180) {
        std::swap(size.x, size.y);
    }
    return size;
}

void Nv12Picture::Upload(const Frame& frame) {
    // the planes: rows of the width rounded up to even (HwDecoder::Copy()).
    const int w = (frame.w + 1) & ~1, h = (frame.h + 1) & ~1;
    if (frame.rgba.size() != static_cast<size_t>(w) * h * 3 / 2) {
        return;
    }
    // nanovg keeps track of what it has bound: everything is put back.
    const auto active = Get(GL_ACTIVE_TEXTURE);
    glActiveTexture(GL_TEXTURE0);
    const auto bound = Get(GL_TEXTURE_BINDING_2D);
    const auto alignment = Get(GL_UNPACK_ALIGNMENT);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    const bool resized = !m_textures[0] || frame.w != m_w || frame.h != m_h;
    if (resized) {
        glDeleteTextures(2, m_textures);
        glGenTextures(2, m_textures);
    }
    for (int i = 0; i < 2; i++) {
        glBindTexture(GL_TEXTURE_2D, m_textures[i]);
        const int tw = w >> i, th = h >> i;
        if (resized) {
            glTexStorage2D(GL_TEXTURE_2D, 1, i ? GL_RG8 : GL_R8, tw, th);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, tw, th, i ? GL_RG : GL_RED, GL_UNSIGNED_BYTE, frame.rgba.data() + (i ? static_cast<size_t>(w) * h : 0));
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
    glBindTexture(GL_TEXTURE_2D, bound);
    glActiveTexture(active);

    m_w = frame.w;
    m_h = frame.h;
    m_rotation = frame.rotation;
    m_aspect = frame.aspect;
    m_matrix = frame.matrix;
    m_full_range = frame.full_range;
}

void Nv12Picture::Draw(const Vec4& rect) {
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    if (!m_textures[0]) {
        return;
    }
    if (!m_program) {
        m_program = Link();
    }

    const auto program = Get(GL_CURRENT_PROGRAM);
    const auto active = Get(GL_ACTIVE_TEXTURE);
    GLint bound[2];
    for (int i = 0; i < 2; i++) {
        glActiveTexture(GL_TEXTURE0 + i);
        bound[i] = Get(GL_TEXTURE_BINDING_2D);
        glBindTexture(GL_TEXTURE_2D, m_textures[i]);
    }
    constexpr GLenum CAPS[]{GL_BLEND, GL_CULL_FACE, GL_DEPTH_TEST, GL_STENCIL_TEST, GL_SCISSOR_TEST};
    bool enabled[std::size(CAPS)];
    for (size_t i = 0; i < std::size(CAPS); i++) {
        enabled[i] = glIsEnabled(CAPS[i]);
        glDisable(CAPS[i]);
    }
    GLboolean mask[4];
    glGetBooleanv(GL_COLOR_WRITEMASK, mask);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glUseProgram(m_program);

    const auto left = rect.x / SCREEN_WIDTH * 2.f - 1.f;
    const auto right = (rect.x + rect.w) / SCREEN_WIDTH * 2.f - 1.f;
    const auto top = 1.f - rect.y / SCREEN_HEIGHT * 2.f;
    const auto bottom = 1.f - (rect.y + rect.h) / SCREEN_HEIGHT * 2.f;
    const float positions[4][2]{{left, top}, {right, top}, {left, bottom}, {right, bottom}};
    // the textures are one pixel larger than an odd picture: that one is not shown.
    const float u = static_cast<float>(m_w) / ((m_w + 1) & ~1), v = static_cast<float>(m_h) / ((m_h + 1) & ~1);
    const float coordinates[4][2]{{0.f, 0.f}, {u, 0.f}, {0.f, v}, {u, v}};
    // which corner of the picture goes to each corner of the rect.
    static constexpr u8 ROTATIONS[4][4]{{0, 1, 2, 3}, {2, 0, 3, 1}, {3, 2, 1, 0}, {1, 3, 0, 2}};
    const auto& rotation = ROTATIONS[(m_rotation / 90) % 4];
    float corners[4][4];
    for (int i = 0; i < 4; i++) {
        corners[i][0] = positions[i][0];
        corners[i][1] = positions[i][1];
        corners[i][2] = coordinates[rotation[i]][0];
        corners[i][3] = coordinates[rotation[i]][1];
    }
    float matrix[3][4];
    GetMatrix(m_matrix, m_full_range, matrix);

    glUniform1i(glGetUniformLocation(m_program, "luma"), 0);
    glUniform1i(glGetUniformLocation(m_program, "chroma"), 1);
    glUniform4fv(glGetUniformLocation(m_program, "corners"), 4, &corners[0][0]);
    glUniform4fv(glGetUniformLocation(m_program, "matrix"), 3, &matrix[0][0]);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    glUseProgram(program);
    glColorMask(mask[0], mask[1], mask[2], mask[3]);
    for (size_t i = 0; i < std::size(CAPS); i++) {
        if (enabled[i]) {
            glEnable(CAPS[i]);
        }
    }
    for (int i = 0; i < 2; i++) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, bound[i]);
    }
    glActiveTexture(active);
}

} // namespace sphaira::video
