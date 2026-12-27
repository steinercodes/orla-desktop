#pragma once

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusPendingCall>
#include <QMap>
#include <QObject>
#include <QStringList>
#include <QVariantMap>

namespace Orla
{
// One object of a service, such as the battery of UPower, with its properties as they are at each moment. ObjectTree is
// for the services that have many. It has nothing while the service is not there.
class BusObject : public QObject, protected QDBusContext
{
    Q_OBJECT

public:
    BusObject(const QDBusConnection &bus, QString service, QString path, QStringList interfaces,
              QObject *parent = nullptr);

    // Whether the service is there and has answered.
    [[nodiscard]] bool isAvailable() const
    {
        return m_available;
    }
    [[nodiscard]] QVariant value(const QString &interface, const QString &name) const;

    // Both without waiting. A method that asks the person something may need more time.
    static constexpr int patience = 10'000; // Milliseconds.
    [[nodiscard]] QDBusPendingCall call(const QString &interface, const QString &method,
                                        const QVariantList &arguments = {}, int milliseconds = patience) const;
    [[nodiscard]] QDBusPendingCall set(const QString &interface, const QString &name, const QVariant &value) const;

Q_SIGNALS:
    void changed();

private Q_SLOTS:
    void propertiesChanged(const QString &interface, const QVariantMap &values, const QStringList &invalidated);

private:
    void ask();
    void ask(const QString &interface);
    void leave();

    QDBusConnection m_bus;
    QString m_service;
    QString m_path;
    QStringList m_interfaces;
    QMap<QString, QVariantMap> m_values;
    int m_question = 0; // An answer to an older one is of a service that is not there any more.
    bool m_available = false;
};
} // namespace Orla
