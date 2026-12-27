#include "frame_shadow.h"

#include <QColor>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>
#include <vector>

namespace Orla
{
namespace
{
double normalCdf(double value)
{
    return 0.5 * std::erfc(-value / std::numbers::sqrt2);
}

// Coverage of a blurred rounded rectangle: exact along each row, then summed over the rows. Only those of the corners
// differ, so the ones between them are summed at once, which makes this ten times faster.
QImage blurredLayer(QSize canvas, QRect shape, int radius, const ShadowLayer &layer)
{
    const double sigma = layer.blur / 2.0;
    const QRect moved = shape.translated(0, layer.offset);
    const auto width = static_cast<std::size_t>(canvas.width());
    const std::size_t half = (width + 1) / 2;

    struct Rows {
        int top;
        int height;
        std::vector<double> coverage;
    };
    std::vector<Rows> all;
    const auto add = [&](int top, int height, double inset) {
        Rows rows{top, height, std::vector<double>(half)};
        for (std::size_t x = 0; x < half; ++x) {
            const double middle = static_cast<double>(x) + 0.5 - moved.left();
            rows.coverage[x] =
                normalCdf((middle - inset) / sigma) - normalCdf((middle - moved.width() + inset) / sigma);
        }
        all.push_back(std::move(rows));
    };
    for (int row = 0; row < radius; ++row) {
        const double toCorner = radius - row - 0.5;
        const double inset = radius - std::sqrt(radius * radius - toCorner * toCorner);
        add(moved.top() + row, 1, inset);
        add(moved.top() + moved.height() - row - 1, 1, inset);
    }
    add(moved.top() + radius, moved.height() - 2 * radius, 0);

    QImage image(canvas, QImage::Format_ARGB32_Premultiplied);
    std::vector<double> line(half);
    for (int y = 0; y < canvas.height(); ++y) {
        std::ranges::fill(line, 0);
        for (const Rows &rows : all) {
            const double top = (rows.top - y - 0.5) / sigma;
            const double weight = normalCdf(top + rows.height / sigma) - normalCdf(top);
            for (std::size_t x = 0; x < half; ++x) {
                line[x] += weight * rows.coverage[x];
            }
        }
        auto *pixels = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (std::size_t x = 0; x < half; ++x) {
            QColor color = layer.color;
            color.setAlphaF(static_cast<float>(std::clamp(line[x] * color.alphaF(), 0.0, 1.0)));
            pixels[x] = pixels[width - 1 - x] = qPremultiply(color.rgba());
        }
    }
    return image;
}

} // namespace

QList<ShadowLayer> shadowLayers(bool dark, bool active)
{
    const auto shade = [dark](float light, float inDark) {
        QColor color = dark ? QColor(Qt::black) : QColor(10, 40, 48);
        color.setAlphaF(dark ? inDark : light);
        return color;
    };
    if (active) {
        return {{4, 12, shade(.12F, .4F)}, {28, 80, shade(.32F, .62F)}};
    }
    return {{2, 6, shade(.1F, .35F)}, {14, 40, shade(.18F, .45F)}};
}

FrameShadow frameShadow(const QList<ShadowLayer> &layers, const QColor &rim, int radius)
{
    const ShadowLayer &near = layers.first();
    const ShadowLayer &far = layers.last();

    // Three standard deviations, where the shadow is no longer visible. The straight part of the image must start where
    // the corners stop mattering.
    const int reach = far.blur * 3 / 2;
    const QMargins padding(reach, reach - far.offset, reach, reach + far.offset);
    const int corner = reach + far.offset + radius;
    const QRect shape(padding.left(), padding.top(), 2 * corner + 1, 2 * corner + 1);
    const QSize canvas = shape.marginsAdded(padding).size();

    FrameShadow shadow;
    shadow.padding = padding;
    shadow.stretchable = QRectF(shape.center(), QSizeF(1, 1));
    shadow.image = blurredLayer(canvas, shape, radius, far);

    QPainter painter(&shadow.image);
    painter.drawImage(0, 0, blurredLayer(canvas, shape, radius, near));
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    QPainterPath line;
    line.addRoundedRect(QRectF(shape).adjusted(-1, -1, 1, 1), radius + 1, radius + 1);
    painter.fillPath(line, rim);
    painter.setCompositionMode(QPainter::CompositionMode_DestinationOut);
    QPainterPath window;
    window.addRoundedRect(shape, radius, radius);
    painter.fillPath(window, Qt::black);
    return shadow;
}
} // namespace Orla
