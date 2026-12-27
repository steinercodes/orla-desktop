#include "bus_object.h"

#include "pending_call.h"

#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto propertiesInterface = "org.freedesktop.DBus.Properties"_L1;
} // namespace

BusObject::BusObject(const QDBusConnection &bus, QString service, QString path, QStringList interfaces, QObject *parent)
    : QObject(parent), m_bus(bus), m_service(std::move(service)), m_path(std::move(path)),
      m_interfaces(std::move(interfaces))
{
    auto *watcher = new QDBusServiceWatcher(m_service, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) {
                leave();
                if (!owner.isEmpty()) {
                    ask();
                }
            });
    // Before the question, so that no change in between gets lost.
    m_bus.connect(m_service, m_path, propertiesInterface, u"PropertiesChanged"_s, this,
                  SLOT(propertiesChanged(QString, QVariantMap, QStringList)));
    if (m_bus.isConnected()) {
        ask();
    }
}

void BusObject::ask()
{
    ++m_question;
    for (const QString &interface : std::as_const(m_interfaces)) {
        ask(interface);
    }
}

void BusObject::ask(const QString &interface)
{
    // This one starts the service, which another desktop may have left for whoever needs it.
    QDBusMessage message = QDBusMessage::createMethodCall(m_service, m_path, propertiesInterface, u"GetAll"_s);
    message << interface;
    whenAnswered(m_bus.asyncCall(message, patience), this,
                 [this, interface, question = m_question](const QDBusPendingCall &answer) {
                     const QDBusPendingReply<QVariantMap> reply = answer;
                     if (question != m_question) {
                         return;
                     }
                     if (reply.isError()) {
                         if (wasSilent(answer)) {
                             QTimer::singleShot(pauseAfterSilence, this, [this, interface, question] {
                                 if (question == m_question) {
                                     ask(interface);
                                 }
                             });
                         }
                         return;
                     }
                     m_values.insert(interface, reply.value());
                     // Half of an object says things that are not true.
                     m_available = m_values.size() == m_interfaces.size();
                     if (m_available) {
                         Q_EMIT changed();
                     }
                 });
}

void BusObject::leave()
{
    ++m_question;
    m_values.clear();
    if (std::exchange(m_available, false)) {
        Q_EMIT changed();
    }
}

QVariant BusObject::value(const QString &interface, const QString &name) const
{
    return m_available ? m_values.value(interface).value(name) : QVariant();
}

QDBusPendingCall BusObject::call(const QString &interface, const QString &method, const QVariantList &arguments,
                                 int milliseconds) const
{
    QDBusMessage message = QDBusMessage::createMethodCall(m_service, m_path, interface, method);
    message.setArguments(arguments);
    message.setAutoStartService(false);
    return m_bus.asyncCall(message, milliseconds);
}

QDBusPendingCall BusObject::set(const QString &interface, const QString &name, const QVariant &value) const
{
    return call(propertiesInterface, u"Set"_s, {interface, name, QVariant::fromValue(QDBusVariant(value))});
}

void BusObject::propertiesChanged(const QString &interface, const QVariantMap &values, const QStringList &invalidated)
{
    const auto known = m_values.find(interface);
    if (known == m_values.end()) {
        return;
    }
    known->insert(values);
    if (!invalidated.isEmpty()) {
        ask(interface);
    }
    if (m_available) {
        Q_EMIT changed();
    }
}
} // namespace Orla
