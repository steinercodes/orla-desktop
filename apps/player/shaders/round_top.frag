#version 440

// The stage with the two round corners that the sheet has above. It cannot be done with RoundedClip: a video is not
// drawn inside of something that is hidden.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float radius;
    vec2 extent;
    float pixel; // How large one of the monitor is.
};
layout(binding = 1) uniform sampler2D source;

void main()
{
    vec2 point = qt_TexCoord0 * extent;
    // How far it is inside of the nearest corner, whose middle is at "radius" of both sides.
    vec2 inside = vec2(radius) - vec2(min(point.x, extent.x - point.x), point.y);
    float away = length(max(inside, vec2(0.0))) - radius;
    fragColor = texture(source, qt_TexCoord0) * (1.0 - smoothstep(-0.5 * pixel, 0.5 * pixel, away)) * qt_Opacity;
}
