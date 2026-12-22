#version 460
// "Topography" background, ported from Onyx Shell (GPLv3, https://github.com/dmhol/onyxshell by Uzu):
// two reads of the height maps (previous and next), a blend between them, contour lines and a few dots.
layout (location = 0) in vec2 uv;
layout (location = 0) out vec4 o;

layout (std140, binding = 0) uniform Params { float t; float k; } P;
layout (binding = 0) uniform sampler2D a;
layout (binding = 1) uniform sampler2D b;

float h(vec3 p) { p = fract(p * 0.3183099 + 0.1); p *= 17.0; return fract(p.x * p.y * p.z * (p.x + p.y + p.z)); }

float field(vec2 tc) { return (mix(texture(a, tc).r, texture(b, tc).r, P.k) + 0.5) * 14.0; }

void main() {
    vec2 px = vec2(uv.x * 1280.0, (1.0 - uv.y) * 720.0);
    vec2 tc = vec2(uv.x, 1.0 - uv.y);                     // in deko3d row 0 of a texture is the top
    float f = field(tc), d = abs(fract(f - 0.5) - 0.5);
    // The change of height over one pixel comes from the map, not from fwidth: on deko3d the y derivative is too small,
    // so horizontal lines got thinner than a pixel and broke into dashes.
    // The step is a pixel of 1280x720: the lines are as thick on a 1080p TV.
    float w = abs(field(tc + vec2(1.0 / 1280.0, 0.0)) - f) + abs(field(tc + vec2(0.0, 1.0 / 720.0)) - f);
    float line = (1.0 - smoothstep(0.0, 1.3 * w, d)) * 0.30;
    vec2 c = (px - vec2(640.0, 360.0)) / vec2(640.0, 360.0);
    float vig = clamp(1.0 - 0.35 * (c.x * c.x * 0.6 + c.y * c.y), 0.55, 1.0);
    float br = (0.92 + 0.08 * (1.0 - px.y / 720.0)) * vig;
    vec3 col = mix(vec3(19.0, 33.0, 45.0) / 255.0 * br, vec3(159.0, 179.0, 189.0) / 255.0, line);
    vec2 cell = floor(px / 90.0);
    if (h(vec3(cell, 3.0)) > 0.78) {
        vec2 dp = (cell + 0.15 + 0.7 * vec2(h(vec3(cell, 1.0)), h(vec3(cell, 2.0)))) * 90.0;
        float rad = 0.9 + 1.2 * h(vec3(cell, 4.0));
        float al = clamp(rad + 0.5 - length(px - dp), 0.0, 1.0) * (0.25 + 0.2 * sin(P.t * 0.8 + h(vec3(cell, 5.0)) * 6.2832));
        col = mix(col, vec3(200.0, 212.0, 218.0) / 255.0, al);
    }
    o = vec4(col, 1.0);
}
