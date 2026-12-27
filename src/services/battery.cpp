#include "battery.h"

#include <QQmlEngine>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto deviceInterface = "org.freedesktop.UPower.Device"_L1;

// Of UpDeviceState and UpDeviceKind.
enum State : quint8 { Charging = 1, FullyCharged = 4, PendingCharge = 5 };
enum Kind : quint8 { ComputerBattery = 2, Ups = 3 };

constexpr qlonglong longestTime = qlonglong{48} * 60; // Minutes. Beyond it, it is a guess of the first moments.
} // namespace

// UPower joins the batteries of the computer in this one.
Battery::Battery(const QDBusConnection &bus, QObject *parent)
    : QObject(parent),
      m_device(bus, u"org.freedesktop.UPower"_s, u"/org/freedesktop/UPower/devices/DisplayDevice"_s, {deviceInterface})
{
    connect(&m_device, &BusObject::changed, this, &Battery::read);
}

Battery *Battery::create(QQmlEngine *engine, QJSEngine *)
{
    return new Battery(QDBusConnection::systemBus(), engine);
}

void Battery::read()
{
    const auto value = [this](const QString &name) { return m_device.value(deviceInterface, name); };
    const uint kind = value(u"Type"_s).toUInt();
    Values next{.present = value(u"IsPresent"_s).toBool() && (kind == ComputerBattery || kind == Ups)};
    if (next.present) {
        const uint state = value(u"State"_s).toUInt();
        next.percent = std::clamp(static_cast<int>(std::lround(value(u"Percentage"_s).toDouble())), 0, 100);
        next.full = state == FullyCharged;
        next.charging = next.full || state == Charging || state == PendingCharge;
        const qlonglong seconds = value(next.charging ? u"TimeToFull"_s : u"TimeToEmpty"_s).toLongLong();
        if (const qlonglong minutes = seconds / 60; !next.full && minutes > 0 && minutes <= longestTime) {
            next.minutes = static_cast<int>(minutes);
        }
    }
    if (next != m_values) {
        m_values = next;
        Q_EMIT changed();
    }
}
} // namespace Orla
