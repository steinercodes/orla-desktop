#include "overview_layout.h"

#include <algorithm>
#include <cmath>
#include <ranges>

namespace Orla
{
namespace
{
constexpr double gap = 34;
constexpr double titleRoom = 44; // Under each row.
constexpr double sideRoom = 24;
constexpr double toolsRoom = 66;
constexpr double largestScale = 0.78;
constexpr double smallestScale = 0.05;
constexpr qsizetype mostRows = 4;

struct Rows {
    QList<QList<QSize>> windows{};
    double scale = 0;
};

double totalWidth(const QList<QSize> &row)
{
    return std::ranges::fold_left(row, 0.0, [](double sum, QSize size) { return sum + size.width(); });
}

double height(const QList<QSize> &row)
{
    return std::ranges::max(row, {}, &QSize::height).height();
}

double totalHeight(const QList<QList<QSize>> &rows)
{
    return std::ranges::fold_left(rows, 0.0, [](double sum, const auto &row) { return sum + height(row); });
}

// As many rows as asked, or less, of about the same width.
QList<QList<QSize>> split(const QList<QSize> &windows, qsizetype count)
{
    const double wanted = totalWidth(windows) / static_cast<double>(count);
    QList<QList<QSize>> rows{{}};
    double width = 0;
    for (const QSize window : windows) {
        if (width + window.width() / 2.0 > wanted && !rows.last().isEmpty() && rows.size() < count) {
            rows.append(QList<QSize>());
            width = 0;
        }
        rows.last().append(window);
        width += window.width();
    }
    return rows;
}

Rows bestRows(const QList<QSize> &windows, QSizeF room)
{
    Rows best;
    for (qsizetype count = 1; count <= std::min(windows.size(), mostRows); ++count) {
        const QList<QList<QSize>> rows = split(windows, count);
        double scale =
            std::min(largestScale, (room.height() - titleRoom * static_cast<double>(rows.size())) / totalHeight(rows));
        for (const QList<QSize> &row : rows) {
            scale = std::min(scale, (room.width() - gap * static_cast<double>(row.size() - 1)) / totalWidth(row));
        }
        if (best.windows.isEmpty() || scale > best.scale) {
            best = {.windows = rows, .scale = scale};
        }
    }
    best.scale = std::max(smallestScale, best.scale);
    return best;
}
} // namespace

OverviewMeasures overviewMeasures(const QMargins &insets, QSize screen)
{
    OverviewMeasures measures{.room = QRect(QPoint(), screen).marginsRemoved(insets)};
    const double high = std::floor(std::clamp(measures.room.height() * 0.16, 62.0, 128.0) + 0.5);
    const double wide = std::floor(high * screen.width() / std::max(1, screen.height()) + 0.5);
    measures.miniature = {static_cast<int>(wide), static_cast<int>(high)};
    measures.top = measures.room.y() + measures.miniature.height() + 66;
    return measures;
}

QList<SmallWindow> smallWindows(const OverviewMeasures &measures, const QList<QSize> &windows)
{
    if (windows.isEmpty()) {
        return {};
    }
    QList<QSize> sizes = windows;
    std::ranges::for_each(sizes, [](QSize &size) { size = size.expandedTo({1, 1}); });
    const QRectF room(QPointF(measures.room.x() + sideRoom, measures.top),
                      QSizeF(measures.room.width() - 2 * sideRoom,
                             measures.room.y() + measures.room.height() - toolsRoom - measures.top));
    const Rows best = bestRows(sizes, room.size());

    QList<SmallWindow> result;
    double y = room.y() + (room.height() - totalHeight(best.windows) * best.scale -
                           titleRoom * static_cast<double>(best.windows.size())) /
                              2;
    for (const QList<QSize> &row : best.windows) {
        const double length = totalWidth(row) * best.scale + gap * static_cast<double>(row.size() - 1);
        const double rowHeight = height(row) * best.scale;
        double x = room.x() + (room.width() - length) / 2;
        for (const QSize window : row) {
            const double width = window.width() * best.scale;
            result.append({.center = {x + width / 2, y + rowHeight / 2}, .scale = best.scale});
            x += width + gap;
        }
        y += rowHeight + titleRoom;
    }
    return result;
}
} // namespace Orla
