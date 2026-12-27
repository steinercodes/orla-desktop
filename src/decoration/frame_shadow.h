#pragma once

#include <QImage>
#include <QList>
#include <QMarginsF>
#include <QRectF>

namespace Orla
{
struct ShadowLayer {
    int offset;
    int blur; // CSS blur radius; the standard deviation is half of it.
    QColor color;
};

// --sh3 of an active window or --sh2 of the other ones, as in qml/Orla/Theme.qml.
[[nodiscard]] QList<ShadowLayer> shadowLayers(bool dark, bool active);

// Nine-patch image: the window covers everything but the padding, and the middle can be stretched.
struct FrameShadow {
    QImage image;
    QRectF stretchable;
    QMarginsF padding;
};

// The layers with a line of 1 px around the window. Transparent under the window, as in CSS.
[[nodiscard]] FrameShadow frameShadow(const QList<ShadowLayer> &layers, const QColor &rim, int radius);
} // namespace Orla
