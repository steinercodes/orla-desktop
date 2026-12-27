#include "object_tree.h"

#include "pending_call.h"

#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto managerInterface = "org.freedesktop.DBus.ObjectManager"_L1;
constexpr auto propertiesInterface = "org.freedesktop.DBus.Properties"_L1;
} // namespace

ObjectTree::ObjectTree(const QDBusConnection &bus, QString service, QString root, QObject *parent, Start start)
    : QObject(parent), m_bus(bus), m_service(std::move(service)), m_root(std::move(root)), m_start(start)
{
    qDBusRegisterMetaType<InterfaceMap>();
    qDBusRegisterMetaType<ObjectMap>();
    auto *watcher = new QDBusServiceWatcher(m_service, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) {
                leave();
                if (!owner.isEmpty()) {
                    ask();
                }
            });
    // Before the question, so that no change in between gets lost.
    m_bus.connect(m_service, m_root, managerInterface, u"InterfacesAdded"_s, this,
                  SLOT(interfacesAdded(QDBusObjectPath, Orla::InterfaceMap)));
    m_bus.connect(m_service, m_root, managerInterface, u"InterfacesRemoved"_s, this,
                  SLOT(interfacesRemoved(QDBusObjectPath, QStringList)));
    m_bus.connect(m_service, QString(), propertiesInterface, u"PropertiesChanged"_s, this,
                  SLOT(propertiesChanged(QString, QVariantMap, QStringList)));
    if (m_bus.isConnected()) {
        ask();
    }
}

void ObjectTree::ask()
{
    const int question = ++m_question;
    QDBusMessage message = QDBusMessage::createMethodCall(m_service, m_root, managerInterface, u"GetManagedObjects"_s);
    message.setAutoStartService(m_start == Start::ByAsking);
    whenAnswered(m_bus.asyncCall(message, patience), this, [this, question](const QDBusPendingCall &answer) {
        const QDBusPendingReply<ObjectMap> reply = answer;
        if (question != m_question) {
            return;
        }
        if (reply.isError()) {
            if (wasSilent(answer)) {
                askLater(question);
            }
            return;
        }
        m_objects.clear();
        const ObjectMap all = reply.value();
        for (const auto &[path, interfaces] : all.asKeyValueRange()) {
            m_objects.insert(path.path(), interfaces);
        }
        m_available = true;
        tell();
    });
}

void ObjectTree::askLater(int question)
{
    QTimer::singleShot(pauseAfterSilence, this, [this, question] {
        if (question == m_question) {
            ask();
        }
    });
}

void ObjectTree::leave()
{
    ++m_question;
    if (m_available) {
        m_available = false;
        m_objects.clear();
        tell();
    }
}

void ObjectTree::tell()
{
    if (!m_telling) {
        m_telling = true;
        QMetaObject::invokeMethod(
            this,
            [this] {
                m_telling = false;
                Q_EMIT changed();
            },
            Qt::QueuedConnection);
    }
}

QStringList ObjectTree::paths(const QString &interface) const
{
    QStringList found;
    for (const auto &[path, interfaces] : m_objects.asKeyValueRange()) {
        if (interfaces.contains(interface)) {
            found.append(path);
        }
    }
    return found;
}

bool ObjectTree::has(const QString &path, const QString &interface) const
{
    return m_objects.value(path).contains(interface);
}

QVariant ObjectTree::value(const QString &path, const QString &interface, const QString &name) const
{
    return m_objects.value(path).value(interface).value(name);
}

QDBusPendingCall ObjectTree::call(const QString &path, const QString &interface, const QString &method,
                                  const QVariantList &arguments, int milliseconds) const
{
    QDBusMessage message = QDBusMessage::createMethodCall(m_service, path, interface, method);
    message.setArguments(arguments);
    message.setAutoStartService(false);
    return m_bus.asyncCall(message, milliseconds);
}

QDBusPendingCall ObjectTree::set(const QString &path, const QString &interface, const QString &name,
                                 const QVariant &value) const
{
    return call(path, propertiesInterface, u"Set"_s, {interface, name, QVariant::fromValue(QDBusVariant(value))});
}

void ObjectTree::interfacesAdded(const QDBusObjectPath &path, const Orla::InterfaceMap &interfaces)
{
    if (m_available) {
        m_objects[path.path()].insert(interfaces);
        tell();
    }
}

void ObjectTree::interfacesRemoved(const QDBusObjectPath &path, const QStringList &interfaces)
{
    const auto object = m_objects.find(path.path());
    if (object == m_objects.end()) {
        return;
    }
    for (const QString &interface : interfaces) {
        object->remove(interface);
    }
    if (object->isEmpty()) {
        m_objects.erase(object);
    }
    tell();
}

void ObjectTree::propertiesChanged(const QString &interface, const QVariantMap &values, const QStringList &invalidated)
{
    const auto object = m_objects.find(message().path());
    if (object == m_objects.end() || !object->contains(interface)) {
        return;
    }
    QVariantMap &known = (*object)[interface];
    known.insert(values);
    for (const QString &name : invalidated) {
        known.remove(name);
    }
    tell();
}
} // namespace Orla
