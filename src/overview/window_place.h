#pragma once

#include <QHash>
#include <QPointF>
#include <QString>
#include <QUuid>

#include <chrono>
#include <optional>

namespace Orla
{
// Where a window is drawn while the overview is open. The window itself never moves.
struct WindowPlace {
    QPointF center{}; // In the coordinates of all monitors together.
    double scale = 1;

    bool operator==(const WindowPlace &) const = default;
};

struct WindowPlaces {
    std::chrono::milliseconds duration{0};
    QHash<QUuid, WindowPlace> places{};
};

// How long a change may last.
constexpr std::chrono::milliseconds longestMovement{2000};

// What the shell asks for: {"duration": milliseconds, "windows": {id: [x, y, scale]}}. Nothing when any part of it is
// not valid, because this runs inside of the compositor.
[[nodiscard]] std::optional<WindowPlaces> readWindowPlaces(const QString &text);

[[nodiscard]] bool isPosition(double x, double y);

// Samples of the picture for each side of a pixel of the screen, so that small windows stay readable.
[[nodiscard]] int samplesFor(double scale);
} // namespace Orla
