#include "caption_button.h"

#include "frame_layout.h"
#include "orla_decoration.h"

#include <KDecoration3/DecoratedWindow>

#include <QPainter>
#include <QPainterPath>

using KDecoration3::DecorationButtonType;

namespace orla::proof {

namespace {

// Symbols on the 24 x 24 grid of qml/Orla/IconPaths.qml: minus, max, restore and x.
QPainterPath symbolPath(DecorationButtonType type, bool maximized)
{
    QPainterPath path;
    if (type == DecorationButtonType::Minimize) {
        path.moveTo(6, 12);
        path.lineTo(18, 12);
    } else if (type == DecorationButtonType::Close) {
        path.moveTo(6.5, 6.5);
        path.lineTo(17.5, 17.5);
        path.moveTo(17.5, 6.5);
        path.lineTo(6.5, 17.5);
    } else if (maximized) {
        path.moveTo(9.5, 6.5);
        path.lineTo(15.5, 6.5);
        path.arcTo(QRectF(13.5, 6.5, 4, 4), 90, -90);
        path.lineTo(17.5, 14.5);
        path.addRoundedRect(QRectF(6.5, 9.5, 8, 8), 1, 1);
    } else {
        path.addRoundedRect(QRectF(6, 6, 12, 12), 2.5, 2.5);
    }
    return path;
}

} // namespace

CaptionButton::CaptionButton(DecorationButtonType type, OrlaDecoration *decoration)
    : DecorationButton(type, decoration, decoration)
    , m_owner(*decoration)
{
}

void CaptionButton::paint(QPainter *painter, const QRectF &repaintArea)
{
    if (!isVisible() || !geometry().intersects(repaintArea)) {
        return;
    }
    const FrameStyle style = m_owner.currentStyle();
    const bool highlighted = isEnabled() && (isHovered() || isPressed());
    const bool danger = highlighted && type() == DecorationButtonType::Close;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    if (highlighted) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(danger ? style.danger : style.buttonHovered);
        painter->drawRoundedRect(geometry(), buttonRadius, buttonRadius);
    }

    // svg.s in design/orla-kit.css: 15 px for a 24 unit grid, stroke width 1.8 units.
    constexpr qreal symbolScale = 15.0 / 24.0;
    QColor color = danger ? style.symbolOnDanger : highlighted ? style.symbolHovered : style.symbol;
    if (!isEnabled()) {
        color.setAlphaF(color.alphaF() * .4F);
    }
    // The half pixel puts the thin strokes on whole pixels, as in the approved captures.
    painter->translate(geometry().center() + QPointF(.5, .5));
    painter->scale(symbolScale, symbolScale);
    painter->translate(-12, -12);
    painter->setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(symbolPath(type(), decoration()->window()->isMaximized()));
    painter->restore();
}

} // namespace orla::proof
