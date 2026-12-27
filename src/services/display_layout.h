#pragma once

#include <QList>
#include <QRect>
#include <QString>

// Where the monitors are, one beside the other. Without a gap between them, so that the pointer reaches all of them,
// and without two at the same place.
namespace Orla
{
struct DisplayPlace {
    QString id{};
    QRect area{}; // In the coordinates of all monitors together, with the scale of each one.

    bool operator==(const DisplayPlace &) const = default;
};

enum class DisplaySide : quint8 { Right, Left, Above, Below };

// Every monitor touches another one, and the first corner of all is (0, 0). The first of the list stays, and those that
// already fit do too.
[[nodiscard]] QList<DisplayPlace> gathered(const QList<DisplayPlace> &places);
// This monitor has another size, and those after it give way.
[[nodiscard]] QList<DisplayPlace> resized(QList<DisplayPlace> places, const QString &id, const QSize &size);
// This monitor goes to that side of the other one, and those that were there give way.
[[nodiscard]] QList<DisplayPlace> placedBeside(QList<DisplayPlace> places, const QString &id, const QString &other,
                                               DisplaySide side);

// How a monitor is beside another one, for the list of the settings.
struct DisplayRelation {
    QString other{};
    DisplaySide side = DisplaySide::Right;

    bool operator==(const DisplayRelation &) const = default;
};
// The one with the longest edge in common. Without a name when it is alone.
[[nodiscard]] DisplayRelation relationOf(const QList<DisplayPlace> &places, const QString &id);
} // namespace Orla
