#pragma once

#include <QRectF>
#include <QVector4D>

namespace orla::proof {

// Client area inside the image that KWin takes of a window: left, bottom, right and top, in device pixels.
// The image covers the frame and its shadow, and starts at the bottom left.
[[nodiscard]] QVector4D clientAreaInImage(const QRectF &image, const QPointF &windowPosition,
                                          const QRectF &clientArea, qreal scale);

// Device pixels of the line that the frame draws around the client, as in frameEdges() of the decoration.
[[nodiscard]] float lineWidth(qreal scale);

} // namespace orla::proof
