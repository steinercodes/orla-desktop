#include "rounded_region.h"

#include <algorithm>
#include <cmath>

namespace orla::proof {

QRegion roundedRegion(const QList<QRect> &shapes, int radius, double scale)
{
    // Distance from the outer corner of a logical pixel to the center of its outermost device pixel.
    const double sample = 0.5 / std::max(scale, 1.0);
    QRegion region;
    for (const QRect &shape : shapes) {
        if (shape.isEmpty()) {
            continue;
        }
        const int corner = std::clamp(radius, 0, std::min(shape.width(), shape.height()) / 2);
        region += shape.adjusted(0, corner, 0, -corner);
        for (int row = 0; row < corner; ++row) {
            const double fromCenter = corner - (row + sample);
            const double halfChord = std::sqrt(corner * corner - fromCenter * fromCenter);
            const int inset = static_cast<int>(std::ceil(corner - halfChord - sample));
            const int width = shape.width() - 2 * inset;
            region += QRect(shape.x() + inset, shape.y() + row, width, 1);
            region += QRect(shape.x() + inset, shape.bottom() - row, width, 1);
        }
    }
    return region;
}

} // namespace orla::proof
