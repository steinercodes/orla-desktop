#pragma once

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusObjectPath>
#include <QDBusPendingCall>
#include <QMap>
#include <QObject>
#include <QVariantMap>

namespace Orla
{
using InterfaceMap = QMap<QString, QVariantMap>;
using ObjectMap = QMap<QDBusObjectPath, InterfaceMap>;

// The objects of a service with org.freedesktop.DBus.ObjectManager, such as NetworkManager, BlueZ or UDisks2, as they
// are at each moment. It never starts the service, and has nothing while the service is not there.
class ObjectTree : public QObject, protected QDBusContext
{
    Q_OBJECT

public:
    // Some services only begin when somebody asks for them, and others because the system wants them. The first ones
    // have to be woken.
    enum class Start : quint8 { BySystem, ByAsking };

    ObjectTree(const QDBusConnection &bus, QString service, QString root, QObject *parent = nullptr,
               Start start = Start::BySystem);

    // Whether the service is there and has answered.
    [[nodiscard]] bool isAvailable() const
    {
        return m_available;
    }
    // Those with this interface, in their order.
    [[nodiscard]] QStringList paths(const QString &interface) const;
    [[nodiscard]] bool has(const QString &path, const QString &interface) const;
    [[nodiscard]] QVariant value(const QString &path, const QString &interface, const QString &name) const;

    // Both without waiting. A method that asks the person something may need more time.
    static constexpr int patience = 10'000; // Milliseconds.
    [[nodiscard]] QDBusPendingCall call(const QString &path, const QString &interface, const QString &method,
                                        const QVariantList &arguments = {}, int milliseconds = patience) const;
    [[nodiscard]] QDBusPendingCall set(const QString &path, const QString &interface, const QString &name,
                                       const QVariant &value) const;

Q_SIGNALS:
    // Something is different. Many changes at the same time are told once.
    void changed();

private Q_SLOTS:
    void interfacesAdded(const QDBusObjectPath &path, const Orla::InterfaceMap &interfaces);
    void interfacesRemoved(const QDBusObjectPath &path, const QStringList &interfaces);
    void propertiesChanged(const QString &interface, const QVariantMap &values, const QStringList &invalidated);

private:
    void ask();
    void askLater(int question);
    void leave();
    void tell();

    QDBusConnection m_bus;
    QString m_service;
    QString m_root;
    QMap<QString, InterfaceMap> m_objects;
    int m_question = 0; // An answer to an older one is of a service that is not there any more.
    Start m_start;
    bool m_available = false;
    bool m_telling = false;
};
} // namespace Orla

Q_DECLARE_METATYPE(Orla::InterfaceMap)
Q_DECLARE_METATYPE(Orla::ObjectMap)
