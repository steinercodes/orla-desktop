#pragma once

#include "appearance.h"

#include <QColor>

namespace Orla
{
// The colors of qml/Orla/Theme.qml that a frame needs, compared with it by tests/unit/tst_frame.cpp. KWin draws frames
// without QML.
struct FrameColors {
    QColor frame;
    QColor edge;
    QColor rim;
    QColor line;
    QColor ink;
    QColor ink2;
    QColor ink3;
    QColor frameInk3;
    QColor fill;
    QColor fill2;
    QColor danger;
    QColor dangerInk;
    QColor accent;
    QColor accentInk;
};

[[nodiscard]] FrameColors frameColors(const Appearance &appearance, bool dark, bool active, bool canBlur);
} // namespace Orla
