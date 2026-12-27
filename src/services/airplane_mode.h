#pragma once

#include "bluetooth.h"
#include "network.h"
#include "stored_values.h"

#include <QTimer>

namespace Orla
{
// What was on before the airplane mode, which has to come back after it, also in another session.
struct RadioPreferences {
    bool airplane = false;
    bool wifi = true;
    bool bluetooth = false;

    static RadioPreferences read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const
    {
        return true;
    }
    bool operator==(const RadioPreferences &) const = default;
};

// Turns the Wi-Fi and the Bluetooth off at once. To turn on one of them, here or in another program, ends it.
class AirplaneMode : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool on READ isOn WRITE setOn NOTIFY changed)

public:
    AirplaneMode(Network *network, Bluetooth *bluetooth, const KSharedConfig::Ptr &config, QObject *parent = nullptr);
    static AirplaneMode *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isOn() const
    {
        return m_preferences.values().airplane;
    }
    void setOn(bool on);

Q_SIGNALS:
    void changed();

private:
    void look();
    void save(const RadioPreferences &next);

    Network *m_network;
    Bluetooth *m_bluetooth;
    StoredValues<RadioPreferences> m_preferences;
    KConfigWatcher::Ptr m_watcher;
    // Each of them is there and was off since it began. One that is not there yet tells nothing.
    bool m_wifiQuiet = false;
    bool m_bluetoothQuiet = false;
    QTimer m_patience; // The services take a while to turn them off, and may refuse.
};
} // namespace Orla
