#version 440

// The sea of the welcome: a sky with the sun or the moon, and five waves in the color of the person, as those that
// draw() of design/Midia.dc.html has. All of it is measured in heights of the scene.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float phase;  // Seconds of movement.
    vec2 scene;   // The size of all of it.
    vec2 corner;  // Where this part of it begins,
    vec2 part;    // and how large it is.
    vec2 sun;     // Where the sun is, from 0 to 1.
    float level;  // The tide: 0 at rest, 1 over everything, and -1 out of sight.
    float air;    // How much there is of the sky. Without it, what is behind the window is seen.
    float night;  // From 0 to 1.
    float blur;   // Of every edge, for what is behind glass.
    float pixel;  // How large one of the monitor is.
    vec4 tone;    // The color for the light theme,
    vec4 bright;  // the one for the dark theme,
    vec4 ground;  // and the darkest one.
    vec4 warm;
};

const int waves = 5;
const float HORIZON = 0.655;

float hash(vec2 point)
{
    vec2 p = fract(point * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

vec3 skyAt(vec2 point, vec2 light, float edge)
{
    // It stays dark behind the words, and all of the light is near the horizon.
    float fall = pow(smoothstep(0.0, 0.7, point.y), 4.0);
    vec3 day = mix(tone.rgb * 0.74, mix(tone.rgb, bright.rgb, 0.55), fall);
    vec3 dark = mix(ground.rgb, mix(ground.rgb, tone.rgb, 0.7), fall);
    vec3 color = mix(day, dark, night);

    if (night > 0.0 && blur <= 0.0) {
        vec2 cell = point * 26.0;
        float chance = hash(floor(cell));
        vec2 place = vec2(hash(floor(cell) + 7.0), hash(floor(cell) + 13.0)) * 0.7 + 0.15;
        float size = 0.02 + 0.05 * fract(chance * 57.0);
        float star = smoothstep(size, 0.0, length(fract(cell) - place)) * step(0.72, chance);
        color += star * night * (0.55 + 0.35 * sin(phase * 1.3 + chance * 90.0)) * (1.0 - fall);
    }

    // The light near the horizon, and around the sun.
    float low = exp(-max(HORIZON - point.y, 0.0) * 11.0);
    float away = length(point - light);
    float around = exp(-max(length((point - light) * vec2(0.42, 1.0)), 0.0) * 3.4);
    color = mix(color, warm.rgb, low * around * mix(0.62, 0.3, night));
    color = mix(color, warm.rgb, exp(-away * 9.0) * mix(0.62, 0.36, night));
    float radius = mix(0.082, 0.06, night);
    vec3 disc = mix(warm.rgb, vec3(1.0), 0.55 * smoothstep(radius, 0.0, away));
    return mix(color, disc, smoothstep(edge, -edge, away - radius));
}

void main()
{
    vec2 point = (corner + qt_TexCoord0 * part) / scene.y;
    vec2 light = sun * vec2(scene.x / scene.y, 1.0);
    float edge = max(blur, 0.7 * pixel) / scene.y;
    // What is sharp has no place behind glass.
    float fine = blur > 0.0 ? 0.0 : 1.0;

    vec4 color = air > 0.0 ? vec4(skyAt(point, light, edge), 1.0) * air : vec4(0.0);
    for (int i = 0; i < waves; ++i) {
        float number = float(i);
        float near = number / float(waves - 1);
        float turn = mod(number, 2.0) > 0.5 ? -1.0 : 1.0;
        float size = 0.007 + 0.0075 * near;
        float along = 6.6 - 2.6 * near;
        float slow = point.x * along + phase * (0.30 + 0.16 * near) * turn + number * 1.9;
        float mid = point.x * along * 2.3 - phase * 0.52 * turn + number * 4.1;
        float fast = point.x * along * 5.1 + phase * 0.9 + number * 2.7;
        float line = HORIZON + 0.078 * number * (0.82 + 0.18 * near) - level * (1.03 + 0.03 * number)
            + (sin(slow) + 0.42 * sin(mid) + 0.13 * sin(fast)) * size;
        // How steep it is, for an edge of one pixel.
        float slope = (cos(slow) + 0.42 * 2.3 * cos(mid) + 0.13 * 5.1 * cos(fast)) * along * size;
        float depth = (point.y - line) / sqrt(1.0 + slope * slope);
        float cover = smoothstep(-edge, edge, depth);
        if (cover <= 0.0) {
            continue;
        }

        // Over everything, it is not as dark as at the feet of the person.
        float high = clamp(level, 0.0, 1.0);
        vec3 day = mix(mix(tone.rgb, bright.rgb, 0.62), tone.rgb * mix(0.5, 0.85, high), near);
        vec3 dark = mix(mix(ground.rgb, tone.rgb, 0.95), mix(ground.rgb * 0.75, tone.rgb * 0.42, high), near);
        vec3 water = mix(day, dark, night);
        water *= 1.0 - 0.22 * clamp(depth / 0.3, 0.0, 1.0);
        // The light that comes through the top of a wave, and the thin line of foam on it.
        float crest = max(depth, 0.0);
        water += bright.rgb * exp(-crest / 0.026) * mix(0.2, 0.13, near) * mix(1.0, 0.8, night);
        float broken = 0.55 + 0.45 * sin(point.x * (19.0 + number * 5.0) + phase * 0.4 * turn + number * 3.0);
        // The first one is a real edge when there is no sky over it.
        float border = number < 0.5 ? 1.0 - air : 0.0;
        water = mix(water, vec3(1.0), exp(-crest / mix(0.0021, 0.006, border)) * mix(broken, 1.0, border)
            * mix(mix(0.62, 0.34, night), 0.9, border) * fine);
        // The path of the light on the water.
        float far = max(point.y - HORIZON + level, 0.0);
        float width = 0.045 + 0.42 * far;
        float aside = (point.x - light.x) / width;
        float path = exp(-aside * aside);
        float ripple = sin(point.y * (300.0 - 170.0 * near) + sin(point.x * 13.0 + phase * 0.8 + number) * 2.4 - phase * 1.7);
        water += warm.rgb * path * mix(0.09, smoothstep(0.45, 1.0, ripple) * 0.3, fine) * exp(-far * 3.2) * mix(1.0, 0.7, night);

        color = mix(color, vec4(water, 1.0), cover * mix(0.88, 1.0, min(1.0, near * 1.5)));
    }
    // So little that nobody sees it, and without it the gradients would have steps.
    color.rgb += (fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) - 0.5) / 255.0 * color.a;
    fragColor = color * qt_Opacity;
}
