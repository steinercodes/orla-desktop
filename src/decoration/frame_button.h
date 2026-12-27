#pragma once

#include "fade.h"
#include "frame_layout.h"

#include <KDecoration3/DecorationButton>

#include <QPainterPath>
#include <QTimer>

namespace Orla
{
class FrameDecoration;

class FrameButton : public KDecoration3::DecorationButton
{
    Q_OBJECT

public:
    FrameButton(CaptionAction action, FrameDecoration *decoration);

    void place(const CaptionPlace &place);
    void paint(QPainter *painter, const QRectF &repaintArea) override;

Q_SIGNALS:
    // The pointer rests on it, or it was pressed with the right button.
    void layoutsRequested(bool pressed);
    void layoutsLeft();

protected:
    void mousePressEvent(QMouseEvent *event) override;

private:
    void updateHighlight();
    [[nodiscard]] QPainterPath symbol() const;

    const FrameDecoration &m_owner;
    const CaptionAction m_action;
    QRectF m_drawn;
    Fade m_highlight;
    QTimer m_rest;
};
} // namespace Orla
