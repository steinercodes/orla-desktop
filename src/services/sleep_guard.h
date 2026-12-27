#pragma once

#include <QDBusConnection>
#include <QDBusUnixFileDescriptor>
#include <QObject>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
class ScreenLock;

// What logind does by itself, and Orla does better: it makes the computer wait until the session is locked before it
// sleeps, and leaves the button that turns it off to the person. Without Orla, logind goes on as before.
class SleepGuard : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // Of logind, which gives up after five seconds.
    static constexpr int longestWait = 4'000; // Milliseconds.
    // The monitors show the last picture of the compositor until it draws another.
    static constexpr int lastPicture = 300;

    // "allowed" as in PowerActions.
    SleepGuard(const QDBusConnection &bus, bool allowed, ScreenLock &lock, QObject *parent = nullptr);

    static SleepGuard *create(QQmlEngine *engine, QJSEngine *);

    // It has the button, and somebody has to answer when it is pressed.
    [[nodiscard]] bool holdsButton() const
    {
        return m_button.isValid();
    }

private Q_SLOTS:
    void prepareForSleep(bool sleeps);

private:
    void hold();
    void follow();
    void ask(const QString &what, const QString &why, const QString &mode, QDBusUnixFileDescriptor SleepGuard::*place);
    void release();

    QDBusConnection m_bus;
    ScreenLock &m_lock;
    QDBusUnixFileDescriptor m_sleep;
    QDBusUnixFileDescriptor m_button;
    QTimer m_limit;
    QTimer m_picture;
    bool m_sleeping = false;
    int m_question = 0;
};
} // namespace Orla
