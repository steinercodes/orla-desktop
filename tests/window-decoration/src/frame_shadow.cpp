#include "frame_shadow.h"

#include "frame_layout.h"

#include <QColor>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace orla::proof {

namespace {

struct Layer {
    int offset;
    int blur; // CSS blur radius; the standard deviation is half of it.
    qreal alpha;
};

constexpr QColor shadowColor{10, 40, 48};
constexpr QColor rimColor{16, 45, 52, 26};

double normalCdf(double value)
{
    return 0.5 * std::erfc(-value / std::numbers::sqrt2);
}

// Coverage of a blurred rounded rectangle: exact along each row, then summed over the rows.
QImage blurredLayer(QSize canvas, QRect shape, const Layer &layer)
{
    const double sigma = layer.blur / 2.0;
    const QRect moved = shape.translated(0, layer.offset);
    const auto width = static_cast<std::size_t>(canvas.width());

    std::vector<double> rows(width * static_cast<std::size_t>(moved.height()));
    for (int row = 0; row < moved.height(); ++row) {
        const double toCorner = windowRadius - std::min(row + 0.5, moved.height() - row - 0.5);
        const double inset = toCorner <= 0 ? 0 : windowRadius - std::sqrt(windowRadius * windowRadius - toCorner * toCorner);
        for (int x = 0; x < canvas.width(); ++x) {
            const double left = (x + 0.5 - moved.left() - inset) / sigma;
            const double right = (x + 0.5 - moved.left() - moved.width() + inset) / sigma;
            rows[static_cast<std::size_t>(row) * width + static_cast<std::size_t>(x)] = normalCdf(left) - normalCdf(right);
        }
    }

    QImage image(canvas, QImage::Format_ARGB32_Premultiplied);
    std::vector<double> weights(static_cast<std::size_t>(moved.height()));
    const std::size_t half = (width + 1) / 2;
    for (int y = 0; y < canvas.height(); ++y) {
        for (int row = 0; row < moved.height(); ++row) {
            const double top = (moved.top() + row - y - 0.5) / sigma;
            weights[static_cast<std::size_t>(row)] = normalCdf(top + 1 / sigma) - normalCdf(top);
        }
        auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (std::size_t x = 0; x < half; ++x) {
            double coverage = 0;
            for (std::size_t row = 0; row < weights.size(); ++row) {
                coverage += weights[row] * rows[row * width + x];
            }
            QColor color = shadowColor;
            color.setAlphaF(static_cast<float>(std::clamp(coverage * layer.alpha, 0.0, 1.0)));
            line[x] = line[width - 1 - x] = qPremultiply(color.rgba());
        }
    }
    return image;
}

} // namespace

FrameShadow frameShadow(bool active)
{
    const Layer near = active ? Layer{4, 12, .12} : Layer{2, 6, .1};
    const Layer far = active ? Layer{28, 80, .32} : Layer{14, 40, .18};

    // Three standard deviations, where the shadow is no longer visible. The straight part of the
    // image must start where the corners stop mattering.
    const int reach = far.blur * 3 / 2;
    const QMargins padding(reach, reach - far.offset, reach, reach + far.offset);
    const int corner = reach + far.offset + static_cast<int>(windowRadius);
    const QRect shape(padding.left(), padding.top(), 2 * corner + 1, 2 * corner + 1);
    const QSize canvas = shape.marginsAdded(padding).size();

    FrameShadow shadow;
    shadow.padding = padding;
    shadow.stretchable = QRectF(shape.center(), QSizeF(1, 1));
    shadow.image = blurredLayer(canvas, shape, far);

    QPainter painter(&shadow.image);
    painter.drawImage(0, 0, blurredLayer(canvas, shape, near));
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    QPainterPath rim;
    rim.addRoundedRect(QRectF(shape).adjusted(-1, -1, 1, 1), windowRadius + 1, windowRadius + 1);
    painter.fillPath(rim, rimColor);
    painter.setCompositionMode(QPainter::CompositionMode_DestinationOut);
    QPainterPath window;
    window.addRoundedRect(shape, windowRadius, windowRadius);
    painter.fillPath(window, Qt::black);
    return shadow;
}

} // namespace orla::proof
