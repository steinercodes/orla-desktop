#include "nested_session_guard.h"

#include <QFileInfo>
#include <QProcessEnvironment>

using namespace Qt::StringLiterals;

namespace orla::proof {

std::optional<QString> displayRefusal(const QProcessEnvironment &environment)
{
    // libwayland prefers an inherited connection over WAYLAND_DISPLAY, which would bypass this check.
    if (environment.contains(u"WAYLAND_SOCKET"_s)) {
        return u"WAYLAND_SOCKET is set, so the target compositor cannot be verified"_s;
    }

    const QString display = environment.value(u"WAYLAND_DISPLAY"_s);
    if (display.isEmpty()) {
        return u"WAYLAND_DISPLAY is not set"_s;
    }

    // WAYLAND_DISPLAY may be a socket name or an absolute path.
    if (!QFileInfo(display).fileName().startsWith("orla-dev-"_L1)) {
        return u"WAYLAND_DISPLAY '%1' is not a nested Orla development socket"_s.arg(display);
    }
    return std::nullopt;
}

std::optional<QString> platformRefusal(QStringView platformName)
{
    if (platformName != "wayland"_L1) {
        return u"Qt platform '%1' is not wayland"_s.arg(platformName);
    }
    return std::nullopt;
}

} // namespace orla::proof
