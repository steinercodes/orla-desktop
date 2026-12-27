#pragma once

#include "screen_lock.h"

#include <QDBusConnection>
#include <QDBusObjectPath>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Brings the login screen of the system, so that somebody else can enter while this session waits, locked. It belongs
// to the program that began the session, which is not Orla.
class LoginScreen : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // There is a lock, and somebody who can show the login screen.
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)

public:
    LoginScreen(const QDBusConnection &session, const QDBusConnection &system, bool allowed, QObject *parent = nullptr);
    static LoginScreen *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isAvailable() const
    {
        return m_allowed && m_keeper != Nobody && m_lock.isAvailable();
    }
    // Without a lock that says it is there, the login screen does not come.
    Q_INVOKABLE void open();

Q_SIGNALS:
    void changed();
    void failed();

private:
    enum Keeper : quint8 { Nobody, Gdm, Standard };

    void look();
    void show();
    // The one that is already there, or another one.
    void showGdm();
    void lookAt(const QList<QDBusObjectPath> &sessions, qsizetype index);
    void giveUp(const char *why);

    QDBusConnection m_system;
    ScreenLock m_lock;
    QTimer m_waiting;
    Keeper m_keeper = Nobody;
    bool m_allowed;
};
} // namespace Orla
