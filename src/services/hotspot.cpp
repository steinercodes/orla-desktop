#include "hotspot.h"

#include "network_manager.h"
#include "pending_call.h"

#include <QDBusPendingReply>
#include <QQmlEngine>
#include <QRandomGenerator>
#include <QSysInfo>
#include <QUuid>

#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
using namespace NetworkManager;

namespace
{
constexpr uint canMakeNetworks = 0x40; // NM_WIFI_DEVICE_CAP_AP.
constexpr uint stateActivating = 1;
constexpr int passwordLength = 12;

// The same one in every session of this person, so that the devices that know it come back.
QString identity()
{
    const QUuid space(u"{5b0c6f5a-7a4e-4c0e-9d1f-6f3a3b1f7a10}"_s);
    return QUuid::createUuidV5(space, onlyForMe().join(u',')).toString(QUuid::WithoutBraces);
}
} // namespace

Hotspot::Hotspot(const QDBusConnection &bus, QObject *parent)
    : QObject(parent), m_tree(bus, networkService, u"/org/freedesktop"_s)
{
    connect(&m_tree, &ObjectTree::changed, this, &Hotspot::look);
}

Hotspot *Hotspot::create(QQmlEngine *engine, QJSEngine *)
{
    return new Hotspot(QDBusConnection::systemBus(), engine);
}

void Hotspot::look()
{
    const QString now = active();
    const bool there = !now.isEmpty();
    const bool ended = !there && std::exchange(m_beginning, false);
    m_beginning = there && m_tree.value(now, activeInterface, u"State"_s).toUInt() == stateActivating;
    if (!m_tree.isAvailable()) {
        m_asked = m_unwanted = m_stopping = false;
    } else if (m_stopping && !there) {
        m_stopping = m_unwanted = false;
        if (m_asked) {
            begin();
        }
    } else if (there && !m_stopping) {
        m_asked = false;
        if (m_unwanted) {
            stop();
        }
    } else if (ended && !m_unwanted) {
        // As without the program that gives the addresses to the others.
        Q_EMIT failed(u"other"_s);
    }
    Q_EMIT changed();
}

QString Hotspot::radio() const
{
    for (const QString &device : m_tree.paths(wirelessInterface)) {
        if (m_tree.value(device, deviceInterface, u"Managed"_s).toBool() &&
            (m_tree.value(device, wirelessInterface, u"WirelessCapabilities"_s).toUInt() & canMakeNetworks) != 0) {
            return device;
        }
    }
    return {};
}

bool Hotspot::isAvailable() const
{
    return !radio().isEmpty();
}

QString Hotspot::obstacle() const
{
    if (!m_tree.value(managerPath, networkService, u"WirelessEnabled"_s).toBool()) {
        return u"off"_s;
    }
    if (isOn()) {
        return {};
    }
    // The radio cannot be in a network and make another one.
    const QString primary = objectPath(m_tree.value(managerPath, networkService, u"PrimaryConnection"_s));
    const auto devices = qdbus_cast<QList<QDBusObjectPath>>(m_tree.value(primary, activeInterface, u"Devices"_s));
    return devices.isEmpty() || devices.contains(QDBusObjectPath(radio())) ? u"alone"_s : QString();
}

QString Hotspot::active() const
{
    const QString mine = identity();
    for (const QString &one : m_tree.paths(activeInterface)) {
        if (m_tree.value(one, activeInterface, u"Uuid"_s).toString() == mine &&
            m_tree.value(one, activeInterface, u"State"_s).toUInt() <= stateActivating + 1) {
            return one;
        }
    }
    return {};
}

bool Hotspot::isOn() const
{
    return m_asked || (!m_unwanted && !active().isEmpty());
}

bool Hotspot::isStarting() const
{
    return m_asked || m_tree.value(active(), activeInterface, u"State"_s).toUInt() == stateActivating;
}

QString Hotspot::name() const
{
    const QString used = m_tree.value(active(), activeInterface, u"Id"_s).toString();
    return used.isEmpty() ? QSysInfo::machineHostName() : used;
}

QString Hotspot::newPassword()
{
    constexpr auto letters = "abcdefghijkmnpqrstuvwxyz23456789"_L1;
    QString text;
    for (int i = 0; i < passwordLength; ++i) {
        text += letters.at(QRandomGenerator::system()->bounded(letters.size()));
    }
    return text;
}

void Hotspot::stop()
{
    m_stopping = true;
    whenAnswered(m_tree.call(managerPath, networkService, u"DeactivateConnection"_s, {pathValue(active())}), this,
                 [this](const QDBusPendingCall &answer) {
                     if (answer.isError()) {
                         end(answer.error());
                     }
                 });
}

void Hotspot::setOn(bool on)
{
    if (on && !isOn() && isAvailable() && obstacle().isEmpty()) {
        m_asked = true;
        m_unwanted = false;
        // Otherwise it begins when the one before is gone.
        if (!m_stopping) {
            begin();
        }
    } else if (!on && isOn()) {
        m_asked = false;
        m_unwanted = true;
        if (!m_stopping && !active().isEmpty()) {
            stop();
        }
    }
    Q_EMIT changed();
}

void Hotspot::begin()
{
    whenAnswered(m_tree.call(settingsPath, settingsInterface, u"GetConnectionByUuid"_s, {identity()}), this,
                 [this](const QDBusPendingCall &answer) {
                     const QDBusPendingReply<QDBusObjectPath> known = answer;
                     if (!m_asked) {
                         m_unwanted = false;
                         return;
                     }
                     if (known.isError()) {
                         create();
                         return;
                     }
                     whenAnswered(m_tree.call(managerPath, networkService, u"ActivateConnection"_s,
                                              {pathValue(known.value().path()), pathValue(radio()), pathValue({})}),
                                  this, [this](const QDBusPendingCall &begun) {
                                      if (begun.isError()) {
                                          end(begun.error());
                                      }
                                  });
                 });
}

void Hotspot::create()
{
    const QString name = QSysInfo::machineHostName();
    InterfaceMap settings;
    settings[u"connection"_s] = {{u"id"_s, name},
                                 {u"uuid"_s, identity()},
                                 {u"type"_s, QString(wirelessGroup)},
                                 {u"autoconnect"_s, false},
                                 {u"permissions"_s, onlyForMe()}};
    settings[wirelessGroup] = {{u"ssid"_s, name.toUtf8()}, {u"mode"_s, u"ap"_s}};
    // Every device of the last fifteen years knows this one.
    settings[securityGroup] = {{u"key-mgmt"_s, u"wpa-psk"_s},
                               {u"proto"_s, QStringList{u"rsn"_s}},
                               {u"pairwise"_s, QStringList{u"ccmp"_s}},
                               {u"group"_s, QStringList{u"ccmp"_s}},
                               {u"psk"_s, newPassword()}};
    settings[u"ipv4"_s] = {{u"method"_s, u"shared"_s}};
    settings[u"ipv6"_s] = {{u"method"_s, u"disabled"_s}};
    whenAnswered(m_tree.call(managerPath, networkService, u"AddAndActivateConnection2"_s,
                             {QVariant::fromValue(settings), pathValue(radio()), pathValue({}), QVariantMap()}),
                 this, [this](const QDBusPendingCall &answer) {
                     if (answer.isError()) {
                         end(answer.error());
                     }
                 });
}

void Hotspot::end(const QDBusError &error)
{
    m_asked = m_unwanted = m_stopping = false;
    Q_EMIT failed(isDenied(error) ? u"permission"_s : u"other"_s);
    Q_EMIT changed();
}

void Hotspot::askPassword()
{
    const QString connection = objectPath(m_tree.value(active(), activeInterface, u"Connection"_s));
    if (connection.isEmpty()) {
        return;
    }
    whenAnswered(m_tree.call(connection, savedInterface, u"GetSecrets"_s, {QString(securityGroup)}), this,
                 [this](const QDBusPendingCall &answer) {
                     const QDBusPendingReply<InterfaceMap> secrets = answer;
                     if (secrets.isError()) {
                         end(secrets.error());
                         return;
                     }
                     Q_EMIT password(secrets.value().value(securityGroup).value(u"psk"_s).toString());
                 });
}
} // namespace Orla
