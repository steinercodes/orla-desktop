#version 140

#include "colormanagement.glsl"
#include "saturation.glsl"

uniform sampler2D sampler;
uniform int textureWidth;
uniform int textureHeight;
uniform vec4 modulation;
// Left, bottom, right and top of the content inside the image.
uniform vec4 contentArea;
uniform float radius;
// Device pixels of the line that the frame draws around the content.
uniform float lineWidth;

in vec2 texcoord0;
out vec4 fragColor;

vec4 roundedContent()
{
    vec4 original = texture(sampler, texcoord0);
    vec2 size = vec2(textureWidth, textureHeight);
    vec2 position = texcoord0 * size;
    vec2 low = contentArea.xy;
    vec2 high = contentArea.zw;
    vec2 center = clamp(position, low + radius, high - radius);
    vec2 offset = position - center;
    // The square line around the content must follow the arc too.
    bool inCorner = offset.x != 0.0 && offset.y != 0.0
        && all(greaterThan(position, low - lineWidth)) && all(lessThan(position, high + lineWidth));
    if (!inCorner) {
        return original;
    }

    // Both colors come from the straight part of the side frame, so they follow its state and glass.
    // The frame is read a little farther from the content, between the line and the light outer edge.
    float side = sign(offset.x);
    float edge = side < 0.0 ? low.x : high.x;
    vec4 line = texture(sampler, vec2(edge + side * 0.5 * lineWidth, center.y) / size);
    vec4 frame = texture(sampler, vec2(edge + side * 3.0 * lineWidth, center.y) / size);
    float outside = length(offset) - radius;
    vec4 result = mix(original, line, clamp(outside + 0.5, 0.0, 1.0));
    return mix(result, frame, clamp(outside - lineWidth + 0.5, 0.0, 1.0));
}

void main()
{
    // Same steps as KWin's own window shader.
    vec4 color = encodingToNits(roundedContent(), sourceNamedTransferFunction,
                                sourceTransferFunctionParams.x, sourceTransferFunctionParams.y);
    color.rgb = (colorimetryTransform * vec4(color.rgb, 1.0)).rgb;
    color = adjustSaturation(color) * modulation;
    color.rgb = doTonemapping(color.rgb);
    fragColor = nitsToDestinationEncoding(color);
}
