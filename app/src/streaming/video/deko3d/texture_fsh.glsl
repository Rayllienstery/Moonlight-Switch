#version 460

layout (location = 0) in vec2 vTextureCoord;
layout (location = 0) out vec4 outColor;

layout (binding = 0) uniform sampler2D plane0;
layout (binding = 1) uniform sampler2D plane1;

layout (std140, binding = 0) uniform Transformation
{
    mat3 yuvmat;
    vec3 offset;
    vec4 uv_data;
    // x = brightness (-1..1), y = contrast (0..2, 1 neutral),
    // z = saturation (0..2, 1 neutral), w = gamma (0..2, 1 neutral)
    vec4 color_adjust;
    // rgb channel gains (-1..1, 0 neutral) applied after grade
    vec4 color_rgb;
} u;

vec3 applyColorAdjust(vec3 rgb)
{
    rgb += u.color_adjust.x;
    rgb = (rgb - 0.5) * u.color_adjust.y + 0.5;
    float luma = dot(rgb, vec3(0.2126, 0.7152, 0.0722));
    rgb = mix(vec3(luma), rgb, u.color_adjust.z);

    float gamma = max(u.color_adjust.w, 0.01);
    // Slider 100% => gamma 1.0 (identity). Lower = brighter mids, higher = darker.
    rgb = pow(max(rgb, vec3(0.0)), vec3(1.0 / gamma));
    rgb += u.color_rgb.rgb;
    return clamp(rgb, 0.0, 1.0);
}

void main()
{
    vec2 uv = (vTextureCoord - u.uv_data.xy) * u.uv_data.zw;

    vec3 yuv = vec3(texture(plane0, uv).r, texture(plane1, uv).r,
                    texture(plane1, uv).g) - u.offset;
    vec3 rgb = u.yuvmat * yuv;

    outColor = vec4(applyColorAdjust(clamp(rgb, 0.0, 1.0)), 1.0);
}
