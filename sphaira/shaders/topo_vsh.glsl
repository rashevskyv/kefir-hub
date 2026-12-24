#version 460
// "Topography" background, ported from Onyx Shell (GPLv3, https://github.com/dmhol/onyxshell by Uzu):
// one triangle over the whole target, uv 0..1 with y going up.
layout (location = 0) out vec2 uv;

void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    uv = p;
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
