#pragma once

#include "desktop.h"

#include <QMargins>
#include <QRect>
#include <QSize>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// The measures of the shell on one screen, in logical pixels: O.L() of design/orla-janelas.js.
struct ScreenLayout {
    Q_GADGET
    QML_VALUE_TYPE(screenLayout)
    Q_PROPERTY(bool joined MEMBER joined)
    Q_PROPERTY(QString barPosition MEMBER barPosition)
    Q_PROPERTY(QString barStyle MEMBER barStyle)
    Q_PROPERTY(int barHeight MEMBER barHeight)
    Q_PROPERTY(bool vertical MEMBER vertical)
    Q_PROPERTY(QString dockPosition MEMBER dockPosition)
    Q_PROPERTY(QString dockStyle MEMBER dockStyle)
    Q_PROPERTY(QString dockAlignment MEMBER dockAlignment)
    Q_PROPERTY(bool dockLabels MEMBER dockLabels)
    Q_PROPERTY(bool dockHides MEMBER dockHides)
    Q_PROPERTY(int iconSize MEMBER iconSize)
    Q_PROPERTY(int dockThickness MEMBER dockThickness)
    Q_PROPERTY(int insetTop READ insetTop)
    Q_PROPERTY(int insetBottom READ insetBottom)
    Q_PROPERTY(int insetLeft READ insetLeft)
    Q_PROPERTY(int insetRight READ insetRight)
    Q_PROPERTY(int gap MEMBER gap)
    Q_PROPERTY(QRect workArea MEMBER workArea)

public:
    bool joined = false; // There is no bar: what it shows goes to the dock.
    QString barPosition{};
    QString barStyle{};
    int barHeight = 0;
    bool vertical = false; // The dock.
    QString dockPosition{};
    QString dockStyle{};
    QString dockAlignment{};
    bool dockLabels = false;
    bool dockHides = false;
    int iconSize = 0;
    int dockThickness = 0;
    int gap = 0;
    // What the bar and the dock take from each edge, without the gap around windows.
    QMargins insets{};
    // The same with a dock that hides, for what shows it.
    QMargins insetsWithDock{};
    // Where a maximized window goes.
    QRect workArea{};

    bool operator==(const ScreenLayout &) const = default;

    [[nodiscard]] int insetTop() const
    {
        return insets.top();
    }
    [[nodiscard]] int insetBottom() const
    {
        return insets.bottom();
    }
    [[nodiscard]] int insetLeft() const
    {
        return insets.left();
    }
    [[nodiscard]] int insetRight() const
    {
        return insets.right();
    }
};

// "applications" is how many the dock shows, pinned or open. Only the primary screen has a dock.
[[nodiscard]] ScreenLayout screenLayout(const Arrangement &arrangement, QSize screen, int applications,
                                        bool hasDock = true);
} // namespace Orla
