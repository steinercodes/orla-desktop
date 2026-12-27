#include "network.h"

#include "network_manager.h"
#include "pending_call.h"

#include <QDBusArgument>
#include <QDBusMetaType>
#include <QDBusPendingReply>
#include <QQmlEngine>
#include <QUrl>

#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;

namespace Orla
{
using namespace NetworkManager;

namespace
{
constexpr int longestScan = 10'000; // Milliseconds.

// NMDeviceState and NMDeviceStateReason.
constexpr uint stateUnavailable = 20;
constexpr uint stateDisconnected = 30;
constexpr uint stateNeedsSecrets = 60;
constexpr uint stateAddress = 70;
constexpr uint stateReady = 100;
constexpr uint stateFailed = 120;
constexpr uint reasonNoSecrets = 7;
constexpr uint reasonNotFound = 53;
constexpr std::array<uint, 5> addressReasons = {5, 6, 15, 16, 17};

// NMConnectivityState.
constexpr uint connectivityPortal = 2;
constexpr uint connectivityFull = 4;

constexpr uint limitedYes = 1;
constexpr uint limitedNo = 2;
constexpr uint limitedGuess = 3;
constexpr uint toDisk = 0x1;
constexpr uint ownNetwork = 3; // NM_802_11_MODE_AP.

struct NameServers {
    QLatin1StringView id;
    std::array<QLatin1StringView, 2> four;
    std::array<QLatin1StringView, 2> six;
};
constexpr std::array<NameServers, 2> nameServers = {{
    {"fast"_L1, {"1.1.1.1"_L1, "1.0.0.1"_L1}, {"2606:4700:4700::1111"_L1, "2606:4700:4700::1001"_L1}},
    {"family"_L1, {"1.1.1.3"_L1, "1.0.0.3"_L1}, {"2606:4700:4700::1113"_L1, "2606:4700:4700::1003"_L1}},
}};

QString identifier(const QByteArray &ssid)
{
    return QString::fromLatin1(ssid.toHex());
}

// Which physical address a saved network uses. Empty when nobody chose it.
QString chosenAddress(const InterfaceMap &settings)
{
    return settings.value(wirelessGroup).value(u"assigned-mac-address"_s).toString();
}

} // namespace

Network::Network(const QDBusConnection &bus, QObject *parent)
    : QObject(parent), m_bus(bus), m_tree(bus, networkService, u"/org/freedesktop"_s)
{
    qDBusRegisterMetaType<QByteArrayList>();
    m_scan.setSingleShot(true);
    m_scan.setInterval(longestScan);
    connect(&m_scan, &QTimer::timeout, this, &Network::finishScan);
    connect(&m_tree, &ObjectTree::changed, this, &Network::read);
    m_bus.connect(networkService, QString(), savedInterface, u"Updated"_s, this, SLOT(connectionUpdated()));
    m_bus.connect(networkService, QString(), deviceInterface, u"StateChanged"_s, this,
                  SLOT(deviceStateChanged(uint, uint, uint)));
}

Network *Network::create(QQmlEngine *engine, QJSEngine *)
{
    return new Network(QDBusConnection::systemBus(), engine);
}

void Network::read()
{
    readDevices();
    readSaved();
    if (!m_tree.isAvailable()) {
        m_attempt = {};
        m_scan.stop();
        m_wanted.clear();
    }
    m_networks.setItems(list());
    if (m_scan.isActive() && m_tree.value(m_wifi, wirelessInterface, u"LastScan"_s).toLongLong() != m_lastScan) {
        finishScan();
    }
    Q_EMIT changed();
}

void Network::readDevices()
{
    m_wifi.clear();
    m_wired.clear();
    for (const QString &device : m_tree.paths(deviceInterface)) {
        if (!m_tree.value(device, deviceInterface, u"Managed"_s).toBool()) {
            continue;
        }
        if (m_wifi.isEmpty() && m_tree.has(device, wirelessInterface)) {
            m_wifi = device;
        }
        // Of many, the one that is in use.
        if (m_tree.has(device, wiredInterface) &&
            (m_wired.isEmpty() || m_tree.value(device, deviceInterface, u"State"_s).toUInt() == stateReady)) {
            m_wired = device;
        }
    }
}

void Network::readSaved()
{
    const QStringList all = m_tree.paths(savedInterface);
    m_saved.removeIf([&all](const auto &entry) { return !all.contains(entry.key()); });
    for (const QString &connection : all) {
        if (m_saved.contains(connection)) {
            continue;
        }
        m_saved.insert(connection, {});
        whenAnswered(m_tree.call(connection, savedInterface, u"GetSettings"_s), this,
                     [this, connection](const QDBusPendingCall &answer) {
                         const QDBusPendingReply<InterfaceMap> reply = answer;
                         if (!reply.isError() && m_saved.contains(connection)) {
                             m_saved.insert(connection, reply.value());
                             read();
                         }
                     });
    }
}

void Network::connectionUpdated()
{
    // The path is that of the signal, which only a slot with a context knows. All of them are few, and cheap to ask
    // again.
    const QStringList all = m_saved.keys();
    for (const QString &connection : all) {
        whenAnswered(m_tree.call(connection, savedInterface, u"GetSettings"_s), this,
                     [this, connection](const QDBusPendingCall &answer) {
                         const QDBusPendingReply<InterfaceMap> reply = answer;
                         if (!reply.isError() && m_saved.contains(connection) &&
                             m_saved.value(connection) != reply.value()) {
                             m_saved.insert(connection, reply.value());
                             read();
                         }
                     });
    }
}

bool Network::isEnabled() const
{
    return m_tree.value(managerPath, networkService, u"WirelessEnabled"_s).toBool();
}

void Network::setEnabled(bool enabled)
{
    whenAnswered(m_tree.set(managerPath, networkService, u"WirelessEnabled"_s, enabled), this,
                 [this](const QDBusPendingCall &answer) {
                     if (answer.isError()) {
                         Q_EMIT failed(QString(), isDenied(answer.error()) ? u"permission"_s : u"other"_s);
                     }
                     Q_EMIT changed(); // What was asked may not have happened.
                 });
}

bool Network::isOnline() const
{
    return m_tree.value(managerPath, networkService, u"Connectivity"_s).toUInt() == connectivityFull;
}

bool Network::needsEntry() const
{
    return m_tree.value(managerPath, networkService, u"Connectivity"_s).toUInt() == connectivityPortal;
}

QString Network::entryAddress() const
{
    const QUrl address(m_tree.value(managerPath, networkService, u"ConnectivityCheckUri"_s).toString(),
                       QUrl::StrictMode);
    const bool ofTheWeb = address.scheme() == "http"_L1 || address.scheme() == "https"_L1;
    return ofTheWeb && !address.host().isEmpty() ? address.toString(QUrl::FullyEncoded) : QString();
}

bool Network::isBlocked() const
{
    return m_tree.isAvailable() && !m_tree.value(managerPath, networkService, u"WirelessHardwareEnabled"_s).toBool();
}

QString Network::active() const
{
    return objectPath(m_tree.value(m_wifi, deviceInterface, u"ActiveConnection"_s));
}

QList<WifiNetwork> Network::list() const
{
    if (m_wifi.isEmpty() || !isEnabled()) {
        return {};
    }
    QMap<QString, WifiNetwork> all;
    QHash<QString, int> strengths;
    const QString inUse = objectPath(m_tree.value(m_wifi, wirelessInterface, u"ActiveAccessPoint"_s));
    for (const QString &point : m_tree.paths(accessPointInterface)) {
        const auto value = [this, &point](const QString &name) {
            return m_tree.value(point, accessPointInterface, name);
        };
        const QByteArray ssid = value(u"Ssid"_s).toByteArray();
        const QString id = identifier(ssid);
        const QString name = networkName(ssid);
        // One that does not say its name has nothing to show, and the one of this computer is of Hotspot.
        if (name.isEmpty() || ssid.count('\0') == ssid.size() || value(u"Mode"_s).toUInt() == ownNetwork) {
            continue;
        }
        const int strength = value(u"Strength"_s).toInt();
        if (point != inUse && (strengths.value(id, -1) >= strength)) {
            continue;
        }
        strengths[id] = point == inUse ? 101 : strength;
        WifiNetwork &network = all[id];
        network.id = id;
        network.name = name;
        network.level = signalLevel(strength);
        describeFrequency(value(u"Frequency"_s).toUInt(), network);
        describeSecurity({.flags = value(u"Flags"_s).toUInt(),
                          .wpa = value(u"WpaFlags"_s).toUInt(),
                          .rsn = value(u"RsnFlags"_s).toUInt()},
                         network);
    }
    for (const InterfaceMap &settings : m_saved) {
        const QVariantMap wireless = settings.value(wirelessGroup);
        const QByteArray ssid = wireless.value(u"ssid"_s).toByteArray();
        if (ssid.isEmpty() || wireless.value(u"mode"_s, u"infrastructure"_s) != u"infrastructure"_s) {
            continue;
        }
        const QString id = identifier(ssid);
        WifiNetwork &network = all[id];
        if (network.id.isEmpty()) {
            network.id = id;
            network.name = networkName(ssid);
            const QString management = settings.value(securityGroup).value(u"key-mgmt"_s).toString();
            network.security = management == "sae"_L1       ? u"WPA3"_s
                               : management == "wpa-psk"_L1 ? u"WPA2"_s
                               : management == "wpa-eap"_L1 ? u"802.1X"_s
                               : management == "none"_L1    ? u"WEP"_s
                                                            : QString();
            network.access = network.security.isEmpty() ? u"open"_s : u"password"_s;
        }
        describeSaved(settings, network);
    }
    if (const QString connection = objectPath(m_tree.value(active(), activeInterface, u"Connection"_s));
        !connection.isEmpty()) {
        const QString id = identifier(m_saved.value(connection).value(wirelessGroup).value(u"ssid"_s).toByteArray());
        if (all.contains(id)) {
            describeCurrent(all[id]);
        }
    }
    QList<WifiNetwork> sorted = all.values();
    std::ranges::sort(sorted, [](const WifiNetwork &a, const WifiNetwork &b) {
        const auto key = [](const WifiNetwork &one) { return std::tuple(!one.current, !one.saved, -one.level); };
        return key(a) != key(b) ? key(a) < key(b) : a.name.localeAwareCompare(b.name) < 0;
    });
    return sorted;
}

void Network::describeSaved(const InterfaceMap &settings, WifiNetwork &network) const
{
    const QVariantMap connection = settings.value(u"connection"_s);
    const QVariantMap wireless = settings.value(wirelessGroup);
    network.saved = true;
    network.hidden = wireless.value(u"hidden"_s).toBool();
    network.automatic = connection.value(u"autoconnect"_s, true).toBool();
    network.limited = connection.value(u"metered"_s).toUInt() == limitedYes;
    const QString address = chosenAddress(settings);
    network.privateAddress = !address.isEmpty() && address != "permanent"_L1 && address != "preserve"_L1;

    const QStringList servers = settings.value(u"ipv4"_s).value(u"dns-data"_s).toStringList();
    const auto known = std::ranges::find_if(
        nameServers, [&servers](const NameServers &one) { return servers == QStringList{one.four[0], one.four[1]}; });
    network.nameServer = servers.isEmpty() ? QString() : known == nameServers.end() ? u"other"_s : QString(known->id);
}

void Network::describeCurrent(WifiNetwork &network) const
{
    const uint state = m_tree.value(m_wifi, deviceInterface, u"State"_s).toUInt();
    if (state <= stateDisconnected || state > stateReady) {
        return;
    }
    network.current = true;
    if (state != stateReady) {
        network.step = state < stateNeedsSecrets ? u"connecting"_s
                       : state < stateAddress    ? u"checking"_s
                                                 : u"address"_s;
        return;
    }
    network.rate = m_tree.value(m_wifi, wirelessInterface, u"Bitrate"_s).toInt() / 1000;
    network.address = address(m_wifi, &network.gateway);
    network.hardwareAddress = m_tree.value(m_wifi, deviceInterface, u"HwAddress"_s).toString();
    if (m_tree.value(m_wifi, deviceInterface, u"Metered"_s).toUInt() == limitedGuess) {
        network.limited = true;
    }
    const QString permanent = m_tree.value(m_wifi, wirelessInterface, u"PermHwAddress"_s).toString();
    if (!permanent.isEmpty()) {
        const bool isPrivate = network.hardwareAddress != permanent;
        if (chosenAddress(m_saved.value(savedPath(network.id))).isEmpty()) {
            network.privateAddress = isPrivate; // The system chose it.
        }
        network.addressWaits = network.privateAddress != isPrivate;
    }
}

QString Network::address(const QString &device, QString *gateway) const
{
    const QString configuration = objectPath(m_tree.value(device, deviceInterface, u"Ip4Config"_s));
    if (gateway != nullptr) {
        *gateway = m_tree.value(configuration, addressInterface, u"Gateway"_s).toString();
    }
    const auto all = qdbus_cast<QList<QVariantMap>>(m_tree.value(configuration, addressInterface, u"AddressData"_s));
    return all.isEmpty() ? QString() : all.first().value(u"address"_s).toString();
}

WifiNetwork Network::current() const
{
    const QList<WifiNetwork> &all = m_networks.items();
    return !all.isEmpty() && all.first().current ? all.first() : WifiNetwork();
}

WifiNetwork Network::network(const QString &id) const
{
    const auto known = std::ranges::find(m_networks.items(), id, &WifiNetwork::id);
    return known == m_networks.items().end() ? WifiNetwork() : *known;
}

QString Network::cable() const
{
    const uint state = m_tree.value(m_wired, deviceInterface, u"State"_s).toUInt();
    return m_wired.isEmpty()           ? QString()
           : state == stateReady       ? u"connected"_s
           : state > stateDisconnected ? u"connecting"_s
                                       : u"unplugged"_s;
}

int Network::cableRate() const
{
    return m_tree.value(m_wired, wiredInterface, u"Speed"_s).toInt();
}

QString Network::cableAddress() const
{
    return address(m_wired);
}

QString Network::savedPath(const QString &id) const
{
    // The one that was used last, when another program saved the same network twice.
    QString found;
    qulonglong last = 0;
    for (const auto &[connection, settings] : m_saved.asKeyValueRange()) {
        const qulonglong used = settings.value(u"connection"_s).value(u"timestamp"_s).toULongLong();
        if (identifier(settings.value(wirelessGroup).value(u"ssid"_s).toByteArray()) == id &&
            (found.isEmpty() || used > last)) {
            found = connection;
            last = used;
        }
    }
    return found;
}

QString Network::accessPoint(const QString &id) const
{
    QString found;
    int strongest = -1;
    for (const QString &point : m_tree.paths(accessPointInterface)) {
        const int strength = m_tree.value(point, accessPointInterface, u"Strength"_s).toInt();
        if (strength > strongest &&
            identifier(m_tree.value(point, accessPointInterface, u"Ssid"_s).toByteArray()) == id) {
            found = point;
            strongest = strength;
        }
    }
    return found;
}

void Network::begin(const QString &id, const QString &name)
{
    // What was made for another one that did not end does not stay.
    const QString mine = m_attempt.id == id ? m_attempt.connection : QString();
    if (mine.isEmpty()) {
        fail(QString());
    }
    m_attempt = {.id = id, .name = name, .connection = mine, .number = ++m_attempts, .running = true};
}

void Network::join(const QString &id)
{
    const WifiNetwork chosen = network(id);
    if (chosen.id.isEmpty() || chosen.current || (chosen.access == "other"_L1 && !chosen.saved)) {
        return;
    }
    if (!chosen.saved) {
        add(id, false);
        return;
    }
    begin(id, chosen.name);
    whenAnswered(m_tree.call(managerPath, networkService, u"ActivateConnection"_s,
                             {pathValue(savedPath(id)), pathValue(m_wifi), pathValue(accessPoint(id))}),
                 this, [this, number = m_attempt.number](const QDBusPendingCall &answer) {
                     if (answer.isError() && m_attempt.number == number) {
                         fail(isDenied(answer.error()) ? u"permission"_s : u"other"_s);
                     }
                 });
}

// NetworkManager asks for the password by itself, because there is none in what it gets.
void Network::add(const QString &id, bool hidden)
{
    const QString point = accessPoint(id);
    const QByteArray ssid = QByteArray::fromHex(id.toLatin1());
    begin(id, networkName(ssid));
    const auto number = [this, &point](const QString &name) {
        return m_tree.value(point, accessPointInterface, name).toUInt();
    };
    InterfaceMap settings;
    settings[u"connection"_s] = {{u"id"_s, m_attempt.name}, {u"type"_s, QString(wirelessGroup)}};
    if (const QStringList permissions = onlyForMe(); !permissions.isEmpty()) {
        settings[u"connection"_s].insert(u"permissions"_s, permissions);
    }
    settings[wirelessGroup] = {
        {u"ssid"_s, ssid}, {u"mode"_s, u"infrastructure"_s}, {u"assigned-mac-address"_s, u"stable-ssid"_s}};
    if (hidden) {
        settings[wirelessGroup].insert(u"hidden"_s, true);
    }
    const QString management =
        keyManagement({.flags = number(u"Flags"_s), .wpa = number(u"WpaFlags"_s), .rsn = number(u"RsnFlags"_s)});
    if (!management.isEmpty()) {
        settings[securityGroup] = {{u"key-mgmt"_s, management}};
    }
    whenAnswered(m_tree.call(managerPath, networkService, u"AddAndActivateConnection2"_s,
                             {QVariant::fromValue(settings), pathValue(m_wifi), pathValue(point), QVariantMap()}),
                 this, [this, number = m_attempt.number](const QDBusPendingCall &answer) {
                     const QDBusPendingReply<QDBusObjectPath, QDBusObjectPath, QVariantMap> reply = answer;
                     const bool isCurrent = m_attempt.running && m_attempt.number == number;
                     if (reply.isError()) {
                         if (isCurrent) {
                             fail(isDenied(reply.error()) ? u"permission"_s : u"other"_s);
                         }
                         return;
                     }
                     const QString connection = reply.argumentAt<0>().path();
                     if (isCurrent) {
                         m_attempt.connection = connection;
                     } else {
                         (void)m_tree.call(connection, savedInterface, u"Delete"_s);
                     }
                 });
}

void Network::joinHidden(const QString &name)
{
    const QByteArray ssid = name.trimmed().toUtf8();
    if (ssid.isEmpty() || m_wifi.isEmpty()) {
        return;
    }
    // It answers when it is called by its name, and then says what it needs.
    m_wanted = ssid;
    scan();
}

void Network::scan()
{
    if (m_wifi.isEmpty() || !isEnabled() || (m_scan.isActive() && m_wanted.isEmpty())) {
        return;
    }
    QVariantMap options;
    if (!m_wanted.isEmpty()) {
        options.insert(u"ssids"_s, QVariant::fromValue(QByteArrayList{m_wanted}));
    }
    m_lastScan = m_tree.value(m_wifi, wirelessInterface, u"LastScan"_s).toLongLong();
    m_scan.start();
    Q_EMIT changed();
    whenAnswered(m_tree.call(m_wifi, wirelessInterface, u"RequestScan"_s, {options}), this,
                 [this](const QDBusPendingCall &answer) {
                     // It refuses one that comes right after another. What it found then is still good.
                     if (answer.isError()) {
                         finishScan();
                     }
                 });
}

void Network::finishScan()
{
    m_scan.stop();
    if (const QByteArray wanted = std::exchange(m_wanted, {}); !wanted.isEmpty()) {
        const QString id = identifier(wanted);
        if (network(id).saved) {
            join(id);
        } else if (!accessPoint(id).isEmpty()) {
            add(id, true);
        } else {
            Q_EMIT failed(networkName(wanted), u"away"_s);
        }
    }
    Q_EMIT changed();
}

void Network::leave()
{
    if (const QString connection = active(); !connection.isEmpty()) {
        m_attempt.running = false;
        (void)m_tree.call(managerPath, networkService, u"DeactivateConnection"_s, {pathValue(connection)});
        if (!m_attempt.connection.isEmpty()) {
            fail(QString());
        }
    }
}

void Network::forget(const QString &id)
{
    const QString name = network(id).name;
    for (const auto &[connection, settings] : m_saved.asKeyValueRange()) {
        if (identifier(settings.value(wirelessGroup).value(u"ssid"_s).toByteArray()) != id) {
            continue;
        }
        whenAnswered(m_tree.call(connection, savedInterface, u"Delete"_s), this,
                     [this, name](const QDBusPendingCall &answer) {
                         if (answer.isError()) {
                             Q_EMIT failed(name, isDenied(answer.error()) ? u"permission"_s : u"other"_s);
                         }
                     });
    }
}

void Network::deviceStateChanged(uint state, uint /*previous*/, uint reason)
{
    // A cable or a virtual network that comes and goes meanwhile says nothing about this one.
    if (!m_attempt.running || message().path() != m_wifi) {
        return;
    }
    if (state > stateDisconnected && state < stateReady) {
        m_attempt.begun = m_attempt.begun || isOnAttempt();
    } else if (state == stateReady && isOnAttempt()) {
        const QString name = m_attempt.name;
        m_attempt = {};
        Q_EMIT joined(name);
    } else if (state == stateFailed) {
        fail(reason == reasonNoSecrets                       ? QString()
             : reason == reasonNotFound                      ? u"away"_s
             : std::ranges::contains(addressReasons, reason) ? u"address"_s
                                                             : u"other"_s);
    } else if (state <= stateUnavailable || state == stateReady || (state == stateDisconnected && m_attempt.begun)) {
        // Without the radio, or because another program chose something else meanwhile.
        fail(QString());
    }
}

bool Network::isOnAttempt() const
{
    const QString connection = objectPath(m_tree.value(active(), activeInterface, u"Connection"_s));
    return !connection.isEmpty() &&
           connection == (m_attempt.connection.isEmpty() ? savedPath(m_attempt.id) : m_attempt.connection);
}

void Network::fail(const QString &reason)
{
    const Attempt attempt = std::exchange(m_attempt, {});
    if (!attempt.connection.isEmpty()) {
        (void)m_tree.call(attempt.connection, savedInterface, u"Delete"_s);
    }
    if (!reason.isEmpty()) {
        Q_EMIT failed(attempt.name, reason);
    }
}

void Network::change(const QString &id, const std::function<void(InterfaceMap &)> &edit)
{
    const QString connection = savedPath(id);
    InterfaceMap settings = m_saved.value(connection);
    if (settings.isEmpty()) {
        return;
    }
    edit(settings);
    const QString name = network(id).name;
    whenAnswered(
        m_tree.call(connection, savedInterface, u"Update2"_s, {QVariant::fromValue(settings), toDisk, QVariantMap()}),
        this, [this, id, name](const QDBusPendingCall &answer) {
            if (answer.isError()) {
                Q_EMIT failed(name, isDenied(answer.error()) ? u"permission"_s : u"other"_s);
                Q_EMIT changed();
            } else if (current().id == id) {
                // So that it also counts for the connection of now.
                (void)m_tree.call(m_wifi, deviceInterface, u"Reapply"_s,
                                  {QVariant::fromValue(InterfaceMap()), qulonglong(0), uint(0)});
            }
        });
}

void Network::setAutomatic(const QString &id, bool automatic)
{
    change(id, [automatic](InterfaceMap &settings) { settings[u"connection"_s].insert(u"autoconnect"_s, automatic); });
}

void Network::setLimited(const QString &id, bool limited)
{
    change(id, [limited](InterfaceMap &settings) {
        settings[u"connection"_s].insert(u"metered"_s, static_cast<int>(limited ? limitedYes : limitedNo));
    });
}

void Network::setPrivateAddress(const QString &id, bool isPrivate)
{
    change(id, [isPrivate](InterfaceMap &settings) {
        QVariantMap &wireless = settings[wirelessGroup];
        wireless.remove(u"cloned-mac-address"_s); // The same, in its older form.
        wireless.insert(u"assigned-mac-address"_s, isPrivate ? u"stable-ssid"_s : u"permanent"_s);
    });
}

void Network::setNameServer(const QString &id, const QString &server)
{
    const auto known = std::ranges::find(nameServers, server, &NameServers::id);
    change(id, [known](InterfaceMap &settings) {
        const auto set = [known, &settings](const QString &group, const auto &servers) {
            QVariantMap &values = settings[group];
            values.remove(u"dns"_s); // The same, in its older form.
            values.remove(u"dns-data"_s);
            values.insert(u"ignore-auto-dns"_s, known != nameServers.end());
            // The service refuses all of it when there are servers for something that is not used.
            if (known != nameServers.end() && !QStringList{u"disabled"_s, u"ignore"_s, u"link-local"_s}.contains(
                                                  values.value(u"method"_s).toString())) {
                values.insert(u"dns-data"_s, QStringList{servers[0], servers[1]});
            }
            if (!values.contains(u"method"_s)) {
                values.insert(u"method"_s, u"auto"_s);
            }
        };
        const NameServers &chosen = known == nameServers.end() ? nameServers.front() : *known;
        set(u"ipv4"_s, chosen.four);
        set(u"ipv6"_s, chosen.six);
    });
}
} // namespace Orla
