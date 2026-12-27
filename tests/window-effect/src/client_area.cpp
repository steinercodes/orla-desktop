#include "client_area.h"

#include <algorithm>
#include <cmath>

namespace orla::proof {

QVector4D clientAreaInImage(const QRectF &image, const QPointF &windowPosition, const QRectF &clientArea, qreal scale)
{
    const auto pixels = [scale](qreal length) { return static_cast<float>(std::round(length * scale)); };
    // KWin rounds the window first, and then the client inside it.
    const float left = pixels(windowPosition.x()) - pixels(image.left()) + pixels(clientArea.left());
    const float top = pixels(windowPosition.y()) - pixels(image.top()) + pixels(clientArea.top());
    const float height = pixels(image.height());
    return {left, height - top - pixels(clientArea.height()), left + pixels(clientArea.width()), height - top};
}

float lineWidth(qreal scale)
{
    return static_cast<float>(std::max(1.0, std::floor(scale)));
}

} // namespace orla::proof
