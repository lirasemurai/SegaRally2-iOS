#version 460
#extension GL_GOOGLE_include_directive : require
// Original wheel fans and splash sprites only. Keep the texture premultiplied
// through filtering, shading and the ONE / ONE_MINUS_SRC_ALPHA blend.
layout(location = 0) in vec3 view_pos;
layout(location = 2) in vec2 uv;
layout(location = 3) in vec4 color;
layout(location = 4) flat in uint tex;
layout(location = 5) flat in uint flags;
layout(location = 6) in vec3 params;
layout(location = 11) flat in vec4 vpo_sun;
layout(location = 12) flat in vec4 vpo_fog_color;
layout(location = 13) flat in vec4 vpo_params;
layout(set = 0, binding = 0) uniform usampler2D texture_ram;
layout(location = 0) out vec4 out_color;
layout(location = 1) out vec4 out_motion;
layout(location = 2) out vec4 out_glow;

#include "r3d_texture.glsl"
#include "r3d_bilinear.glsl"

void main() {
    bool fan = (flags & TEX_ALPHA) != 0u;
    vec2 edge = min(uv, 1.0 - uv);
    float shape = fan ? smoothstep(0.0, 0.48, uv.y)
                      : smoothstep(0.0, 0.12, min(edge.x, edge.y));
    float opacity = shape * color.a * smoothstep(0.8, 3.8, -view_pos.z);
    if (opacity < 1.0 / 255.0) discard;

    ivec2 base = ivec2(int(tex & 2047u), int((tex >> 11) & 2047u));
    ivec2 size = ivec2(32 << int((tex >> 22) & 7u), 32 << int((tex >> 25) & 7u));
    vec4 t = bilinear(base, size, uv * vec2(size), 0, tex >> 28);
    if (any(isnan(t)) || any(isinf(t))) discard;
    if ((flags & INVERT_RGB) != 0u) t.rgb = vec3(t.a) - t.rgb;
    // Keep an isolated fan translucent even at a fully covered texel.
    t *= opacity * (fan ? 0.48 : 0.85);
    if (!(t.a >= 1.0 / 255.0)) discard;

    float light = fan ? clamp(vpo_params.x + max(params.x, 0.0) * vpo_sun.w, 0.0, 1.5) : 1.0;
    if ((flags & TRANSLATOR) != 0u) light *= 16.0;
    t.rgb = clamp(t.rgb * color.rgb * light, vec3(0.0), vec3(t.a));
    float fog = clamp(params.y * clamp(vpo_params.z - view_pos.z * vpo_params.y, 0.0, 1.0), 0.0, 1.0);
    t.rgb = mix(t.rgb, vpo_fog_color.rgb * vpo_fog_color.a * t.a, fog);
    out_color = t;
    out_motion = vec4(0.0);
    out_glow = vec4(0.0, 0.0, 0.0, t.a);
}
