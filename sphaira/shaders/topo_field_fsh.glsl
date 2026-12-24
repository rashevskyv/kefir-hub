#version 460
// "Topography" background, ported from Onyx Shell (GPLv3, https://github.com/dmhol/onyxshell by Uzu):
// the height map, a smooth noise that changes slowly. Computed rarely and at half resolution, stored around zero.
layout (location = 0) in vec2 uv;
layout (location = 0) out vec4 o;

layout (std140, binding = 0) uniform Params { float t; } P;

float h(vec3 p) { p = fract(p * 0.3183099 + 0.1); p *= 17.0; return fract(p.x * p.y * p.z * (p.x + p.y + p.z)); }

float n(vec3 x) {
    vec3 i = floor(x), f = fract(x);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(mix(h(i), h(i + vec3(1,0,0)), f.x), mix(h(i + vec3(0,1,0)), h(i + vec3(1,1,0)), f.x), f.y),
               mix(mix(h(i + vec3(0,0,1)), h(i + vec3(1,0,1)), f.x), mix(h(i + vec3(0,1,1)), h(i + vec3(1,1,1)), f.x), f.y), f.z);
}

void main() {
    vec2 px = vec2(uv.x * 1280.0, (1.0 - uv.y) * 720.0);
    float z = P.t * 0.035;
    float v = n(vec3(px / 330.0, z)) * 0.62 + n(vec3(px / 150.0, z * 1.3 + 5.0)) * 0.28 + n(vec3(px / 70.0, z * 1.7 + 9.0)) * 0.10;
    o = vec4(v - 0.5, 0.0, 0.0, 1.0);
}
