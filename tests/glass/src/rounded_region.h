#pragma once

#include <QList>
#include <QRect>
#include <QRegion>

namespace orla::proof {

// Pixels inside the rounded rectangles. Blur regions have no antialiasing and count in logical pixels, so
// one is only covered when the centers of all its device pixels are inside. Larger scales would show blur
// outside the drawn curve otherwise.
[[nodiscard]] QRegion roundedRegion(const QList<QRect> &shapes, int radius, double scale = 1);

} // namespace orla::proof
