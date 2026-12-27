#include "style_miniature.h"

#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr double width = 160;
constexpr double height = 100;
constexpr double dockThickness = 10;
constexpr double floatingMargin = 3;
constexpr double iconStep = 8.4;
constexpr int iconCount = 6;
constexpr double hiddenOpacity = .45;

class Picture
{
public:
    Picture(const Arrangement &arrangement, int windowRadius)
        : m_arrangement(arrangement), m_joined(arrangement.barPosition == "off"_L1),
          m_barAbove(arrangement.barPosition == "top"_L1), m_floating(arrangement.dockStyle == "float"_L1),
          m_vertical(arrangement.hasVerticalDock())
    {
        addBar();
        m_hidden = arrangement.dockHides;
        if (m_vertical) {
            addVerticalDock();
        } else {
            addHorizontalDock();
        }
        addIcons();
        m_hidden = false;
        addWindow(windowRadius);
        if (arrangement.desktopIcons) {
            const double x = arrangement.dockPosition == "left"_L1 ? 17 : 6;
            add({x, 20, 8, 8}, u"icon"_s, 2);
            add({x, 34, 8, 8}, u"icon"_s, 2);
        }
    }

    [[nodiscard]] QList<MiniaturePart> parts() const
    {
        return m_parts;
    }

private:
    void add(const QRectF &area, const QString &color, double radius = 0, int layer = 1)
    {
        m_parts.append({.area = area,
                        .color = color,
                        .radius = radius,
                        .opacity = m_hidden ? hiddenOpacity : 1,
                        .raised = false,
                        .layer = layer});
    }

    void addBar()
    {
        if (m_joined) {
            return;
        }
        const bool full = m_arrangement.barStyle == "full"_L1;
        const double y = full ? (m_barAbove ? 0 : 94) : (m_barAbove ? 2.5 : 92);
        if (m_arrangement.barStyle == "islands"_L1) {
            add({3, y, 34, 5.5}, u"frame"_s, 3);
            add({67, y, 26, 5.5}, u"frame"_s, 3);
            add({125, y, 32, 5.5}, u"frame"_s, 3);
        } else if (full) {
            add({0, y, width, 6}, u"frame"_s);
        } else {
            add({3, y, 154, 5.5}, u"frame"_s, 3);
        }
        const double base = m_barAbove ? 0 : 94;
        add({6, base + (full ? 2 : m_barAbove ? 4.6 : .2), 9, 1.8}, u"accent"_s, 1, 3);
    }

    // The length that the icons and the state of the system need.
    [[nodiscard]] double dockLength() const
    {
        return iconCount * iconStep + 5 + (m_joined && m_floating ? 26 : 0);
    }
    // Where something of this length starts, between two limits and as the dock is aligned.
    [[nodiscard]] double aligned(double from, double to, double length, double margin = 3) const
    {
        if (m_arrangement.dockAlignment == "center"_L1) {
            return from + (to - from - length) / 2;
        }
        return m_arrangement.dockAlignment == "start"_L1 ? from + margin : to - length - margin;
    }

    void addVerticalDock()
    {
        const double from = !m_joined && m_barAbove ? 7 : 0;
        const double to = !m_joined && !m_barAbove ? 93 : height;
        const double margin = m_floating ? floatingMargin : 0;
        const double x = m_arrangement.dockPosition == "left"_L1 ? margin : width - margin - dockThickness;
        const double y = m_floating ? aligned(from, to, dockLength()) : from;
        add({x, y, dockThickness, m_floating ? dockLength() : to - from}, u"frame"_s, m_floating ? 5 : 0);
        m_firstIcon = {x + 2, m_floating ? y + 3.4 : aligned(from, to, iconCount * iconStep)};
    }

    void addHorizontalDock()
    {
        const bool below = m_arrangement.dockPosition == "bottom"_L1;
        const double margin = m_floating ? floatingMargin : 0;
        const double y = below ? height - dockThickness - margin - (m_arrangement.barPosition == "bottom"_L1 ? 7 : 0)
                               : margin + (!m_joined && m_barAbove ? 7 : 0);
        const double x = m_floating ? aligned(0, width, dockLength()) : 0;
        const double length = m_floating ? dockLength() : width;
        add({x, y, length, dockThickness}, u"frame"_s, m_floating ? 5 : 0);
        const double icons = m_floating ? x + 3.4
                                        : aligned(0, width, iconCount * iconStep) -
                                              (m_arrangement.dockAlignment == "end"_L1 && m_joined ? 26 : 0);
        m_firstIcon = {icons, y + 2};
        if (m_joined) {
            add({m_floating ? x + length - 22 : 138, y + 3.8, 18, 2.4}, u"ink3"_s, 1, 3);
        }
        if (m_arrangement.dockLabels) {
            add({icons + 3 * iconStep + 1, y + 2, 26, 6}, u"selection2"_s, 1, 2);
        }
    }

    void addIcons()
    {
        static const std::array<QString, iconCount> colors{u"mare"_s,  u"ceu"_s,    u"sol"_s,
                                                           u"coral"_s, u"ameixa"_s, u"ink3"_s};
        const int count = m_arrangement.dockLabels ? 3 : iconCount;
        QPointF position = m_firstIcon;
        for (int i = 0; i < count; ++i) {
            add({position, QSizeF(6, 6)}, colors.at(static_cast<std::size_t>(i)), 2, 3);
            position += m_vertical ? QPointF(0, iconStep) : QPointF(iconStep, 0);
        }
    }

    void addWindow(int windowRadius)
    {
        const double x = m_arrangement.dockPosition == "left"_L1 ? 38 : 28;
        const double radius = std::min(8.0, windowRadius / 2.6);
        add({x, 21, 94, 54}, u"frame"_s, radius);
        m_parts.last().raised = true;
        add({x + 27, 28, 64, 44}, u"sheet"_s, std::max(0.0, radius - 2), 2);
        const bool left = m_arrangement.buttonSide == "left"_L1;
        for (int i = 0; i < 3; ++i) {
            add({x + (left ? 4 : 78) + i * 5, 23.6, 3, 2.4}, i == (left ? 0 : 2) ? u"accent"_s : u"ink3"_s,
                m_arrangement.buttonStyle == "discs"_L1 ? 4 : 1, 3);
        }
    }

    const Arrangement &m_arrangement;
    bool m_joined;
    bool m_barAbove;
    bool m_floating;
    bool m_vertical;
    bool m_hidden = false;
    QPointF m_firstIcon;
    QList<MiniaturePart> m_parts;
};
} // namespace

QList<MiniaturePart> styleMiniature(const Arrangement &arrangement, int windowRadius)
{
    return Picture(arrangement, windowRadius).parts();
}
} // namespace Orla
