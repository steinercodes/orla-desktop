#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QStringList>

namespace Orla
{
// The parts of Orla that live inside of the compositor: the corners of the windows and the overview. KWin refuses those
// that were made for another version of itself. That happens when it is updated before Orla, and the session goes on
// without them.
class CompositorParts : public QObject
{
    Q_OBJECT

public:
    explicit CompositorParts(const QDBusConnection &bus, QObject *parent = nullptr);

    // Those that the person did not turn off are asked for, and "missing" tells when some are not there.
    void look();

Q_SIGNALS:
    void missing(const QStringList &parts);

private:
    QDBusConnection m_bus;
};
} // namespace Orla
