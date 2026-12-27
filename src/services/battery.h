#pragma once

#include "bus_object.h"

#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The battery of the computer, or all of them together, from UPower. Those of the devices are in Bluetooth.
class Battery : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Whether this computer has one. The others say nothing without it.
    Q_PROPERTY(bool present READ isPresent NOTIFY changed)
    Q_PROPERTY(int percent READ percent NOTIFY changed)
    // Whether it gets energy, or already has all of it.
    Q_PROPERTY(bool charging READ isCharging NOTIFY changed)
    Q_PROPERTY(bool full READ isFull NOTIFY changed)
    // Until it is empty or full, or 0 when nobody knows.
    Q_PROPERTY(int minutes READ minutes NOTIFY changed)

public:
    static constexpr int low = 20;     // Percent. Below it, the prototype paints it in red.
    static constexpr int critical = 5; // UPower acts on its own soon after.

    explicit Battery(const QDBusConnection &bus, QObject *parent = nullptr);
    static Battery *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isPresent() const
    {
        return m_values.present;
    }
    [[nodiscard]] int percent() const
    {
        return m_values.percent;
    }
    [[nodiscard]] bool isCharging() const
    {
        return m_values.charging;
    }
    [[nodiscard]] bool isFull() const
    {
        return m_values.full;
    }
    [[nodiscard]] int minutes() const
    {
        return m_values.minutes;
    }

Q_SIGNALS:
    void changed();

private:
    struct Values {
        bool present = false;
        int percent = 0;
        bool charging = false;
        bool full = false;
        int minutes = 0;

        bool operator==(const Values &) const = default;
    };

    void read();

    BusObject m_device;
    Values m_values;
};
} // namespace Orla
