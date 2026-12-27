#include "network_secrets.h"

#include "network_manager.h"
#include "pending_call.h"
#include "wifi_network.h"

#include <QDBusConnectionInterface>
#include <QDBusMetaType>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QQmlEngine>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
using namespace NetworkManager;

namespace
{
constexpr auto agentPath = "/org/freedesktop/NetworkManager/SecretAgent"_L1;
constexpr auto noSecrets = "org.freedesktop.NetworkManager.SecretAgent.NoSecrets"_L1;
constexpr auto canceled = "org.freedesktop.NetworkManager.SecretAgent.UserCanceled"_L1;

// NMSecretAgentGetSecretsFlags and NMSettingSecretFlags.
constexpr uint mayAsk = 0x1;
constexpr uint isNew = 0x2;
constexpr uint keptByAgent = 0x1;
constexpr uint toDisk = 0x1;
} // namespace

NetworkSecrets::NetworkSecrets(const QDBusConnection &bus, QObject *parent) : QObject(parent), m_bus(bus)
{
    qDBusRegisterMetaType<InterfaceMap>();
    new SecretAgentAdaptor(this);
    if (!m_bus.isConnected() || !m_bus.registerObject(agentPath, this, QDBusConnection::ExportAdaptors)) {
        return;
    }
    auto *watcher = new QDBusServiceWatcher(networkService, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) {
                m_questions.clear();
                Q_EMIT changed();
                m_owner.clear();
                if (!owner.isEmpty()) {
                    enlist(owner);
                }
            });
    whenAnswered(m_bus.interface()->asyncCall(u"GetNameOwner"_s, QString(networkService)), this,
                 [this](const QDBusPendingCall &answer) {
                     if (const QDBusPendingReply<QString> owner = answer; !owner.isError() && m_owner.isEmpty()) {
                         enlist(owner.value());
                     }
                 });
}

NetworkSecrets::~NetworkSecrets()
{
    if (!m_owner.isEmpty()) {
        QDBusMessage message =
            QDBusMessage::createMethodCall(networkService, u"/org/freedesktop/NetworkManager/AgentManager"_s,
                                           u"org.freedesktop.NetworkManager.AgentManager"_s, u"Unregister"_s);
        message.setAutoStartService(false);
        m_bus.send(message);
    }
}

NetworkSecrets *NetworkSecrets::create(QQmlEngine *engine, QJSEngine *)
{
    return new NetworkSecrets(QDBusConnection::systemBus(), engine);
}

void NetworkSecrets::enlist(const QString &owner)
{
    m_owner = owner;
    QDBusMessage message =
        QDBusMessage::createMethodCall(networkService, u"/org/freedesktop/NetworkManager/AgentManager"_s,
                                       u"org.freedesktop.NetworkManager.AgentManager"_s, u"RegisterWithCapabilities"_s);
    message << u"org.orla.Shell"_s << uint(0);
    message.setAutoStartService(false);
    m_bus.send(message);
}

bool NetworkSecrets::isTrusted(const QDBusMessage &message) const
{
    return !m_owner.isEmpty() && message.service() == m_owner;
}

QString NetworkSecrets::network() const
{
    return m_questions.isEmpty()
               ? QString()
               : networkName(m_questions.first().connection.value(u"802-11-wireless"_s).value(u"ssid"_s).toByteArray());
}

bool NetworkSecrets::isWrong() const
{
    return !m_questions.isEmpty() && m_questions.first().wrong;
}

int NetworkSecrets::shortest() const
{
    // Only the older ones have a limit.
    return !m_questions.isEmpty() &&
                   m_questions.first().connection.value(securityGroup).value(u"key-mgmt"_s) == u"sae"_s
               ? 1
               : 8;
}

void NetworkSecrets::ask(const InterfaceMap &connection, const QString &path, const QString &setting, uint flags,
                         const QDBusMessage &message)
{
    message.setDelayedReply(true);
    const QString management = connection.value(securityGroup).value(u"key-mgmt"_s).toString();
    if (!isTrusted(message)) {
        m_bus.send(message.createErrorReply(QDBusError::AccessDenied, u"Only NetworkManager may ask"_s));
        return;
    }
    if (setting != securityGroup || (flags & mayAsk) == 0 || (management != "wpa-psk"_L1 && management != "sae"_L1)) {
        m_bus.send(message.createErrorReply(noSecrets, u"Orla does not have them"_s));
        return;
    }
    cancel(path);
    m_questions.append({.message = message, .path = path, .connection = connection, .wrong = (flags & isNew) != 0});
    Q_EMIT changed();
}

void NetworkSecrets::cancel(const QString &path)
{
    const auto question = std::ranges::find(m_questions, path, &Question::path);
    if (question != m_questions.end()) {
        m_bus.send(question->message.createErrorReply(u"org.freedesktop.NetworkManager.SecretAgent.AgentCanceled"_s,
                                                      u"Another question came"_s));
        m_questions.erase(question);
        Q_EMIT changed();
    }
}

void NetworkSecrets::finish(const QDBusMessage &answer)
{
    m_bus.send(answer);
    m_questions.removeFirst();
    Q_EMIT changed();
}

void NetworkSecrets::answer(const QString &password)
{
    if (m_questions.isEmpty()) {
        return;
    }
    const Question &question = m_questions.first();
    InterfaceMap settings = question.connection;
    QVariantMap &security = settings[securityGroup];
    if ((security.value(u"psk-flags"_s).toUInt() & keptByAgent) != 0) {
        // Another program kept it for itself, and Orla keeps none: from now on NetworkManager has it.
        security.insert(u"psk-flags"_s, uint(0));
        security.insert(u"psk"_s, password);
        QDBusMessage message =
            QDBusMessage::createMethodCall(networkService, question.path, savedInterface, u"Update2"_s);
        message << QVariant::fromValue(settings) << toDisk << QVariantMap();
        m_bus.send(message);
    }
    finish(question.message.createReply(
        QVariant::fromValue(InterfaceMap{{securityGroup, QVariantMap{{u"psk"_s, password}}}})));
}

void NetworkSecrets::refuse()
{
    if (!m_questions.isEmpty()) {
        finish(m_questions.first().message.createErrorReply(canceled, u"The person gave no password"_s));
    }
}

SecretAgentAdaptor::SecretAgentAdaptor(NetworkSecrets *secrets) : QDBusAbstractAdaptor(secrets), m_secrets(secrets) {}

InterfaceMap SecretAgentAdaptor::GetSecrets(const InterfaceMap &connection, const QDBusObjectPath &path,
                                            const QString &setting, const QStringList & /*hints*/, uint flags,
                                            const QDBusMessage &message)
{
    m_secrets->ask(connection, path.path(), setting, flags, message);
    return {};
}

void SecretAgentAdaptor::CancelGetSecrets(const QDBusObjectPath &path, const QString & /*setting*/,
                                          const QDBusMessage &message)
{
    if (m_secrets->isTrusted(message)) {
        m_secrets->cancel(path.path());
    }
}

// Orla has no place for passwords, so there is nothing to keep or to remove.
void SecretAgentAdaptor::SaveSecrets(const InterfaceMap & /*connection*/, const QDBusObjectPath & /*path*/,
                                     const QDBusMessage & /*message*/)
{
}

void SecretAgentAdaptor::DeleteSecrets(const InterfaceMap & /*connection*/, const QDBusObjectPath & /*path*/,
                                       const QDBusMessage & /*message*/)
{
}
} // namespace Orla
