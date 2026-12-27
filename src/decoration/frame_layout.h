#pragma once

#include "desktop.h"

#include <QMarginsF>
#include <QRectF>
#include <QSizeF>

#include <cstdint>

// Where the parts of a window frame are, from .win, .wh, .caps and .sheet in design/orla-kit.css. In logical pixels.
namespace Orla
{
constexpr qreal titleHeight = 42;
constexpr qreal frameWidth = 6;   // Beside and below the content.
constexpr qreal contentLine = 1;  // Around the content.
constexpr qreal contentInset = 5; // How much less the content is rounded than the window: --sr.
constexpr qreal capsuleRadius = 11;
constexpr qreal squeezedGap = 3; // With a smaller one, a maximized window has square corners.

enum class CaptionAction : std::uint8_t { Minimize, Maximize, Close };

struct CaptionPlace {
    CaptionAction action;
    QRectF area; // Where the pointer works, which is larger than a small drawing.
    QRectF drawn;
};

struct FrameLayout {
    QRectF icon; // Empty when there is none.
    QRectF caption;
    QRectF capsule; // Around the buttons, even when it is not drawn.
    QList<CaptionPlace> buttons;
};

// The buttons in the order of the design for windows on the right, with the ones that this window has.
[[nodiscard]] FrameLayout frameLayout(QSizeF outerSize, const Arrangement &arrangement,
                                      const QList<CaptionAction> &actions);

[[nodiscard]] constexpr QMarginsF frameBorders()
{
    return {frameWidth, titleHeight, frameWidth, frameWidth};
}
// Around an application of Orla, which draws the line of its content itself.
[[nodiscard]] constexpr QMarginsF seamlessBorders()
{
    return frameBorders() - contentLine;
}

// Of the button itself, not of the capsule around all of them.
[[nodiscard]] qreal buttonRadius(const Arrangement &arrangement);

// Lines are 1 px in the prototype. As in a browser, they fill whole device pixels at every scale.
struct FrameEdges {
    QRectF frame;
    QRectF content;
    qreal line;
};

// The nearest logical position that lies on a device pixel.
[[nodiscard]] qreal snapped(qreal length, qreal scale);

// Where KWin draws the frame and the client.
[[nodiscard]] FrameEdges frameEdges(QSizeF outerSize, qreal scale);
} // namespace Orla
