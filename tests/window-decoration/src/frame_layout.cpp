#include "frame_layout.h"

#include <algorithm>
#include <cmath>

namespace orla::proof {

namespace {

// .wh: padding 0 7px 0 13px, gap 9px, icon 21px. .caps: padding and gap 2px, buttons 30 x 24.
constexpr qreal leftPadding = 13;
constexpr qreal rightPadding = 7;
constexpr qreal itemGap = 9;
constexpr qreal iconSize = 21;
constexpr qreal capsulePadding = 2;
constexpr QSizeF buttonSize{30, 24};
constexpr QSizeF capsuleSize{3 * buttonSize.width() + 4 * capsulePadding, buttonSize.height() + 2 * capsulePadding};

} // namespace

FrameLayout frameLayout(QSizeF outerSize)
{
    FrameLayout layout;
    layout.borders = {frameWidth, titleHeight, frameWidth, frameWidth};
    layout.titleBar = {0, 0, outerSize.width(), titleHeight};
    layout.icon = {leftPadding, (titleHeight - iconSize) / 2, iconSize, iconSize};
    layout.capsule = {{outerSize.width() - rightPadding - capsuleSize.width(),
                       (titleHeight - capsuleSize.height()) / 2}, capsuleSize};

    const qreal captionLeft = layout.icon.right() + itemGap;
    layout.caption = {captionLeft, 0, std::max(0.0, layout.capsule.left() - itemGap - captionLeft), titleHeight};

    const QPointF first = layout.capsule.topLeft() + QPointF(capsulePadding, capsulePadding);
    const qreal step = buttonSize.width() + capsulePadding;
    layout.minimize = {first, buttonSize};
    layout.maximize = layout.minimize.translated(step, 0);
    layout.close = layout.maximize.translated(step, 0);
    return layout;
}

FrameEdges frameEdges(QSizeF outerSize, qreal scale)
{
    const auto snapped = [scale](qreal length) { return std::round(length * scale) / scale; };
    // KWin rounds the position of the client and its size one after the other.
    return {.frame = {0, 0, snapped(outerSize.width()), snapped(outerSize.height())},
            .content = {snapped(frameWidth), snapped(titleHeight), snapped(outerSize.width() - 2 * frameWidth),
                        snapped(outerSize.height() - titleHeight - frameWidth)},
            .line = std::max(1.0, std::floor(scale)) / scale};
}

} // namespace orla::proof
