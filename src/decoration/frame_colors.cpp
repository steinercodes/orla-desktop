#include "frame_colors.h"

#include <QHash>

#include <algorithm>
#include <array>
#include <cmath>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
using Channels = std::array<double, 3>;

struct Accent {
    QColor light;
    QColor dark;
    QColor onDark;
};

QColor translucent(int red, int green, int blue, double alpha)
{
    QColor color(red, green, blue);
    color.setAlphaF(static_cast<float>(alpha));
    return color;
}

double luminance(const Channels &channels)
{
    const auto linear = [](double value) {
        return value <= .03928 ? value / 12.92 : std::pow((value + .055) / 1.055, 2.4);
    };
    return .2126 * linear(channels[0]) + .7152 * linear(channels[1]) + .0722 * linear(channels[2]);
}

QColor quantized(const Channels &channels)
{
    const auto part = [](double value) { return static_cast<int>(std::round(std::clamp(value, 0., 1.) * 255)); };
    return {part(channels[0]), part(channels[1]), part(channels[2])};
}

// tuneAccent() of Theme.qml: readable on both themes.
Accent tuned(const QColor &color)
{
    const Channels source{color.redF(), color.greenF(), color.blueF()};
    Channels light = source;
    Channels dark = source;
    for (int count = 0; 1.05 / (luminance(light) + .05) < 4.6 && count < 40; ++count) {
        std::ranges::for_each(light, [](double &value) { value *= .95; });
    }
    for (int count = 0; (luminance(dark) + .05) / .06 < 7.5 && count < 40; ++count) {
        std::ranges::for_each(dark, [](double &value) { value += (1 - value) * .07; });
    }
    return {quantized(light), quantized(dark), quantized({source[0] * .16, source[1] * .16, source[2] * .16})};
}

Accent accentOf(const Appearance &appearance)
{
    static const QHash<QString, Accent> presets{
        {u"mare"_s, {0x0b7480, 0x5cc6cf, 0x04262b}}, {u"coral"_s, {0xbd4631, 0xff9d88, 0x3a0f06}},
        {u"sol"_s, {0x8f6200, 0xf0c05a, 0x2f2000}},  {u"mata"_s, {0x2c7549, 0x86d09c, 0x07280f}},
        {u"ceu"_s, {0x2a66b0, 0x8fbcf5, 0x07213f}},  {u"ameixa"_s, {0x86457f, 0xdba3d5, 0x340e30}},
    };
    return appearance.accent == "custom"_L1 ? tuned(appearance.customAccent)
                                            : presets.value(appearance.accent, presets.value(u"mare"_s));
}
} // namespace

FrameColors frameColors(const Appearance &appearance, bool dark, bool active, bool canBlur)
{
    const bool contrast = appearance.highContrast;
    const Accent accent = accentOf(appearance);
    FrameColors colors{
        .frame = {},
        .edge = dark ? translucent(220, 245, 247, .07) : translucent(255, 255, 255, .5),
        .rim = dark ? translucent(0, 0, 0, .5) : translucent(16, 45, 52, .1),
        .line = contrast ? (dark ? translucent(225, 245, 246, .42) : translucent(16, 45, 52, .4))
                         : (dark ? translucent(205, 238, 240, .1) : translucent(16, 45, 52, .11)),
        .ink = dark ? 0xe9f2f2 : 0x10272c,
        .ink2 = contrast ? (dark ? 0xe3eeee : 0x1d343a) : (dark ? 0xb5c6c8 : 0x3f565b),
        .ink3 = contrast ? (dark ? 0xc8d6d8 : 0x34494e) : (dark ? 0x8fa4a7 : 0x5a6f74),
        .frameInk3 = {},
        .fill = dark ? translucent(205, 238, 240, .065) : translucent(16, 55, 64, contrast ? .1 : .055),
        .fill2 = dark ? translucent(205, 238, 240, .12) : translucent(16, 55, 64, contrast ? .18 : .1),
        .danger = dark ? 0xff9a8b : 0xb5372a,
        .dangerInk = dark ? 0x3a0f06 : 0xffffff,
        .accent = dark ? accent.dark : accent.light,
        .accentInk = dark ? accent.onDark : QColor(Qt::white),
    };
    colors.frameInk3 = dark ? colors.ink3 : colors.ink2;

    const QColor base = dark ? (contrast ? 0x0a1114 : 0x162227) : 0xe8f0f0;
    const double glass =
        contrast || appearance.powerSaving || !canBlur ? 0 : std::clamp(appearance.glass, 0, 100) / 100.;
    if (glass > 0) {
        colors.frame = base;
        colors.frame.setAlphaF(static_cast<float>(active ? 1 - glass * (dark ? .42 : .46) : .97));
    } else {
        colors.frame = contrast ? base : QColor(dark ? 0x17242a : 0xe6eeee);
    }
    return colors;
}
} // namespace Orla
