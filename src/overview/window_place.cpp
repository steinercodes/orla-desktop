#include "window_place.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr qsizetype longestText = 262'144; // 256 KiB.
constexpr qsizetype mostWindows = 1000;
constexpr double farthest = 100'000;
constexpr double smallestScale = 0.01;
constexpr int mostSamples = 6;
} // namespace

bool isPosition(double x, double y)
{
    // Also false when one of them is not a number.
    return std::abs(x) <= farthest && std::abs(y) <= farthest;
}

std::optional<WindowPlaces> readWindowPlaces(const QString &text)
{
    if (text.size() > longestText) {
        return std::nullopt;
    }
    const QJsonDocument document = QJsonDocument::fromJson(text.toUtf8());
    const QJsonValue windows = document["windows"_L1];
    const std::chrono::milliseconds duration(document["duration"_L1].toInt(-1));
    if (!windows.isObject() || duration.count() < 0 || duration > longestMovement) {
        return std::nullopt;
    }
    const QJsonObject asked = windows.toObject();
    if (asked.size() > mostWindows) {
        return std::nullopt;
    }
    WindowPlaces result{.duration = duration};
    for (auto window = asked.begin(); window != asked.end(); ++window) {
        const QUuid id = QUuid::fromString(window.key());
        const QJsonArray numbers = window.value().toArray();
        const auto isNumber = [](const QJsonValue &value) { return value.isDouble(); };
        if (id.isNull() || numbers.size() != 3 || !std::all_of(numbers.begin(), numbers.end(), isNumber)) {
            return std::nullopt;
        }
        const WindowPlace place{.center = {numbers[0].toDouble(), numbers[1].toDouble()},
                                .scale = numbers[2].toDouble()};
        if (!isPosition(place.center.x(), place.center.y()) || place.scale < smallestScale || place.scale > 1) {
            return std::nullopt;
        }
        result.places.insert(id, place);
    }
    return result;
}

int samplesFor(double scale)
{
    // Each sample is already the average of two pixels of the picture.
    return std::clamp(static_cast<int>(std::ceil(1 / (2 * scale))), 1, mostSamples);
}
} // namespace Orla
