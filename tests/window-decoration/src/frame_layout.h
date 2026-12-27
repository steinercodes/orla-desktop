#pragma once

#include <QMarginsF>
#include <QRectF>
#include <QSizeF>

namespace orla::proof {

// Values from .win, .wh, .caps and .sheet in design/orla-kit.css, in logical pixels.
constexpr qreal titleHeight = 42;
constexpr qreal frameWidth = 6;
constexpr qreal windowRadius = 16;
constexpr qreal sheetRadius = 11; // --sr, radius of the client area.
constexpr qreal capsuleRadius = 11;
constexpr qreal buttonRadius = 9;

// Positions inside a decorated window whose outer size is given.
struct FrameLayout {
    QMarginsF borders;
    QRectF titleBar;
    QRectF icon;
    QRectF caption;
    QRectF capsule;
    QRectF minimize;
    QRectF maximize;
    QRectF close;
};

[[nodiscard]] FrameLayout frameLayout(QSizeF outerSize);

// Lines are 1 px in the prototype. As in a browser, they fill whole device pixels at every scale.
struct FrameEdges {
    QRectF frame;
    QRectF content;
    qreal line;
};

// Logical positions that lie on device pixels, where KWin draws the frame and the client.
[[nodiscard]] FrameEdges frameEdges(QSizeF outerSize, qreal scale);

} // namespace orla::proof
