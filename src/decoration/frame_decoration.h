#pragma once

#include "fade.h"
#include "frame_colors.h"
#include "frame_layout.h"
#include "frame_preferences.h"

#include <KDecoration3/Decoration>

#include <QPainterPath>
#include <QUuid>
#include <QVariantList>

namespace Orla
{
class FrameButton;

// The frame of windows that do not draw their own: .win of design/orla-kit.css. It runs inside of KWin.
class FrameDecoration : public KDecoration3::Decoration
{
    Q_OBJECT
    // For the effect of src/corners, without which the content has square corners and only the title is blurred.
    Q_PROPERTY(qreal contentRadius READ contentRadius NOTIFY contentRadiusChanged)
    Q_PROPERTY(bool blursAll READ blursAll WRITE setBlursAll)
    // From that effect too, because KWin does not tell a frame of which window it is. The shell needs it for its menus.
    Q_PROPERTY(QUuid windowId MEMBER m_windowId)

public:
    explicit FrameDecoration(QObject *parent = nullptr, const QVariantList &args = {});

    void paint(QPainter *painter, const QRectF &repaintArea) override;

    [[nodiscard]] const FrameColors &colors() const
    {
        return m_colors;
    }
    [[nodiscard]] const Arrangement &arrangement() const
    {
        return m_preferences->arrangement();
    }
    [[nodiscard]] int duration(int milliseconds) const;
    // The symbols of the discs show while the pointer is over any of them.
    [[nodiscard]] qreal symbolOpacity() const
    {
        return m_symbols.level();
    }
    // A flat button at the corner of the window is as round as the window there.
    [[nodiscard]] QPainterPath buttonOutline(const QRectF &button) const;

    // The applications of Orla draw to the edge themselves, with the glass of the frame, so nothing separates the two.
    // Only a matter of drawing: any program can take such a name, and gets nothing else for it.
    [[nodiscard]] bool isSeamless() const;
    [[nodiscard]] qreal contentRadius() const;
    [[nodiscard]] bool blursAll() const
    {
        return m_blursAll;
    }
    void setBlursAll(bool all);

public Q_SLOTS:
    bool init() override;

Q_SIGNALS:
    void contentRadiusChanged();

protected:
    void mousePressEvent(QMouseEvent *event) override;

private:
    void updateAll();
    void updateColors();
    void updateLayout();
    void updateBlur();
    void updateRadius();
    void updateSymbols();
    void paintCaption(QPainter *painter) const;
    void askForLayouts(bool keyboard);
    void askForMenu(const QPointF &position);

    std::shared_ptr<FramePreferences> m_preferences;
    FrameColors m_colors;
    FrameLayout m_layout;
    QList<std::pair<CaptionAction, FrameButton *>> m_buttons;
    Fade m_symbols;
    QUuid m_windowId;
    qreal m_radius = 0;
    bool m_blursAll = false;
    bool m_askedForLayouts = false;
};
} // namespace Orla
