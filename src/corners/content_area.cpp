#include "content_area.h"

#include <algorithm>
#include <cmath>

namespace Orla
{
QVector4D contentInImage(const QRectF &image, const QPointF &windowPosition, const QRectF &content, qreal scale)
{
    const auto pixels = [scale](qreal length) { return static_cast<float>(std::round(length * scale)); };
    // KWin rounds the window first, and then the client inside of it.
    const float left = pixels(windowPosition.x()) - pixels(image.left()) + pixels(content.left());
    const float top = pixels(windowPosition.y()) - pixels(image.top()) + pixels(content.top());
    const float height = pixels(image.height());
    return {left, height - top - pixels(content.height()), left + pixels(content.width()), height - top};
}

float lineWidth(qreal scale)
{
    return static_cast<float>(std::max(1.0, std::floor(scale)));
}
} // namespace Orla
