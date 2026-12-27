#pragma once

#include "greetd_client.h"

#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Offers a login of greetd with the names that the lock of KWin gives to its screens, so that both use the same step
// of the password: src/lock/package/contents/lockscreen/LockSession.qml.
class LoginConversation : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // Who wants to enter. Another one ends what was asked for the one before.
    Q_PROPERTY(QString user READ user WRITE setUser NOTIFY userChanged)
    // What to ask when nobody was chosen, because the accounts are not known. Without it, nothing begins then.
    Q_PROPERTY(QString nameQuestion MEMBER m_nameQuestion NOTIFY nameQuestionChanged)
    // Who the login is for: "user", or the name that was typed.
    Q_PROPERTY(QString name READ name NOTIFY nameChanged)
    // What to say when the session of somebody who is known does not begin.
    Q_PROPERTY(QString refusal MEMBER m_refusal NOTIFY refusalChanged)
    Q_PROPERTY(QString prompt READ prompt NOTIFY promptChanged)
    Q_PROPERTY(QString promptForSecret READ promptForSecret NOTIFY promptForSecretChanged)
    Q_PROPERTY(QString infoMessage READ infoMessage NOTIFY infoMessageChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)

public:
    static constexpr qsizetype longestText = 300; // Of what the system says.

    // The socket of greetd.
    explicit LoginConversation(const QString &socket, QObject *parent = nullptr);
    explicit LoginConversation(QObject *parent = nullptr);

    [[nodiscard]] QString user() const
    {
        return m_user;
    }
    void setUser(const QString &user);
    [[nodiscard]] QString name() const
    {
        return m_name;
    }
    [[nodiscard]] QString prompt() const
    {
        return m_prompt;
    }
    [[nodiscard]] QString promptForSecret() const
    {
        return m_promptForSecret;
    }
    [[nodiscard]] QString infoMessage() const
    {
        return m_infoMessage;
    }
    [[nodiscard]] QString errorMessage() const
    {
        return m_errorMessage;
    }

    Q_INVOKABLE void startAuthenticating();
    Q_INVOKABLE void stopAuthenticating();
    Q_INVOKABLE void respond(const QString &answer);
    // After succeeded(). It begins when this program ends.
    Q_INVOKABLE void enter(const QStringList &command, const QStringList &environment);

Q_SIGNALS:
    void userChanged();
    void nameQuestionChanged();
    void nameChanged();
    void refusalChanged();
    // Also when the same question comes again.
    void promptChanged();
    void promptForSecretChanged();
    void infoMessageChanged();
    void errorMessageChanged();
    // The kind is always 0, the one of a password.
    void failed(int kind);
    // Of the lock. PAM already waited when greetd answers.
    void loginFailedDelayStarted(int kind, int source, quint64 microseconds);
    void succeeded();
    // The session waits for the end of this program.
    void entered();
    // The person is known, and the session did not begin.
    void refused();
    void broken();

private:
    enum Stage : quint8 {
        Idle,
        Naming,    // Only this program asks here, and greetd knows nothing yet.
        Beginning, // The answers to these ones are on their way.
        Answering,
        Asked, // The person has to answer.
        Known, // The password was right.
        Entering,
        Leaving,
    };

    void hear(const QJsonObject &message);
    void ask(const QJsonObject &message);
    void begin(const QString &name);
    void cancel();
    void refuse();

    GreetdClient m_greetd;
    QString m_user;
    QString m_nameQuestion;
    QString m_name;
    QString m_refusal;
    QString m_prompt;
    QString m_promptForSecret;
    QString m_infoMessage;
    QString m_errorMessage;
    Stage m_stage = Idle;
    bool m_isLeaving = false; // As soon as greetd answers.
    bool m_beginsAgain = false;
    bool m_hasFailed = false;
};
} // namespace Orla
