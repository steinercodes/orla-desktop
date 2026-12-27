#pragma once

#include <QDBusConnection>
#include <QDBusServiceWatcher>
#include <QMap>
#include <QObject>
#include <QStringList>

#include <functional>

namespace Orla
{
// By application. The one without a name stands for all those that the portal service cannot identify.
using StoredPermissions = QMap<QString, QStringList>;

// Where the portal service keeps what the person answered. It is the same for every desktop of the account.
class PermissionStore : public QObject
{
    Q_OBJECT

public:
    explicit PermissionStore(const QDBusConnection &bus, QObject *parent = nullptr);

    // "reachable" is false when there is no store. What was never written has no permissions.
    void read(const QString &table, const QString &id,
              const std::function<void(const StoredPermissions &permissions, bool reachable)> &work);
    // The work comes after the store has done it, or has refused it.
    void write(const QString &table, const QString &id, const QString &application, const QStringList &permissions,
               const std::function<void()> &work = {});
    // The application is asked again the next time.
    void forget(const QString &table, const QString &id, const QString &application,
                const std::function<void()> &work = {});

Q_SIGNALS:
    // There is a store from now on.
    void appeared();
    void changed(const QString &table, const QString &id);

private Q_SLOTS:
    void noteChange(const QString &table, const QString &id);

private:
    void send(const QString &method, const QVariantList &arguments, const std::function<void()> &work);

    QDBusConnection m_bus;
    QDBusServiceWatcher m_watcher;
};
} // namespace Orla
