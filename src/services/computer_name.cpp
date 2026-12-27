#include "computer_name.h"

#include "pending_call.h"
#include "power_actions.h"

#include <QDBusMessage>
#include <QLoggingCategory>
#include <QQmlEngine>
#include <QSysInfo>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcComputer, "orla.computer")

namespace Orla
{
namespace
{
constexpr auto hostInterface = "org.freedesktop.hostname1"_L1;
constexpr auto path = "/org/freedesktop/hostname1"_L1;
constexpr int asking = 5 * 60'000; // Milliseconds, while somebody proves that they manage the computer.
} // namespace

ComputerName::ComputerName(const QDBusConnection &bus, bool allowed, QObject *parent)
    : QObject(parent), m_bus(bus), m_host(bus, hostInterface, path, {hostInterface}), m_allowed(allowed)
{
    connect(&m_host, &BusObject::changed, this, &ComputerName::learn);
}

ComputerName *ComputerName::create(QQmlEngine *engine, QJSEngine *)
{
    return new ComputerName(QDBusConnection::systemBus(), PowerActions::isAllowed(), engine);
}

void ComputerName::learn()
{
    if (!m_host.isAvailable()) {
        return;
    }
    const QString name = m_host.value(hostInterface, u"PrettyHostname"_s).toString().simplified();
    if (!std::exchange(m_known, true) || name != m_name) {
        m_name = name;
        Q_EMIT changed();
    }
}

QString ComputerName::name() const
{
    return m_name.isEmpty() ? QSysInfo::machineHostName() : m_name;
}

void ComputerName::change(const QString &name)
{
    const QString next = name.simplified().left(longest);
    if (!isAvailable() || next == this->name()) {
        Q_EMIT changed();
        return;
    }
    QDBusMessage message = QDBusMessage::createMethodCall(hostInterface, path, hostInterface, u"SetPrettyHostname"_s);
    message << next << true; // It may ask the person who they are.
    message.setInteractiveAuthorizationAllowed(true);
    whenAnswered(m_bus.asyncCall(message, asking), this, [this](const QDBusPendingCall &answer) {
        if (answer.isError()) {
            qCWarning(lcComputer) << "The name was refused:" << answer.error().name();
            Q_EMIT refused();
            Q_EMIT changed(); // So that the field shows again what there is.
        }
    });
}
} // namespace Orla
