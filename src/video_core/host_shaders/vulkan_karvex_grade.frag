// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#version 450

layout(location = 0) in vec2 texcoord;
layout(location = 0) out vec4 frag_color;

layout(binding = 0) uniform sampler2D input_texture;

layout(push_constant) uniform PushConstants {
    vec2 texel_size;
    float cas_sharpness;
    float contrast;
    float saturation;
    float exposure;
    float cas_enabled;
} pc;

// Contrast-adaptive sharpening in the same encoded space as the rest of the present path.
// Neighbourhood: centre plus axis samples. Peak lobe follows the public CAS range.
vec3 ApplyCas(vec2 uv) {
    const vec3 a = textureLodOffset(input_texture, uv, 0.0, ivec2(0, -1)).rgb;
    const vec3 b = textureLodOffset(input_texture, uv, 0.0, ivec2(-1, 0)).rgb;
    const vec3 c = textureLod(input_texture, uv, 0.0).rgb;
    const vec3 d = textureLodOffset(input_texture, uv, 0.0, ivec2(1, 0)).rgb;
    const vec3 e = textureLodOffset(input_texture, uv, 0.0, ivec2(0, 1)).rgb;

    const vec3 mn = min(c, min(min(a, b), min(d, e)));
    const vec3 mx = max(c, max(max(a, b), max(d, e)));
    vec3 amp = clamp(min(mn, 1.0 - mx) / max(mx, vec3(1.0e-4)), 0.0, 1.0);
    amp = sqrt(amp);

    const float peak = -1.0 / mix(8.0, 5.0, clamp(pc.cas_sharpness, 0.0, 1.0));
    const vec3 w = amp * peak;
    const vec3 rcp = 1.0 / (1.0 + 4.0 * w);
    return clamp((c + (a + b + d + e) * w) * rcp, 0.0, 1.0);
}

void main() {
    vec4 src = textureLod(input_texture, texcoord, 0.0);
    vec3 rgb = src.rgb;
    if (pc.cas_enabled > 0.5) {
        rgb = ApplyCas(texcoord);
    }

    rgb *= pc.exposure;
    rgb = (rgb - vec3(0.5)) * pc.contrast + vec3(0.5);
    const float luma = dot(rgb, vec3(0.2126, 0.7152, 0.0722));
    rgb = mix(vec3(luma), rgb, pc.saturation);
    frag_color = vec4(clamp(rgb, 0.0, 1.0), src.a);
}
