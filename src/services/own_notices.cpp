#include "own_notices.h"

#include "compositor_parts.h"

#include <QQmlEngine>
#include <QTimer>

#include <algorithm>
#include <chrono>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace Orla
{
namespace
{
// After "orla-", which Notices gives to all of them.
constexpr auto battery = "battery-"_L1;
constexpr auto energy = "energy"_L1;
constexpr auto network = "network"_L1;
constexpr auto disc = "disc-"_L1;
constexpr auto parts = "parts"_L1;
constexpr auto prefix = "orla-"_L1;
constexpr auto openAction = "open:"_L1;
constexpr auto ejectAction = "eject:"_L1;
constexpr qsizetype mostToOpen = 3; // Buttons, beside the one that ejects.
// The compositor loads its effects one after the other when a session begins.
constexpr auto settled = 8s;
} // namespace

OwnNotices::OwnNotices(Notices *notices, Network *network, Bluetooth *bluetooth, Battery *battery, Discs *discs,
                       QObject *parent)
    : QObject(parent), m_notices(notices), m_network(network), m_bluetooth(bluetooth), m_battery(battery),
      m_discs(discs)
{
    connect(battery, &Battery::changed, this, &OwnNotices::lookAtBattery);
    connect(bluetooth, &Bluetooth::changed, this, &OwnNotices::lookAtDevices);
    connect(network, &Network::changed, this, &OwnNotices::lookAtNetwork);
    connect(network, &Network::joined, this, &OwnNotices::welcome);
    tellOfDiscs();
    lookAtBattery();
    lookAtDevices();
    lookAtNetwork();
}

OwnNotices *OwnNotices::create(QQmlEngine *engine, QJSEngine *)
{
    auto *notices = new OwnNotices(engine->singletonInstance<Notices *>("Orla.Services", "Notices"),
                                   engine->singletonInstance<Network *>("Orla.Services", "Network"),
                                   engine->singletonInstance<Bluetooth *>("Orla.Services", "Bluetooth"),
                                   engine->singletonInstance<Battery *>("Orla.Services", "Battery"),
                                   engine->singletonInstance<Discs *>("Orla.Services", "Discs"), engine);
    // The sessions of the development choose which parts they have.
    if (!qEnvironmentVariableIsSet("ORLA_DEVELOPMENT")) {
        auto *inside = new CompositorParts(QDBusConnection::sessionBus(), notices);
        connect(inside, &CompositorParts::missing, notices, &OwnNotices::tellOfParts);
        QTimer::singleShot(settled, inside, &CompositorParts::look);
    }
    return notices;
}

void OwnNotices::tellOfParts()
{
    m_notices->tell(parts, tr("Orla needs an update"),
                    tr("The corners of the windows and the overview are of another version of KWin, which was updated. "
                       "They come back when Orla is updated too."));
}

QStringList OwnNotices::placeOf(const QString &notice) const
{
    const QString subject = notice.startsWith(prefix) ? notice.sliced(prefix.size()) : QString();
    if (subject.startsWith(battery)) {
        return {u"bt"_s, subject.sliced(battery.size())};
    }
    if (subject == energy) {
        return {u"power"_s, QString()};
    }
    if (subject.startsWith(disc)) {
        return {u"store"_s, QString()};
    }
    if (subject == parts) {
        return {u"about"_s, QString()};
    }
    return subject == network ? QStringList{u"net"_s, QString()} : QStringList{QString(), QString()};
}

void OwnNotices::lookAtBattery()
{
    if (!m_battery->isPresent()) {
        return;
    }
    const int percent = m_battery->percent();
    if (m_battery->isCharging() || percent >= charged) {
        if (std::exchange(m_told, 100) != 100) {
            m_notices->remove(prefix + energy);
        }
        return;
    }
    for (const int level : {Battery::critical, Battery::low}) {
        if (percent <= level && m_told > level) {
            m_told = level;
            // Only this one passes "do not disturb", because the work may be lost.
            m_notices->tell(energy, tr("Low battery"),
                            level == Battery::critical
                                ? tr("Only %1%. Plug the computer in now, or save your work.").arg(percent)
                                : tr("The computer is at %1%. Plug it in soon.").arg(percent),
                            {}, level == Battery::critical);
            return;
        }
    }
}

void OwnNotices::lookAtDevices()
{
    const QList<BluetoothDevice> devices = m_bluetooth->deviceList();
    for (const BluetoothDevice &device : devices) {
        if (!device.connected || device.battery < 0) {
            continue;
        }
        if (device.battery >= charged) {
            m_low.remove(device.id);
        } else if (device.battery < low && !m_low.contains(device.id)) {
            m_low.insert(device.id);
            m_notices->tell(battery + device.id, tr("Low battery"),
                            tr("%1 is at %2%.").arg(device.name, QString::number(device.battery)));
        }
    }
}

void OwnNotices::lookAtNetwork()
{
    const WifiNetwork current = m_network->current();
    if (!m_network->needsEntry()) {
        // Not while it is between two answers.
        if (m_network->isOnline() && !m_entered.isNull()) {
            m_entered = QString();
            m_notices->remove(prefix + network);
        }
        return;
    }
    // With a cable it has no name.
    const QString name = current.name.isEmpty() ? u""_s : current.name;
    if (!m_entered.isNull() && m_entered == name) {
        return;
    }
    m_entered = name;
    QString body = name.isEmpty() ? tr("This network asks you to enter on a page of the browser.")
                                  : tr("%1 asks you to enter on a page of the browser.").arg(name);
    if (!name.isEmpty() && current.access == "open"_L1) {
        body += u' ' + tr("It has no password. Do not enter important accounts through it.");
    }
    m_notices->tell(network, tr("Enter the network"), body);
}

void OwnNotices::welcome()
{
    const WifiNetwork current = m_network->current();
    if (current.access == "open"_L1 && !m_network->needsEntry()) {
        m_notices->tell(network, tr("Open network"),
                        tr("%1 has no password. Do not enter important accounts through it.").arg(current.name));
    }
}

// The end of the path of a drive tells it apart, and has nothing for the person.
void OwnNotices::tellOfDiscs()
{
    const auto subject = [](const QString &drive) { return disc + drive.section(u'/', -1); };
    connect(m_discs, &Discs::arrived, this, &OwnNotices::introduce);
    connect(m_discs, &Discs::ejected, this, [this, subject](const QString &drive, const QString &name) {
        m_notices->tell(subject(drive), tr("You can take it out"), tr("Everything is saved on %1.").arg(name));
    });
    connect(m_discs, &Discs::left, this, [this, subject](const QString &drive, const QString &name, bool lost) {
        if (lost) {
            m_notices->tell(subject(drive), tr("Disc taken out too early"),
                            tr("Something may be missing on %1. Next time, choose Eject first.").arg(name));
        } else {
            m_notices->remove(prefix + subject(drive));
        }
    });
}

void OwnNotices::introduce(const QString &drive, const QList<Disc> &discs)
{
    QStringList names;
    QList<NoticeAction> actions;
    const bool isOne = discs.size() == 1;
    for (const Disc &one : discs) {
        names.append(one.name);
        if (one.state != "unknown"_L1 && actions.size() < mostToOpen) {
            actions.append({.id = openAction + one.id, .name = isOne ? tr("Open") : tr("Open %1").arg(one.name)});
        }
    }
    const bool isReadable = !actions.isEmpty();
    actions.append({.id = ejectAction + discs.constFirst().id, .name = tr("Eject")});
    m_notices->tell(disc + drive.section(u'/', -1),
                    isOne ? names.constFirst() : tr("Disc with %n part(s)", "", static_cast<int>(names.size())),
                    !isReadable                                        ? tr("Orla does not know its format.")
                    : isOne && discs.constFirst().state == "locked"_L1 ? tr("It opens with a password.")
                    : isOne                                            ? tr("It is ready to be opened.")
                                                                       : names.join(", "_L1),
                    {}, false, actions);
}

bool OwnNotices::act(const QString &notice, const QString &action)
{
    if (!notice.startsWith(prefix + disc)) {
        return false;
    }
    QString wanted = action;
    if (wanted.isEmpty()) {
        // A click on the notice itself is the same as its first button. One without any says something that is over.
        const QList<Notice> all = m_notices->all()->items();
        const auto known = std::ranges::find(all, notice, &Notice::id);
        const QList<NoticeAction> actions = known == all.end() ? QList<NoticeAction>() : known->actions;
        if (actions.isEmpty() || !actions.constFirst().id.startsWith(openAction)) {
            return false;
        }
        wanted = actions.constFirst().id;
    }
    m_notices->setRead(notice, true);
    m_notices->dismiss(notice);
    if (wanted.startsWith(openAction)) {
        m_discs->open(wanted.sliced(openAction.size()));
    } else if (wanted.startsWith(ejectAction)) {
        m_discs->eject(wanted.sliced(ejectAction.size()));
    }
    return true;
}
} // namespace Orla
