#include "frame_layout.h"

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
// .wh: padding 0 7px 0 13px, gap 9px. The icon is in the markup of design/Main.dc.html.
constexpr qreal longPadding = 13;
constexpr qreal shortPadding = 7;
constexpr qreal itemGap = 9;
constexpr qreal iconSize = 21;

struct Buttons {
    QSizeF size;
    qreal gap;
    qreal padding;         // Before the first and after the last.
    qreal verticalPadding; // Of the capsule.
    qreal radius;
    QMarginsF reach; // Of the pointer, around the drawing.
    qreal margin;    // Between the capsule and the side of the window.
};

const Buttons &buttonsOf(const QString &style)
{
    static const Buttons capsule{{30, 24}, 2, 2, 2, 9, {}, shortPadding};
    static const Buttons flat{{44, titleHeight}, 0, 0, 0, 0, {}, 0};
    static const Buttons discs{{16, 16}, 9, 6, 0, 8, {4, 9, 4, 9}, shortPadding};
    return style == "flat"_L1 ? flat : style == "discs"_L1 ? discs : capsule;
}
} // namespace

FrameLayout frameLayout(QSizeF outerSize, const Arrangement &arrangement, const QList<CaptionAction> &actions)
{
    const Buttons &buttons = buttonsOf(arrangement.buttonStyle);
    const bool onTheLeft = arrangement.buttonSide == "left"_L1;
    const auto count = static_cast<qreal>(actions.size());
    const QSizeF capsuleSize =
        actions.isEmpty() ? QSizeF(0, 0)
                          : QSizeF(count * buttons.size.width() + (count - 1) * buttons.gap + 2 * buttons.padding,
                                   buttons.size.height() + 2 * buttons.verticalPadding);
    FrameLayout layout;
    layout.capsule = {{onTheLeft ? buttons.margin : outerSize.width() - buttons.margin - capsuleSize.width(),
                       (titleHeight - capsuleSize.height()) / 2},
                      capsuleSize};

    qreal left = onTheLeft ? layout.capsule.right() + itemGap : longPadding;
    const qreal right = onTheLeft ? outerSize.width() - longPadding : layout.capsule.left() - itemGap;
    if (arrangement.titleAlignment != "center"_L1 && left + iconSize <= right) {
        layout.icon = {left, (titleHeight - iconSize) / 2, iconSize, iconSize};
        left = layout.icon.right() + itemGap;
    }
    layout.caption = {left, 0, std::max(0.0, right - left), titleHeight};

    QList<CaptionAction> order = actions;
    if (onTheLeft && order.removeOne(CaptionAction::Close)) {
        order.prepend(CaptionAction::Close);
    }
    QRectF drawn(layout.capsule.topLeft() + QPointF(buttons.padding, buttons.verticalPadding), buttons.size);
    for (const CaptionAction action : std::as_const(order)) {
        layout.buttons.append({action, drawn.marginsAdded(buttons.reach), drawn});
        drawn.translate(buttons.size.width() + buttons.gap, 0);
    }
    return layout;
}

qreal buttonRadius(const Arrangement &arrangement)
{
    return buttonsOf(arrangement.buttonStyle).radius;
}

qreal snapped(qreal length, qreal scale)
{
    return std::round(length * scale) / scale;
}

FrameEdges frameEdges(QSizeF outerSize, qreal scale)
{
    const auto whole = [scale](qreal length) { return snapped(length, scale); };
    // KWin rounds the position of the client and its size one after the other.
    return {.frame = {0, 0, whole(outerSize.width()), whole(outerSize.height())},
            .content = {whole(frameWidth), whole(titleHeight), whole(outerSize.width() - 2 * frameWidth),
                        whole(outerSize.height() - titleHeight - frameWidth)},
            .line = std::max(1.0, std::floor(scale)) / scale};
}
} // namespace Orla
