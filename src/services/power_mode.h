#pragma once

#include "bus_object.h"

#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
class AppearanceSettings;

// How much energy the computer spends, from power-profiles-daemon or whoever has its name. While it saves energy, Orla
// also has no glass and no motion. Without that service, the choice is only for Orla.
class PowerMode : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // "balanced", "saver" or "performance". Another program can change it too.
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY changed)
    // Those that this computer has, in the order of the prototype.
    Q_PROPERTY(QStringList modes READ modes NOTIFY changed)
    // Whether the choice also changes the computer.
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)

public:
    PowerMode(const QDBusConnection &bus, AppearanceSettings *appearance, QObject *parent = nullptr);
    static PowerMode *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] QString mode() const;
    void setMode(const QString &mode);
    [[nodiscard]] QStringList modes() const;
    [[nodiscard]] bool isAvailable() const
    {
        return m_service.isAvailable();
    }

Q_SIGNALS:
    void changed();
    // The computer did not accept the choice.
    void refused();

private:
    void follow();

    BusObject m_service;
    AppearanceSettings *m_appearance;
};
} // namespace Orla
