#include "frame_button.h"

#include "frame_decoration.h"

#include <KDecoration3/DecoratedWindow>

#include <QMouseEvent>
#include <QPainter>

#include <chrono>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;
using KDecoration3::DecorationButtonType;

namespace Orla
{
namespace
{
constexpr auto restTime = 420ms; // hub() of design/Main.dc.html.
constexpr int quickDuration = 160;

DecorationButtonType typeOf(CaptionAction action)
{
    switch (action) {
    case CaptionAction::Minimize:
        return DecorationButtonType::Minimize;
    case CaptionAction::Maximize:
        return DecorationButtonType::Maximize;
    case CaptionAction::Close:
        break;
    }
    return DecorationButtonType::Close;
}

QColor mixed(const QColor &from, const QColor &to, qreal amount)
{
    const auto part = [amount](float a, float b) { return a + (b - a) * static_cast<float>(amount); };
    return QColor::fromRgbF(part(from.redF(), to.redF()), part(from.greenF(), to.greenF()),
                            part(from.blueF(), to.blueF()), part(from.alphaF(), to.alphaF()));
}
} // namespace

FrameButton::FrameButton(CaptionAction action, FrameDecoration *decoration)
    : DecorationButton(typeOf(action), decoration, decoration), m_owner(*decoration), m_action(action)
{
    // The library only hands over the presses of these.
    setAcceptedButtons(action == CaptionAction::Maximize ? Qt::LeftButton | Qt::RightButton : Qt::LeftButton);
    connect(this, &DecorationButton::hoveredChanged, this, &FrameButton::updateHighlight);
    connect(this, &DecorationButton::pressedChanged, this, &FrameButton::updateHighlight);
    connect(&m_highlight, &QVariantAnimation::valueChanged, this, [this] { update(m_drawn); });
    if (action != CaptionAction::Maximize) {
        return;
    }
    m_rest.setSingleShot(true);
    m_rest.setInterval(restTime);
    connect(&m_rest, &QTimer::timeout, this, [this] { Q_EMIT layoutsRequested(false); });
    connect(this, &DecorationButton::hoveredChanged, this, [this](bool hovered) {
        if (hovered) {
            m_rest.start();
        } else {
            m_rest.stop();
            Q_EMIT layoutsLeft();
        }
    });
    connect(this, &DecorationButton::clicked, this, [this] {
        m_rest.stop();
        Q_EMIT layoutsLeft();
    });
}

void FrameButton::place(const CaptionPlace &place)
{
    m_drawn = place.drawn;
    setGeometry(place.area);
}

void FrameButton::updateHighlight()
{
    m_highlight.go(isHovered() || isPressed(), m_owner.duration(quickDuration));
}

void FrameButton::mousePressEvent(QMouseEvent *event)
{
    if (m_action == CaptionAction::Maximize && event->button() == Qt::RightButton) {
        m_rest.stop();
        event->accept();
        Q_EMIT layoutsRequested(true);
        return;
    }
    DecorationButton::mousePressEvent(event);
}

// On the 24 x 24 grid of qml/Orla/IconPaths.qml: minus, max, restore and x.
QPainterPath FrameButton::symbol() const
{
    QPainterPath path;
    if (m_action == CaptionAction::Minimize) {
        path.moveTo(6, 12);
        path.lineTo(18, 12);
    } else if (m_action == CaptionAction::Close) {
        path.moveTo(6.5, 6.5);
        path.lineTo(17.5, 17.5);
        path.moveTo(17.5, 6.5);
        path.lineTo(6.5, 17.5);
    } else if (decoration()->window()->isMaximized()) {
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

void FrameButton::paint(QPainter *painter, const QRectF &repaintArea)
{
    if (!isVisible() || !geometry().intersects(repaintArea)) {
        return;
    }
    const FrameColors &colors = m_owner.colors();
    const bool closes = m_action == CaptionAction::Close;
    const bool disc = m_owner.arrangement().buttonStyle == "discs"_L1;
    const qreal lit = m_highlight.level();
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    QColor ink = mixed(colors.ink2, closes ? colors.dangerInk : colors.ink, lit);
    if (!disc && lit > 0) {
        QColor background = closes ? colors.danger : colors.fill2;
        background.setAlphaF(background.alphaF() * static_cast<float>(lit));
        painter->setPen(Qt::NoPen);
        painter->setBrush(background);
        painter->drawPath(m_owner.buttonOutline(m_drawn));
    } else if (disc && closes) {
        ink = colors.accentInk;
        painter->setPen(Qt::NoPen);
        painter->setBrush(colors.accent);
        painter->drawEllipse(m_drawn);
    } else if (disc) {
        painter->setPen(QPen(colors.ink3, 2));
        painter->drawEllipse(m_drawn.adjusted(1, 1, -1, -1));
    }

    // 15 px and lines of 1.8 for the grid of 24, or 11 px and 3 in the discs, which only show them under the pointer.
    painter->setOpacity(disc ? m_owner.symbolOpacity() : 1);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(ink, disc ? 3 : 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    // The half pixel puts the thin strokes of the capsule on whole pixels, as in the approved captures.
    painter->translate(m_drawn.center() + (disc ? QPointF() : QPointF(.5, .5)));
    const qreal scale = (disc ? 11. : 15.) / 24;
    painter->scale(scale, scale);
    painter->translate(-12, -12);
    painter->drawPath(symbol());
    painter->restore();
}
} // namespace Orla
