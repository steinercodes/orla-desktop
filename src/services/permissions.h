#pragma once

#include "process.h"

#include <QDBusAbstractAdaptor>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QMap>
#include <QObject>
#include <QPointer>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace PolkitQt1::Agent
{
class Session;
}

namespace Orla
{
// Someone who may allow it, as polkit names them.
struct PermissionIdentity {
    QString kind;
    QVariantMap details;
};
QDBusArgument &operator<<(QDBusArgument &argument, const PermissionIdentity &identity);
const QDBusArgument &operator>>(const QDBusArgument &argument, PermissionIdentity &identity);
using PermissionDetails = QMap<QString, QString>;

// What polkit asks the person when a program wants more than it may do. polkit and PAM decide, and the password only
// passes through here. One question at a time, in the order in which they came.
//
// The library of polkit has an agent too, but it does not tell which question was withdrawn. That interface is public,
// so this class has it, and the library only does the conversation about the password.
class Permissions : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Something waits for the person.
    Q_PROPERTY(bool asking READ isAsking NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    // What wants it, and exactly what it would run. Both are what that program says.
    Q_PROPERTY(QString program READ program NOTIFY changed)
    Q_PROPERTY(QString command READ command NOTIFY changed)
    // Whose password it is, and who else could allow it.
    Q_PROPERTY(QString account READ account NOTIFY changed)
    Q_PROPERTY(QString otherAccount READ otherAccount NOTIFY changed)
    // When it is not about the password of the account, such as a code.
    Q_PROPERTY(QString prompt READ prompt NOTIFY changed)
    Q_PROPERTY(bool secret READ isSecret NOTIFY changed)
    // Something that the system tells meanwhile, such as that the account waits after many wrong passwords.
    Q_PROPERTY(QString news READ news NOTIFY changed)
    Q_PROPERTY(bool wrong READ isWrong NOTIFY changed)
    // It wants an answer in words, and not only a finger on a reader, for example.
    Q_PROPERTY(bool writing READ isWriting NOTIFY changed)
    // The system is at the answer.
    Q_PROPERTY(bool checking READ isChecking NOTIFY changed)

public:
    static constexpr int mostTries = 3;
    static constexpr qsizetype mostWaiting = 10;

    // Without "enlists" it never answers for the session.
    explicit Permissions(const QDBusConnection &bus, bool enlists, QObject *parent = nullptr);
    ~Permissions() override;
    static Permissions *create(QQmlEngine *engine, QJSEngine *);

    // How to know the application of a program. Without it, only its file has a name.
    void setRecognize(Recognize recognize)
    {
        m_recognize = std::move(recognize);
    }

    [[nodiscard]] bool isAsking() const
    {
        return m_asking;
    }
    [[nodiscard]] QString message() const;
    [[nodiscard]] QString program() const;
    [[nodiscard]] QString command() const;
    [[nodiscard]] QString account() const;
    [[nodiscard]] QString otherAccount() const;
    [[nodiscard]] QString prompt() const
    {
        return m_prompt;
    }
    [[nodiscard]] bool isSecret() const
    {
        return m_secret;
    }
    [[nodiscard]] QString news() const
    {
        return m_news;
    }
    [[nodiscard]] bool isWrong() const
    {
        return m_wrong;
    }
    [[nodiscard]] bool isWriting() const
    {
        return m_writing;
    }
    [[nodiscard]] bool isChecking() const
    {
        return m_checking;
    }

    Q_INVOKABLE void answer(const QString &text);
    Q_INVOKABLE void refuse();
    Q_INVOKABLE void useOtherAccount();

Q_SIGNALS:
    void changed();
    // The first question of a request, the next one, or the same again after a wrong answer.
    void asked();
    // It did not get the permission after all of the tries, or because the system could not ask.
    void denied();

private:
    friend class PermissionAgentAdaptor;

    struct Request {
        QString cookie{};
        QString message{};
        PermissionDetails details{};
        QList<uint> accounts{}; // Their numbers, the best one first.
        QDBusMessage call{};
    };

    void enlist(const QString &owner);
    void receive(const Request &request);
    void withdraw(const QString &cookie, const QDBusMessage &call);
    void converse();
    void ended(bool allowed);
    void finish(const QDBusMessage &answer);
    void leaveConversation();
    [[nodiscard]] bool isFromPolkit(const QDBusMessage &call) const;

    QDBusConnection m_bus;
    Recognize m_recognize;
    QString m_owner;           // The only program that may ask.
    QList<Request> m_requests; // The first one is on the screen.
    QPointer<PolkitQt1::Agent::Session> m_conversation;
    QString m_prompt;
    QString m_news;
    int m_tries = 0;
    bool m_asking = false;
    bool m_asked = false; // The conversation got as far as a question.
    bool m_writing = false;
    bool m_secret = true;
    bool m_wrong = false;
    bool m_checking = false;
};

// org.freedesktop.PolicyKit1.AuthenticationAgent.
class PermissionAgentAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.PolicyKit1.AuthenticationAgent")

public:
    explicit PermissionAgentAdaptor(Permissions *permissions);

public Q_SLOTS:
    void BeginAuthentication(const QString &action, const QString &message, const QString &icon,
                             const Orla::PermissionDetails &details, const QString &cookie,
                             const QList<Orla::PermissionIdentity> &identities, const QDBusMessage &call);
    void CancelAuthentication(const QString &cookie, const QDBusMessage &call);

private:
    Permissions *m_permissions;
};
} // namespace Orla

Q_DECLARE_METATYPE(Orla::PermissionIdentity)
