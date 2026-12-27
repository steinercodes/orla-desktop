#pragma once

#include "object_tree.h"

#include <QDBusAbstractAdaptor>
#include <QDBusMessage>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// Gives NetworkManager the password that the person writes, when it asks for one. It does not matter which program
// wants to join the network. Only the interface of the session does this, because the question is shown over
// everything.
//
// The password goes from the field to NetworkManager, and nothing here keeps it, writes it or tells it to anyone else.
class NetworkSecrets : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The network that waits for a password. Empty when none does.
    Q_PROPERTY(QString network READ network NOTIFY changed)
    // The one that it had did not work.
    Q_PROPERTY(bool wrong READ isWrong NOTIFY changed)
    // Of the password.
    Q_PROPERTY(int shortest READ shortest NOTIFY changed)

public:
    explicit NetworkSecrets(const QDBusConnection &bus = QDBusConnection::systemBus(), QObject *parent = nullptr);
    ~NetworkSecrets() override;
    Q_DISABLE_COPY_MOVE(NetworkSecrets)
    static NetworkSecrets *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] QString network() const;
    [[nodiscard]] bool isWrong() const;
    [[nodiscard]] int shortest() const;

    Q_INVOKABLE void answer(const QString &password);
    Q_INVOKABLE void refuse();

Q_SIGNALS:
    void changed();

private:
    friend class SecretAgentAdaptor;

    struct Question {
        QDBusMessage message{};
        QString path{};
        InterfaceMap connection{};
        bool wrong = false;
    };

    void enlist(const QString &owner);
    [[nodiscard]] bool isTrusted(const QDBusMessage &message) const;
    void ask(const InterfaceMap &connection, const QString &path, const QString &setting, uint flags,
             const QDBusMessage &message);
    void cancel(const QString &path);
    void finish(const QDBusMessage &answer);

    QDBusConnection m_bus;
    QString m_owner; // The only program that may ask.
    QList<Question> m_questions;
};

// org.freedesktop.NetworkManager.SecretAgent.
class SecretAgentAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.NetworkManager.SecretAgent")

public:
    explicit SecretAgentAdaptor(NetworkSecrets *secrets);

public Q_SLOTS:
    Orla::InterfaceMap GetSecrets(const Orla::InterfaceMap &connection, const QDBusObjectPath &path,
                                  const QString &setting, const QStringList &hints, uint flags,
                                  const QDBusMessage &message);
    void CancelGetSecrets(const QDBusObjectPath &path, const QString &setting, const QDBusMessage &message);
    void SaveSecrets(const Orla::InterfaceMap &connection, const QDBusObjectPath &path, const QDBusMessage &message);
    void DeleteSecrets(const Orla::InterfaceMap &connection, const QDBusObjectPath &path, const QDBusMessage &message);

private:
    NetworkSecrets *m_secrets;
};
} // namespace Orla
