#pragma once

#include <QList>
#include <QObject>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// What a person can enter: a session of Wayland that is installed.
struct LoginSession {
    Q_GADGET
    QML_VALUE_TYPE(loginSession)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)

public:
    QString id{}; // The name of its file, without the end.
    QString name{};
    QStringList command{};
    QStringList environment{}; // "NAME=value", as the standard for sessions says.

    bool operator==(const LoginSession &) const = default;
};

// Those of these directories, by name. The first directory wins.
[[nodiscard]] QList<LoginSession> installedSessions(const QStringList &directories);

// The sessions, and what each account chose the last time. Nothing about it is a secret.
class LoginChoices : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QList<Orla::LoginSession> sessions READ sessions CONSTANT)
    // Who entered the last time, or empty.
    Q_PROPERTY(QString lastUser READ lastUser CONSTANT)

public:
    explicit LoginChoices(QObject *parent = nullptr);
    // "memory" is the file that keeps the choices.
    LoginChoices(QList<LoginSession> sessions, QString memory, QObject *parent = nullptr);

    [[nodiscard]] QList<LoginSession> sessions() const
    {
        return m_sessions;
    }
    [[nodiscard]] QString lastUser() const;
    // The one of the last time, or the one of Orla, or the first. Empty without any.
    [[nodiscard]] Q_INVOKABLE QString sessionOf(const QString &user) const;
    [[nodiscard]] Q_INVOKABLE QStringList commandOf(const QString &session) const;
    [[nodiscard]] Q_INVOKABLE QStringList environmentOf(const QString &session) const;
    Q_INVOKABLE void remember(const QString &user, const QString &session);

private:
    [[nodiscard]] LoginSession find(const QString &session) const;

    QList<LoginSession> m_sessions;
    QString m_memory;
};
} // namespace Orla
