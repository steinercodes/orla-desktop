#include "display_layout.h"

#include <algorithm>
#include <array>
#include <optional>

namespace Orla
{
namespace
{
constexpr std::array sides{DisplaySide::Right, DisplaySide::Left, DisplaySide::Above, DisplaySide::Below};
// The part of an edge that the pointer has to pass to the other monitor.
constexpr int doorway = 100; // Pixels.

int right(const QRect &area)
{
    return area.x() + area.width();
}
int bottom(const QRect &area)
{
    return area.y() + area.height();
}

// How long the edge is that "area" has in common with "other", which is on the opposite side of it.
int sharedEdge(const QRect &area, const QRect &other, DisplaySide side)
{
    const int across = std::min(right(area), right(other)) - std::max(area.x(), other.x());
    const int along = std::min(bottom(area), bottom(other)) - std::max(area.y(), other.y());
    switch (side) {
    case DisplaySide::Right:
        return area.x() == right(other) ? along : 0;
    case DisplaySide::Left:
        return right(area) == other.x() ? along : 0;
    case DisplaySide::Above:
        return bottom(area) == other.y() ? across : 0;
    case DisplaySide::Below:
        return area.y() == bottom(other) ? across : 0;
    }
    return 0;
}

bool touches(const QRect &area, const QRect &other)
{
    return std::ranges::any_of(sides, [&](DisplaySide side) { return sharedEdge(area, other, side) > 0; });
}

// At this side of the other one, as near to where it was as the doorway allows.
QRect at(const QRect &area, const QRect &other, DisplaySide side)
{
    const auto slid = [](int wanted, int length, int start, int end) {
        const int door = std::min({doorway, length, end - start});
        return std::clamp(wanted, start - length + door, end - door);
    };
    QRect result = area;
    switch (side) {
    case DisplaySide::Right:
        result.moveTopLeft({right(other), slid(area.y(), area.height(), other.y(), bottom(other))});
        break;
    case DisplaySide::Left:
        result.moveTopLeft({other.x() - area.width(), slid(area.y(), area.height(), other.y(), bottom(other))});
        break;
    case DisplaySide::Above:
        result.moveTopLeft({slid(area.x(), area.width(), other.x(), right(other)), other.y() - area.height()});
        break;
    case DisplaySide::Below:
        result.moveTopLeft({slid(area.x(), area.width(), other.x(), right(other)), bottom(other)});
        break;
    }
    return result;
}

bool isFree(const QRect &area, const QList<DisplayPlace> &placed)
{
    return std::ranges::none_of(placed, [&area](const DisplayPlace &one) { return one.area.intersects(area); });
}

int distance(const QRect &from, const QRect &to)
{
    return (from.topLeft() - to.topLeft()).manhattanLength();
}

QRect nearestPlace(const QRect &area, const QList<DisplayPlace> &placed)
{
    if (isFree(area, placed) &&
        std::ranges::any_of(placed, [&area](const DisplayPlace &one) { return touches(area, one.area); })) {
        return area;
    }
    std::optional<QRect> best;
    for (const DisplayPlace &one : placed) {
        for (const DisplaySide side : sides) {
            const QRect candidate = at(area, one.area, side);
            if (isFree(candidate, placed) && (!best || distance(area, candidate) < distance(area, *best))) {
                best = candidate;
            }
        }
    }
    // Beside the last one of a side there is always room.
    return best.value_or(area);
}
} // namespace

QList<DisplayPlace> gathered(const QList<DisplayPlace> &places)
{
    if (places.isEmpty()) {
        return {};
    }
    QList<DisplayPlace> placed{places.first()};
    QList<DisplayPlace> rest = places.sliced(1);
    while (!rest.isEmpty()) {
        // First those that are nearest to the others, so that a row stays a row.
        const auto next = std::ranges::min_element(rest, {}, [&placed](const DisplayPlace &one) {
            return distance(one.area, nearestPlace(one.area, placed));
        });
        placed.append({.id = next->id, .area = nearestPlace(next->area, placed)});
        rest.erase(next);
    }
    QRect all;
    for (const DisplayPlace &one : std::as_const(placed)) {
        all |= one.area;
    }
    QList<DisplayPlace> result;
    for (const DisplayPlace &one : places) {
        const auto found = std::ranges::find(placed, one.id, &DisplayPlace::id);
        result.append({.id = one.id, .area = found->area.translated(-all.topLeft())});
    }
    return result;
}

QList<DisplayPlace> resized(QList<DisplayPlace> places, const QString &id, const QSize &size)
{
    const auto changed = std::ranges::find(places, id, &DisplayPlace::id);
    if (changed == places.end()) {
        return places;
    }
    const QRect before = changed->area;
    changed->area.setSize(size);
    for (DisplayPlace &one : places) {
        if (one.id != id) {
            one.area.translate(one.area.x() >= right(before) ? size.width() - before.width() : 0,
                               one.area.y() >= bottom(before) ? size.height() - before.height() : 0);
        }
    }
    return gathered(places);
}

QList<DisplayPlace> placedBeside(QList<DisplayPlace> places, const QString &id, const QString &other, DisplaySide side)
{
    const auto moved = std::ranges::find(places, id, &DisplayPlace::id);
    const auto stays = std::ranges::find(places, other, &DisplayPlace::id);
    if (moved == places.end() || stays == places.end() || moved == stays) {
        return places;
    }
    QRect area = moved->area;
    // The same corner, whatever the place before.
    area.moveTopLeft(stays->area.topLeft());
    area = at(area, stays->area, side);
    moved->area = area;
    for (DisplayPlace &one : places) {
        if (one.id == id || one.id == other || !one.area.intersects(area)) {
            continue;
        }
        switch (side) {
        case DisplaySide::Right:
            one.area.translate(right(area) - one.area.x(), 0);
            break;
        case DisplaySide::Left:
            one.area.translate(area.x() - right(one.area), 0);
            break;
        case DisplaySide::Above:
            one.area.translate(0, area.y() - bottom(one.area));
            break;
        case DisplaySide::Below:
            one.area.translate(0, bottom(area) - one.area.y());
            break;
        }
    }
    // These two are where the person wants them.
    std::ranges::stable_partition(places, [&](const DisplayPlace &one) { return one.id == id || one.id == other; });
    return gathered(places);
}

DisplayRelation relationOf(const QList<DisplayPlace> &places, const QString &id)
{
    const auto known = std::ranges::find(places, id, &DisplayPlace::id);
    if (known == places.end()) {
        return {};
    }
    DisplayRelation best;
    int longest = 0;
    for (const DisplayPlace &one : places) {
        for (const DisplaySide side : sides) {
            if (const int edge = one.id == id ? 0 : sharedEdge(known->area, one.area, side); edge > longest) {
                longest = edge;
                best = {.other = one.id, .side = side};
            }
        }
    }
    return best;
}
} // namespace Orla
