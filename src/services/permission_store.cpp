#include "permission_store.h"

#include "pending_call.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QLoggingCategory>
#include <QVariant>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcStore, "orla.permissions")

namespace Orla
{
namespace
{
constexpr auto service = "org.freedesktop.impl.portal.PermissionStore"_L1;
constexpr auto path = "/org/freedesktop/impl/portal/PermissionStore"_L1;
constexpr int patience = 5000; // Milliseconds.

QDBusMessage callOf(const QString &method, const QVariantList &arguments)
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, service, method);
    message.setArguments(arguments);
    return message;
}

StoredPermissions permissionsOf(const QVariant &value)
{
    const auto argument = value.value<QDBusArgument>();
    return argument.currentSignature() == "a{sas}"_L1 ? qdbus_cast<StoredPermissions>(argument) : StoredPermissions();
}
} // namespace

PermissionStore::PermissionStore(const QDBusConnection &bus, QObject *parent)
    : QObject(parent), m_bus(bus), m_watcher(service, bus, QDBusServiceWatcher::WatchForRegistration)
{
    connect(&m_watcher, &QDBusServiceWatcher::serviceRegistered, this, &PermissionStore::appeared);
    // Its last argument has the permissions, but the others read them when they need them.
    m_bus.connect(service, path, service, u"Changed"_s, this, SLOT(noteChange(QString, QString)));
}

void PermissionStore::read(const QString &table, const QString &id,
                           const std::function<void(const StoredPermissions &, bool)> &work)
{
    whenAnswered(m_bus.asyncCall(callOf(u"Lookup"_s, {table, id}), patience), this,
                 [work](const QDBusPendingCall &answer) {
                     if (!answer.isError()) {
                         work(permissionsOf(answer.reply().arguments().value(0)), true);
                         return;
                     }
                     // The store itself has an error of its own for what is not there.
                     work({}, answer.error().name().startsWith("org.freedesktop.portal.Error"_L1));
                 });
}

void PermissionStore::write(const QString &table, const QString &id, const QString &application,
                            const QStringList &permissions, const std::function<void()> &work)
{
    send(u"SetPermission"_s, {table, true, id, application, permissions}, work);
}

void PermissionStore::forget(const QString &table, const QString &id, const QString &application,
                             const std::function<void()> &work)
{
    send(u"DeletePermission"_s, {table, id, application}, work);
}

void PermissionStore::send(const QString &method, const QVariantList &arguments, const std::function<void()> &work)
{
    whenAnswered(m_bus.asyncCall(callOf(method, arguments), patience), this,
                 [method, work](const QDBusPendingCall &answer) {
                     if (answer.isError()) {
                         qCWarning(lcStore) << method << "was refused:" << answer.error().name();
                     }
                     if (work) {
                         work();
                     }
                 });
}

void PermissionStore::noteChange(const QString &table, const QString &id)
{
    Q_EMIT changed(table, id);
}
} // namespace Orla
