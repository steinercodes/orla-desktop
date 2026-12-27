#include "bluetooth.h"

#include "pending_call.h"
#include "radio_block.h"

#include <QQmlEngine>

#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto service = "org.bluez"_L1;
constexpr auto adapterInterface = "org.bluez.Adapter1"_L1;
constexpr auto deviceInterface = "org.bluez.Device1"_L1;
constexpr auto batteryInterface = "org.bluez.Battery1"_L1;
constexpr int longestSearch = 30'000; // Milliseconds.
// The person may have to find the other device and write a code in it.
constexpr int patience = 90'000;
constexpr qsizetype longestName = 24; // The limit of the prototype.

QString kindOf(const QString &icon)
{
    struct Kind {
        QLatin1StringView icon;
        QLatin1StringView kind;
    };
    constexpr std::array<Kind, 9> kinds = {{
        {"audio-headset"_L1, "headphones"_L1},
        {"audio-headphones"_L1, "headphones"_L1},
        {"audio-card"_L1, "speaker"_L1},
        {"input-mouse"_L1, "mouse"_L1},
        {"input-tablet"_L1, "mouse"_L1},
        {"input-keyboard"_L1, "keyboard"_L1},
        {"input-gaming"_L1, "game"_L1},
        {"phone"_L1, "phone"_L1},
        {"computer"_L1, "computer"_L1},
    }};
    const auto known = std::ranges::find(kinds, icon, &Kind::icon);
    return known == kinds.end() ? u"other"_s : QString(known->kind);
}
} // namespace

Bluetooth::Bluetooth(const QDBusConnection &bus, QObject *parent, std::function<bool()> unblock)
    : QObject(parent), m_tree(bus, service, u"/"_s), m_unblock(std::move(unblock))
{
    m_search.setSingleShot(true);
    m_search.setInterval(longestSearch);
    connect(&m_search, &QTimer::timeout, this, &Bluetooth::stopSearch);
    connect(&m_tree, &ObjectTree::changed, this, &Bluetooth::read);
}

Bluetooth *Bluetooth::create(QQmlEngine *engine, QJSEngine *)
{
    // With invented services the real radio stays as it is.
    const bool invented = qEnvironmentVariable("ORLA_SERVICE_MODE") == "mock"_L1;
    return new Bluetooth(
        QDBusConnection::systemBus(), engine, invented ? std::function<bool()>() : [] { return unblockBluetooth(); });
}

void Bluetooth::read()
{
    const QStringList adapters = m_tree.paths(adapterInterface);
    m_adapter = adapters.value(0);
    for (const QString &adapter : adapters) {
        if (m_tree.value(adapter, adapterInterface, u"Powered"_s).toBool()) {
            m_adapter = adapter;
            break;
        }
    }
    if (m_waitsForUnblock && !isBlocked()) {
        m_waitsForUnblock = false;
        setAdapter(u"Powered"_s, true);
    }
    if (!isEnabled()) {
        m_search.stop();
        m_found.clear();
        m_steps.clear();
    }
    m_devices.setItems(list());
    Q_EMIT changed();
}

QList<BluetoothDevice> Bluetooth::list()
{
    QList<BluetoothDevice> all;
    if (!isEnabled()) {
        return all;
    }
    for (const QString &path : m_tree.paths(deviceInterface)) {
        const auto value = [this, &path](const QString &name) { return m_tree.value(path, deviceInterface, name); };
        const bool saved = value(u"Paired"_s).toBool();
        if (!path.startsWith(m_adapter + u'/')) {
            continue;
        }
        if (isSearching() && value(u"RSSI"_s).isValid()) {
            m_found.insert(path);
        }
        // Without a name it is only a number, and the street is full of them.
        if (!saved && (!m_found.contains(path) || value(u"Name"_s).toString().isEmpty())) {
            continue;
        }
        const QVariant battery = m_tree.value(path, batteryInterface, u"Percentage"_s);
        all.append({.id = path,
                    .address = value(u"Address"_s).toString(),
                    .name = value(u"Alias"_s).toString().simplified(),
                    .kind = kindOf(value(u"Icon"_s).toString()),
                    .saved = saved,
                    .connected = value(u"Connected"_s).toBool(),
                    .step = m_steps.value(path),
                    .battery = battery.isValid() ? battery.toInt() : -1});
    }
    std::ranges::sort(all, [](const BluetoothDevice &a, const BluetoothDevice &b) {
        const auto key = [](const BluetoothDevice &one) { return std::pair(!one.saved, !one.connected); };
        return key(a) != key(b) ? key(a) < key(b) : a.name.localeAwareCompare(b.name) < 0;
    });
    return all;
}

bool Bluetooth::isEnabled() const
{
    return m_tree.value(m_adapter, adapterInterface, u"Powered"_s).toBool();
}

bool Bluetooth::isBlocked() const
{
    return m_tree.value(m_adapter, adapterInterface, u"PowerState"_s).toString() == "off-blocked"_L1;
}

bool Bluetooth::isVisible() const
{
    return m_tree.value(m_adapter, adapterInterface, u"Discoverable"_s).toBool();
}

QString Bluetooth::name() const
{
    return m_tree.value(m_adapter, adapterInterface, u"Alias"_s).toString();
}

void Bluetooth::setAdapter(const QString &property, const QVariant &value)
{
    if (m_adapter.isEmpty()) {
        return;
    }
    whenAnswered(m_tree.set(m_adapter, adapterInterface, property, value), this,
                 [this](const QDBusPendingCall &answer) {
                     if (answer.isError()) {
                         fail(QString(), answer.error());
                     }
                     Q_EMIT changed(); // What was asked may not have happened.
                 });
}

void Bluetooth::setEnabled(bool enabled)
{
    m_waitsForUnblock = false;
    if (enabled && isBlocked()) {
        // BlueZ says when it notices.
        m_waitsForUnblock = m_unblock && m_unblock();
        if (!m_waitsForUnblock) {
            Q_EMIT failed(QString(), u"blocked"_s);
            Q_EMIT changed();
        }
        return;
    }
    setAdapter(u"Powered"_s, enabled);
}

void Bluetooth::setVisible(bool visible)
{
    // Until the person turns it off, and not for three minutes, because that is what the switch says.
    if (visible) {
        setAdapter(u"DiscoverableTimeout"_s, uint(0));
    }
    setAdapter(u"Discoverable"_s, visible);
}

int Bluetooth::connectedCount() const
{
    return static_cast<int>(std::ranges::count(m_devices.items(), true, &BluetoothDevice::connected));
}

BluetoothDevice Bluetooth::connected() const
{
    const auto first = std::ranges::find(m_devices.items(), true, &BluetoothDevice::connected);
    return first == m_devices.items().end() ? BluetoothDevice() : *first;
}

BluetoothDevice Bluetooth::device(const QString &id) const
{
    const auto known = std::ranges::find(m_devices.items(), id, &BluetoothDevice::id);
    return known == m_devices.items().end() ? BluetoothDevice() : *known;
}

void Bluetooth::search()
{
    if (!isEnabled() || isSearching()) {
        return;
    }
    m_found.clear();
    m_search.start();
    read();
    whenAnswered(m_tree.call(m_adapter, adapterInterface, u"StartDiscovery"_s), this,
                 [this](const QDBusPendingCall &answer) {
                     if (answer.isError() && isSearching()) {
                         m_search.stop();
                         fail(QString(), answer.error());
                         Q_EMIT changed();
                     }
                 });
}

void Bluetooth::stopSearch()
{
    m_search.stop();
    if (isEnabled()) {
        // An error only says that it had ended.
        (void)m_tree.call(m_adapter, adapterInterface, u"StopDiscovery"_s);
    }
    Q_EMIT changed();
}

void Bluetooth::connectTo(const QString &id)
{
    const BluetoothDevice chosen = device(id);
    if (chosen.id.isEmpty() || chosen.connected || !chosen.step.isEmpty()) {
        return;
    }
    if (chosen.saved) {
        link(id);
        return;
    }
    // Both at the same time make each other slow.
    stopSearch();
    m_steps.insert(id, u"pairing"_s);
    read();
    whenAnswered(m_tree.call(id, deviceInterface, u"Pair"_s, {}, patience), this,
                 [this, id](const QDBusPendingCall &answer) {
                     if (answer.isError()) {
                         fail(id, answer.error());
                         return;
                     }
                     // So that it may come back by itself.
                     (void)m_tree.set(id, deviceInterface, u"Trusted"_s, true);
                     link(id);
                 });
}

void Bluetooth::link(const QString &id)
{
    m_steps.insert(id, u"connecting"_s);
    read();
    whenAnswered(m_tree.call(id, deviceInterface, u"Connect"_s, {}, patience), this,
                 [this, id](const QDBusPendingCall &answer) {
                     if (answer.isError()) {
                         fail(id, answer.error());
                         return;
                     }
                     if (m_steps.remove(id) > 0) {
                         read();
                         Q_EMIT joined(device(id).name);
                     }
                 });
}

void Bluetooth::fail(const QString &id, const QDBusError &error)
{
    // The person gave up, or it is not there any more.
    if (!id.isEmpty() && m_steps.remove(id) == 0) {
        return;
    }
    read();
    const QString name = error.name();
    const auto is = [&name](QLatin1StringView end) { return name == "org.bluez.Error."_L1 + end; };
    if (is("AuthenticationCanceled"_L1)) {
        return;
    }
    Q_EMIT failed(device(id).name, is("AuthenticationRejected"_L1) || is("AuthenticationFailed"_L1) ? u"refused"_s
                                   : is("Blocked"_L1)                                               ? u"blocked"_s
                                   : is("AuthenticationTimeout"_L1) || is("ConnectionAttemptFailed"_L1) ||
                                           is("NotAvailable"_L1) || error.message().contains("page-timeout"_L1) ||
                                           error.message().contains("host-down"_L1)
                                       ? u"away"_s
                                       : u"other"_s);
}

void Bluetooth::disconnectFrom(const QString &id)
{
    // It also ends an attempt.
    const bool pairing = m_steps.value(id) == "pairing"_L1;
    if (m_steps.remove(id) > 0) {
        read();
    }
    const BluetoothDevice before = device(id);
    whenAnswered(m_tree.call(id, deviceInterface, pairing ? u"CancelPairing"_s : u"Disconnect"_s), this,
                 [this, before](const QDBusPendingCall &answer) {
                     if (before.connected && !answer.isError()) {
                         Q_EMIT left(before.name);
                     }
                 });
}

void Bluetooth::forget(const QString &id)
{
    if (device(id).id.isEmpty()) {
        return;
    }
    m_steps.remove(id);
    m_found.remove(id);
    (void)m_tree.call(m_adapter, adapterInterface, u"RemoveDevice"_s, {QVariant::fromValue(QDBusObjectPath(id))});
}

void Bluetooth::rename(const QString &id, const QString &name)
{
    // Without a name, it goes back to the one that the device says.
    (void)m_tree.set(id, deviceInterface, u"Alias"_s, name.simplified().left(longestName));
}
} // namespace Orla
