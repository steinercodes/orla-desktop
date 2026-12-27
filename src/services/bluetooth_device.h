#pragma once

#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
struct BluetoothDevice {
    Q_GADGET
    QML_VALUE_TYPE(bluetoothDevice)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString address MEMBER address)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString kind MEMBER kind)
    Q_PROPERTY(bool saved MEMBER saved)
    Q_PROPERTY(bool connected MEMBER connected)
    Q_PROPERTY(QString step MEMBER step)
    Q_PROPERTY(int battery MEMBER battery)

public:
    QString id{};
    QString address{};
    QString name{};
    // "headphones", "speaker", "mouse", "keyboard", "phone", "game", "computer" or "other".
    QString kind{};
    bool saved = false; // Paired.
    bool connected = false;
    QString step{};   // "pairing" or "connecting", while Orla waits for it.
    int battery = -1; // Percent, or -1 when the device does not say it.

    bool operator==(const BluetoothDevice &) const = default;
};
} // namespace Orla
