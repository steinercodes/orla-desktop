#include "own_bus.h"

#include <QString>

using namespace Qt::StringLiterals;

namespace Orla
{
QDBusConnection ownBus()
{
    // The same one each time, by its name.
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"org.orla.Shell"_s);
}
} // namespace Orla
