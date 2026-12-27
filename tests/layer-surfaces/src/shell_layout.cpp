#include "shell_layout.h"

namespace orla::proof
{

namespace
{

// design/orla-kit.css: .strip{padding:7px 8px} .isl{height:36px}
constexpr int barTopPadding = 7;
constexpr int barSidePadding = 8;
constexpr int islandHeight = 36;
// design/orla-janelas.js: barOff = 43, dockT = d + 16, dockIn = dockT + 12; Main.dc.html: m = 10
constexpr int barHeight = 43;
constexpr int dockIconSize = 50;
constexpr int dockThickness = dockIconSize + 16;
constexpr int dockInset = dockThickness + 12;
constexpr int dockEdgeMargin = 10;
constexpr int windowGap = 8;
// Content widths measured in referencias/03-area-de-trabalho.jpg; the real shell sizes to content.
constexpr int leftIslandWidth = 272;
constexpr int middleIslandWidth = 160;
constexpr int rightIslandWidth = 284;
constexpr int dockWidth = 584;

} // namespace

ShellLayout islandsLayout(QSize screen)
{
    const int width = screen.width();
    const int height = screen.height();

    ShellLayout layout;
    layout.leftIsland = {barSidePadding, barTopPadding, leftIslandWidth, islandHeight};
    layout.middleIsland = {(width - middleIslandWidth) / 2, barTopPadding, middleIslandWidth, islandHeight};
    layout.rightIsland = {width - barSidePadding - rightIslandWidth, barTopPadding, rightIslandWidth, islandHeight};
    layout.dock = {(width - dockWidth) / 2, height - dockEdgeMargin - dockThickness, dockWidth, dockThickness};
    layout.workArea = {windowGap, barHeight + windowGap, width - 2 * windowGap,
                       height - barHeight - dockInset - 2 * windowGap};
    layout.barHeight = barHeight;
    layout.barZone = barHeight + windowGap;
    layout.dockEdgeMargin = dockEdgeMargin;
    layout.dockZone = dockInset + windowGap - dockEdgeMargin;
    layout.sideZone = windowGap;
    return layout;
}

} // namespace orla::proof
