#pragma once

#include <QList>
#include <QMargins>
#include <QPointF>
#include <QRect>
#include <QSize>

namespace Orla
{
// The overview on one monitor, in its own coordinates: ovGeo() of design/Main.dc.html.
struct OverviewMeasures {
    QRect room{}; // Between the bar and the dock.
    QSize miniature{};
    int top = 0; // Under the strip of the virtual desktops, where the windows begin.

    bool operator==(const OverviewMeasures &) const = default;
};
[[nodiscard]] OverviewMeasures overviewMeasures(const QMargins &insets, QSize screen);

struct SmallWindow {
    QPointF center{};
    double scale = 1;
};
// All windows with the same scale, in even rows, in this order: cells() of design/Main.dc.html.
[[nodiscard]] QList<SmallWindow> smallWindows(const OverviewMeasures &measures, const QList<QSize> &windows);
} // namespace Orla
