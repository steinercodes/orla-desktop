#pragma once

#include <QDBusMessage>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// Tells when somebody chooses another time zone for this computer. Qt reads the zone again by itself, but only when it
// is asked for the time.
class TimeZone : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // One for the whole program.
    [[nodiscard]] static TimeZone &ofThisComputer();
    static TimeZone *create(QQmlEngine *, QJSEngine *);

Q_SIGNALS:
    void changed();

private:
    TimeZone();
    Q_SLOT void look(const QDBusMessage &message);
};
} // namespace Orla
