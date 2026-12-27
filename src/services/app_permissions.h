#pragma once

#include "permission_store.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// Something that the person allowed or refused to an application, and that the portal service remembers.
struct AppPermission {
    Q_GADGET
    QML_VALUE_TYPE(appPermission)
    Q_PROPERTY(QString kind MEMBER kind)
    Q_PROPERTY(QString application MEMBER application)
    Q_PROPERTY(bool allowed MEMBER allowed)

public:
    QString kind{};        // "screenshot", "camera", "location", "notifications", "inhibit" or "gamemode".
    QString application{}; // The id of its desktop entry, without ".desktop". Empty for all of the unidentified ones.
    bool allowed = false;

    bool operator==(const AppPermission &) const = default;
};

// The permissions of the applications that only reach the computer through the portals.
class AppPermissions : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Somebody looks at them. The store is only asked then.
    Q_PROPERTY(bool watching READ isWatching WRITE setWatching NOTIFY watchingChanged)
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    // By kind, and then by application.
    Q_PROPERTY(QList<Orla::AppPermission> all READ all NOTIFY changed)

public:
    static constexpr qsizetype most = 200; // Of each kind.

    explicit AppPermissions(const QDBusConnection &bus, QObject *parent = nullptr);
    static AppPermissions *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isWatching() const
    {
        return m_watching;
    }
    void setWatching(bool watching);
    [[nodiscard]] bool isAvailable() const
    {
        return m_available;
    }
    [[nodiscard]] QList<AppPermission> all() const;

    // The application is asked again the next time.
    Q_INVOKABLE void withdraw(const QString &kind, const QString &application);

Q_SIGNALS:
    void changed();
    void watchingChanged();

private:
    void readAll();
    void read(const QString &kind);

    PermissionStore m_store;
    QMap<QString, QList<AppPermission>> m_found; // By kind.
    bool m_watching = false;
    bool m_available = false;
};
} // namespace Orla
