#version 440

// The two shadows of a filter: drop-shadow() or a text-shadow of CSS behind a picture or a text: its opacity, blurred
// and in one color. Both are Gaussians.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float room;    // Around the source, for the shadow.
    vec2 extent;   // Of the source.
    vec4 near;     // The color of the first shadow.
    vec4 far;
    vec2 nearForm; // Its offset down, and its deviation.
    vec2 farForm;
};
layout(binding = 1) uniform sampler2D source;

const int reach = 3;

float blurred(vec2 point, vec2 form)
{
    float sum = 0.0;
    float weights = 0.0;
    for (int y = -reach; y <= reach; ++y) {
        for (int x = -reach; x <= reach; ++x) {
            // In deviations, close enough to each other for no step to be seen.
            vec2 away = vec2(x, y) * 0.8;
            float weight = exp(-0.5 * dot(away, away));
            vec2 at = (point - vec2(0.0, form.x) + away * form.y) / extent;
            vec2 inside = step(vec2(0.0), at) * step(at, vec2(1.0));
            sum += weight * inside.x * inside.y * texture(source, at).a;
            weights += weight;
        }
    }
    return sum / weights;
}

vec4 shadow(vec2 point, vec4 color, vec2 form)
{
    return form.y > 0.0 ? color * blurred(point, form) : vec4(0.0);
}

void main()
{
    vec2 point = qt_TexCoord0 * (extent + 2.0 * room) - room;
    vec4 above = shadow(point, near, nearForm);
    vec4 below = shadow(point, far, farForm);
    fragColor = (above + below * (1.0 - above.a)) * qt_Opacity;
}
