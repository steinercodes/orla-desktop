#pragma once

#include <QImage>
#include <QMarginsF>
#include <QRectF>

namespace orla::proof {

// Nine-patch image: the window covers everything but the padding, and the middle can be stretched.
struct FrameShadow {
    QImage image;
    QRectF stretchable;
    QMarginsF padding;
};

// --rim with --sh3 (active) or --sh2 (inactive), light theme. Transparent under the window, as in CSS.
[[nodiscard]] FrameShadow frameShadow(bool active);

} // namespace orla::proof
