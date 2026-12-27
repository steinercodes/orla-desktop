#pragma once

#include "battery.h"
#include "bluetooth.h"
#include "discs.h"
#include "network.h"
#include "notices.h"

#include <QSet>

namespace Orla
{
// What Orla itself tells the person: little battery, in the computer or in a device, a network without a password, one
// that wants the person to enter on a page, discs that come and go, and the parts of Orla that the compositor refused.
// Each of them only once.
class OwnNotices : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    static constexpr int low = 20;     // Percent, of B.connect() in design/orla-aparelhos.js.
    static constexpr int charged = 30; // From here on it can be low again.

    OwnNotices(Notices *notices, Network *network, Bluetooth *bluetooth, Battery *battery, Discs *discs,
               QObject *parent = nullptr);
    static OwnNotices *create(QQmlEngine *engine, QJSEngine *);

    // Where a notice of Orla leads: a section of the settings and what to show there. Empty for any other.
    Q_INVOKABLE [[nodiscard]] QStringList placeOf(const QString &notice) const;
    // What a click on the notice of a disc does, or one of its buttons. False when this notice only leads somewhere.
    Q_INVOKABLE bool act(const QString &notice, const QString &action = {});
    // Orla is older than the compositor.
    void tellOfParts();

private:
    void lookAtBattery();
    void lookAtDevices();
    void lookAtNetwork();
    void welcome();
    void introduce(const QString &drive, const QList<Disc> &discs);
    void tellOfDiscs();

    Notices *m_notices;
    Network *m_network;
    Bluetooth *m_bluetooth;
    Battery *m_battery;
    Discs *m_discs;
    int m_told = 100; // The last level of the computer that the person knows about, or 100.
    QSet<QString> m_low;
    QString m_entered; // The network that already asked for the person, until it lets everything through.
};
} // namespace Orla
