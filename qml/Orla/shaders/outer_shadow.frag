#version 440

// The two layers of a box-shadow of CSS around a rounded rectangle, but nothing inside of it unless asked: what is behind
// a translucent surface must not get darker. A blur of CSS is a Gaussian with half of that radius as its deviation.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float room;    // Around the rectangle, for the shadow.
    float radius;
    vec2 extent;   // Of the rectangle.
    vec4 near;     // The color of the first layer.
    vec4 far;
    vec2 nearForm; // Its offset down, and its deviation.
    vec2 farForm;
    float behind;  // 1 when the shadow is also inside.
};

const int samples = 12;

// The error function, by Abramowitz and Stegun 7.1.27: up to 0.0005 from the real one.
float erf(float x)
{
    float a = abs(x);
    float d = 1.0 + a * (0.278393 + a * (0.230389 + a * (0.000972 + a * 0.078108)));
    d *= d;
    return sign(x) * (1.0 - 1.0 / (d * d));
}

// How much of a blurred rounded rectangle, centered at the origin, there is at this point.
float blurred(vec2 point, vec2 half_, float corner, float deviation)
{
    float first = max(point.y - half_.y, -3.0 * deviation);
    float last = min(point.y + half_.y, 3.0 * deviation);
    float size = (last - first) / float(samples);
    if (size <= 0.0) {
        return 0.0;
    }
    float scale = 0.70710678 / deviation;
    float sum = 0.0;
    float weights = 0.39894228 / deviation * size;
    for (int i = 0; i < samples; ++i) {
        // A row of the rectangle, that far from the point, and its blur from side to side.
        float away = first + (float(i) + 0.5) * size;
        float over = max(abs(point.y - away) - (half_.y - corner), 0.0);
        float reach = half_.x - corner + sqrt(max(corner * corner - over * over, 0.0));
        sum += (erf((point.x + reach) * scale) - erf((point.x - reach) * scale)) * 0.5
            * exp(-0.5 * away * away / (deviation * deviation));
    }
    return sum * weights;
}

vec4 layer(vec2 point, vec2 half_, vec4 color, vec2 form)
{
    return form.y > 0.0 ? color * blurred(point - vec2(0.0, form.x), half_, radius, form.y) : vec4(0.0);
}

void main()
{
    vec2 half_ = extent * 0.5;
    vec2 point = qt_TexCoord0 * (extent + 2.0 * room) - room - half_;
    vec2 corner = abs(point) - half_ + radius;
    float outside = length(max(corner, 0.0)) + min(max(corner.x, corner.y), 0.0) - radius;
    float visible = clamp(outside / max(fwidth(outside), 0.0001) + 0.5, 0.0, 1.0);
    vec4 below = layer(point, half_, far, farForm);
    vec4 above = layer(point, half_, near, nearForm);
    fragColor = (above + below * (1.0 - above.a)) * max(visible, behind) * qt_Opacity;
}
