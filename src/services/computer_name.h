#pragma once

#include "bus_object.h"

#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The name of the computer for people, through hostnamed. The one that the network uses stays as it is.
class ComputerName : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    // Without one for people, the one of the network.
    Q_PROPERTY(QString name READ name NOTIFY changed)

public:
    static constexpr int longest = 60;

    ComputerName(const QDBusConnection &bus, bool allowed, QObject *parent = nullptr);
    static ComputerName *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isAvailable() const
    {
        return m_allowed && m_known;
    }
    [[nodiscard]] QString name() const;
    // An empty one goes back to the one of the network.
    Q_INVOKABLE void change(const QString &name);

Q_SIGNALS:
    void changed();
    void refused();

private:
    void learn();

    QDBusConnection m_bus;
    BusObject m_host;
    bool m_allowed;
    // The service ends by itself when nobody asks anything, and what it told is still true.
    bool m_known = false;
    QString m_name{};
};
} // namespace Orla
