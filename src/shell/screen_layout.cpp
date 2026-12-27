#include "screen_layout.h"

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int smallScreen = 760; // Narrower ones have a fixed arrangement.
constexpr int barHeightFull = 36;
constexpr int barHeightWithMargin = 43; // .strip: an island of 36 with 7 above.

Arrangement smallArrangement(const Arrangement &wanted)
{
    Arrangement arrangement; // The defaults are the same.
    arrangement.gap = 6;
    arrangement.dockSize = std::min(44, wanted.dockSize);
    return arrangement;
}

// What the button of the session takes in the dock, with its spacing. The prototype does not have it.
constexpr int sessionButton = 34 + 3;

// The space that the dock keeps for the state of the system when there is no bar.
struct StatusSpace {
    int length;
    bool centered; // The icons are centered, so the other side has to stay empty too.
};

StatusSpace statusSpace(const ScreenLayout &layout)
{
    const int length = !layout.joined ? 0 : (layout.vertical ? 200 : 330) + sessionButton;
    return {.length = length,
            .centered = length > 0 && layout.dockStyle == "edge"_L1 && layout.dockAlignment == "center"_L1};
}
} // namespace

ScreenLayout screenLayout(const Arrangement &wanted, QSize screen, int applications, bool hasDock)
{
    const bool small = screen.width() < smallScreen;
    const Arrangement arrangement = small ? smallArrangement(wanted) : wanted;
    ScreenLayout layout;
    layout.joined = arrangement.barPosition == "off"_L1;
    layout.barPosition = arrangement.barPosition;
    layout.barStyle = arrangement.barStyle;
    layout.barHeight = layout.joined ? 0 : arrangement.barStyle == "full"_L1 ? barHeightFull : barHeightWithMargin;
    layout.dockPosition = arrangement.dockPosition;
    layout.dockStyle = arrangement.dockStyle;
    layout.dockAlignment = arrangement.dockAlignment;
    layout.vertical = arrangement.hasVerticalDock();
    layout.dockLabels = arrangement.showsWindowNames();
    layout.dockHides = arrangement.dockHides;
    layout.gap = arrangement.gap;

    // Icons get smaller when they do not fit.
    const int items = applications + 2; // The launcher and the trash.
    const int length = (layout.vertical ? screen.height() - layout.barHeight : screen.width()) -
                       (layout.vertical ? 108 : 78); // Paddings and separators.
    const StatusSpace status = statusSpace(layout);
    int taken = status.length;
    if (status.centered) {
        if (static_cast<double>(length - status.length * 2) / items < 32) {
            layout.dockAlignment = u"start"_s;
        } else {
            taken = status.length * 2;
        }
    }
    const double room = static_cast<double>(length - taken) / items - 4;
    const double size = small || layout.dockLabels
                            ? arrangement.dockSize
                            : std::clamp(std::min<double>(arrangement.dockSize, room), 24.0, 72.0);
    layout.iconSize = static_cast<int>(std::floor(size + 0.5));

    const bool edge = layout.dockStyle == "edge"_L1;
    layout.dockThickness = layout.iconSize + (edge ? 14 : 16);
    if (layout.vertical && layout.joined) {
        layout.dockThickness = std::max(layout.dockThickness, 58);
    }
    const auto dockInsets = [&layout](int depth) {
        return QMargins(layout.dockPosition == "left"_L1 ? depth : 0, layout.dockPosition == "top"_L1 ? depth : 0,
                        layout.dockPosition == "right"_L1 ? depth : 0, layout.dockPosition == "bottom"_L1 ? depth : 0);
    };
    const int dock = hasDock ? layout.dockThickness + (edge ? 0 : 12) : 0;
    if (layout.barPosition == "bottom"_L1) {
        layout.insets.setBottom(layout.barHeight);
    } else {
        layout.insets.setTop(layout.barHeight);
    }
    layout.insetsWithDock = layout.insets + dockInsets(dock);
    layout.insets += dockInsets(layout.dockHides ? 0 : dock);
    layout.workArea = QRect(QPoint(), screen).marginsRemoved(layout.insets + layout.gap);
    return layout;
}
} // namespace Orla
