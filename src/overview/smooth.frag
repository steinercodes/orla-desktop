#version 140

#include "colormanagement.glsl"
#include "saturation.glsl"

uniform sampler2D sampler;
uniform int textureWidth;
uniform int textureHeight;
uniform vec4 modulation;
// Pixels of the picture on each side of one pixel of the screen, and how many times to look at them.
uniform float reach;
uniform int samples;

in vec2 texcoord0;
out vec4 fragColor;

vec4 smoothed()
{
    if (samples <= 1) {
        return texture(sampler, texcoord0);
    }
    vec2 pixel = reach / vec2(textureWidth, textureHeight);
    vec4 sum = vec4(0.0);
    for (int y = 0; y < samples; ++y) {
        for (int x = 0; x < samples; ++x) {
            sum += texture(sampler, texcoord0 + ((vec2(x, y) + 0.5) / float(samples) - 0.5) * pixel);
        }
    }
    return sum / float(samples * samples);
}

void main()
{
    // Same steps as KWin's own window shader.
    vec4 color = encodingToNits(smoothed(), sourceNamedTransferFunction,
                                sourceTransferFunctionParams.x, sourceTransferFunctionParams.y);
    color.rgb = (colorimetryTransform * vec4(color.rgb, 1.0)).rgb;
    color = adjustSaturation(color) * modulation;
    color.rgb = doTonemapping(color.rgb);
    fragColor = nitsToDestinationEncoding(color);
}
