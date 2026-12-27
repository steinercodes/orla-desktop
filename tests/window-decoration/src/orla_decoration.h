#pragma once

#include "frame_style.h"

#include <KDecoration3/Decoration>

#include <QVariantList>

namespace orla::proof {

class CaptionButton;

// Orla window frame, "Ilhas" style. Runs inside the KWin process.
class OrlaDecoration : public KDecoration3::Decoration
{
    Q_OBJECT
    // Agreed with the corners effect of spec 0007, which is optional.
    Q_PROPERTY(qreal contentRadius READ contentRadius CONSTANT)
    Q_PROPERTY(bool contentRounded READ isContentRounded WRITE setContentRounded)

public:
    explicit OrlaDecoration(QObject *parent = nullptr, const QVariantList &args = {});

    void paint(QPainter *painter, const QRectF &repaintArea) override;

    [[nodiscard]] FrameStyle currentStyle() const;
    [[nodiscard]] qreal contentRadius() const;
    [[nodiscard]] bool isContentRounded() const;
    void setContentRounded(bool rounded);

public Q_SLOTS:
    bool init() override;

private:
    void readSettings();
    void updateLayout();
    void updateBlur();
    void updateRadius();
    void updateShadow();
    void paintCaption(QPainter *painter, const QRectF &area) const;

    CaptionButton *m_minimize = nullptr;
    CaptionButton *m_maximize = nullptr;
    CaptionButton *m_close = nullptr;
    qreal m_glass = 0;
    qreal m_radius = 0;
    bool m_contentRounded = false;
};

} // namespace orla::proof
