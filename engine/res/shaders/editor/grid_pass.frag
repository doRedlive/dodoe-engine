#version 450 core

// Infinite editor ground grid, Unity-style: per-pixel ray/plane intersection,
// analytically anti-aliased lines (fwidth), density-driven fade for minor/major
// lines, distance fade toward the horizon. Occlusion is done by manually
// comparing the analytic grid depth against the scene depth SRV (the same
// pattern the skybox pass uses for its non-depth-test variant).

#include "common/shader_parameter_sets.glsl"

layout(location = 0) in vec2 v_UV;
layout(location = 0) out vec4 o_Color;

layout(set = DOE_SET_PASS, binding = DOE_PASS_BINDING_CONSTANTS) uniform EditorGridConstants {
    mat4 u_InverseViewProjection;
    mat4 u_ViewProjection;
    vec4 u_CameraWorld;   // xyz: camera world position
    vec4 u_Plane;          // xyz: plane normal, w: plane distance
    vec4 u_Params;        // x: minor spacing, y: major spacing, z: fade begin, w: fade end
    vec4 u_Visibility;    // x: grid lines, y: world axes
};

layout(set = DOE_SET_PASS, binding = DOE_PASS_BINDING_INPUT0) uniform texture2D u_SceneDepth;
layout(set = DOE_SET_PASS, binding = DOE_PASS_BINDING_SAMPLER) uniform sampler u_Sampler;

float gridLine(vec2 coord, float spacing, vec2 derivative) {
    // Fade each orientation independently at oblique camera angles.
    vec2 pixels = vec2(max(spacing, 1e-5)) / derivative;
    vec2 distance_px = abs(fract(coord / max(spacing, 1e-5) + 0.5) - 0.5) * pixels;
    vec2 coverage = (1.0 - smoothstep(vec2(0.05), vec2(1.05), distance_px))
                  * smoothstep(vec2(3.0), vec2(10.0), pixels);
    return max(coverage.x, coverage.y);
}

float axisLine(float coord, float derivative) {
    float d = abs(coord) / max(derivative * 1.5, 1e-5);
    return 1.0 - clamp(d, 0.0, 1.0);
}

void main()
{
    o_Color = vec4(0.0);

    vec2 ndc = vec2(v_UV.x * 2.0 - 1.0, 1.0 - 2.0 * v_UV.y);

    vec4 near_point = u_InverseViewProjection * vec4(ndc, 0.0, 1.0);
    vec4 far_point = u_InverseViewProjection * vec4(ndc, 1.0, 1.0);
    if (abs(near_point.w) < 1e-6 || abs(far_point.w) < 1e-6) {
        discard;
    }
    vec3 origin = near_point.xyz / near_point.w;
    vec3 ray = far_point.xyz / far_point.w - origin;
    if (!(dot(ray, ray) > 1e-12)) {
        discard;
    }

    vec3 plane_n = u_Plane.xyz;
    float denom = dot(plane_n, ray);
    if (abs(denom) < 1e-6) {
        discard;
    }
    float t = (u_Plane.w - dot(plane_n, origin)) / denom;
    if (!(t >= 0.0) || !(t <= 1.0)) {
        discard;
    }
    vec3 point = origin + ray * t;

    vec4 clip = u_ViewProjection * vec4(point, 1.0);
    if (!(clip.w > 1e-6) || !(clip.z / clip.w >= 0.0) || !(clip.z / clip.w <= 1.0)) {
        discard;
    }
    float grid_depth = clip.z / clip.w;

    vec2 grid_coord = (abs(plane_n.y) > 0.5) ? point.xz : point.xy;
    vec2 derivative = max(fwidth(grid_coord), vec2(1e-6));
    if (u_CameraWorld.w > 0.5) {
        float scene_depth = texture(sampler2D(u_SceneDepth, u_Sampler), v_UV).x;
        if (scene_depth + 1e-6 < grid_depth) discard;
    }
    float minor = gridLine(grid_coord, u_Params.x, derivative) * u_Visibility.x;
    float major = gridLine(grid_coord, u_Params.y, derivative) * u_Visibility.x;
    float axis_u = axisLine(grid_coord.x, derivative.x) * u_Visibility.y;
    float axis_v = axisLine(grid_coord.y, derivative.y) * u_Visibility.y;

    float dist = length(point - u_CameraWorld.xyz);
    float fade_begin = max(u_Params.z, 1.0);
    float fade_end = max(u_Params.w, fade_begin + max(1.0, fade_begin * 0.001));
    float fade = 1.0 - smoothstep(fade_begin, fade_end, dist);

    float axis = max(axis_u, axis_v);
    // Suppress long spokes when one direction is already subpixel near the
    // horizon. A face-on 2D view keeps the same contrast across the viewport.
    float grazing = abs(dot(plane_n, normalize(ray)));
    float ground = smoothstep(0.035, 0.32, grazing);
    float lines = max(minor * 0.17, major * 0.32) * ground;
    float alpha = max(lines, axis * 0.69 * smoothstep(0.01, 0.12, grazing)) * fade;
    if (alpha <= 0.002) discard;
    vec3 grid_color = mix(vec3(0.43, 0.47, 0.53), vec3(0.61, 0.65, 0.72), major);
    bool xy_plane = abs(plane_n.z) > 0.5;
    vec3 axis_color = xy_plane
        ? ((axis_u >= axis_v) ? vec3(0.30, 0.62, 0.30) : vec3(0.78, 0.28, 0.28))
        : ((axis_u >= axis_v) ? vec3(0.28, 0.45, 0.85) : vec3(0.78, 0.28, 0.28));
    vec3 rgb = mix(grid_color, axis_color, smoothstep(0.0, 0.45, axis));
    o_Color = vec4(rgb, alpha);
}
