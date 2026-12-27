#pragma once

#include <QDBusConnection>

namespace Orla
{
// A connection of the shell to the bus of the session only for what is of Orla: "org.orla.Shell" and its objects.
//
// Whoever may talk to a name of a connection reaches everything that this connection has. A sandboxed program often may
// talk to the names of the desktop, such as org.freedesktop.Notifications, and those are of
// QDBusConnection::sessionBus(). It must not reach the notices of the others, the end of the session or the monitors
// because of that.
[[nodiscard]] QDBusConnection ownBus();
} // namespace Orla
