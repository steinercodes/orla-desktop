#version 440

// The four waves of the stage: draw() of design/Midia.dc.html.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float phase;
    vec2 extent;   // Of the stage.
    vec4 strength; // Of each wave, from 0 to 1.
    vec4 ground;
    vec4 back;
    vec4 middle;
    vec4 near;
    vec4 front;
    float ceiling; // No wave goes above it: the title is there.
    float pixel;   // How large one of the monitor is.
};

vec3 wave(vec3 below, vec4 color, float number, float power, float alpha)
{
    float across = qt_TexCoord0.x;
    float rest = extent.y * (0.52 + number * 0.13);
    float height = min(extent.y * (0.03 + power * (0.24 - number * 0.03)), max(0.0, rest - ceiling) / 1.34);
    float turn = mod(number, 2.0) > 0.5 ? -1.0 : 1.0;
    float slow = across * (5.0 + number * 1.7) + phase * (1.2 + number * 0.34) * turn;
    float fast = across * (13.0 + number * 3.0) - phase * 2.1 + number;
    float line = rest + (sin(slow) + sin(fast) * 0.34) * height;
    // How steep it is, for an edge of one pixel.
    float slope = (cos(slow) * (5.0 + number * 1.7) + cos(fast) * (13.0 + number * 3.0) * 0.34) * height / extent.x;
    float away = (qt_TexCoord0.y * extent.y - line) / sqrt(1.0 + slope * slope);
    return mix(below, color.rgb, alpha * smoothstep(-0.7 * pixel, 0.7 * pixel, away));
}

void main()
{
    vec3 color = ground.rgb;
    color = wave(color, back, 0.0, strength.x, 0.55);
    color = wave(color, middle, 1.0, strength.y, 0.92);
    color = wave(color, near, 2.0, strength.z, 0.92);
    color = wave(color, front, 3.0, strength.w, 0.92);
    fragColor = vec4(color, 1.0) * qt_Opacity;
}
