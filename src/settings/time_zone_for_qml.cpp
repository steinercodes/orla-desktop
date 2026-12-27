#include "time_zone.h"

#include <QQmlEngine>

// Apart from the rest, which the frame of windows also has: KWin loads it without QML.
namespace Orla
{
TimeZone *TimeZone::create(QQmlEngine *, QJSEngine *)
{
    TimeZone *one = &ofThisComputer();
    QQmlEngine::setObjectOwnership(one, QQmlEngine::CppOwnership);
    return one;
}
} // namespace Orla
