#include "compositor_check.h"

#include <KWayland/Client/connection_thread.h>
#include <KWayland/Client/event_queue.h>
#include <KWayland/Client/registry.h>

#include <memory>

using namespace KWayland::Client;

namespace Orla
{
QStringList missingInterfaces(const QList<QByteArray> &wanted)
{
    QStringList missing;
    for (const QByteArray &interface : wanted) {
        missing.append(QString::fromLatin1(interface));
    }
    const std::unique_ptr<ConnectionThread> connection(ConnectionThread::fromApplication());
    if (!connection) {
        return missing;
    }
    Registry registry;
    QObject::connect(&registry, &Registry::interfaceAnnounced, &registry,
                     [&missing](const QByteArray &interface) { missing.removeAll(QString::fromLatin1(interface)); });
    registry.create(connection.get());
    registry.setup();
    connection->roundtrip();
    return missing;
}
} // namespace Orla
