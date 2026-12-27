#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The lock of the session, which belongs to the compositor (ADR 0004). Orla only asks for it and hears about it:
// nothing here can open a session that is locked.
class ScreenLock : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The compositor can lock. Not in the window for development, which has no lock.
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    Q_PROPERTY(bool locked READ isLocked NOTIFY changed)

public:
    explicit ScreenLock(const QDBusConnection &bus, QObject *parent = nullptr);
    static ScreenLock *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isAvailable() const
    {
        return m_available;
    }
    [[nodiscard]] bool isLocked() const
    {
        return m_locked;
    }

    Q_INVOKABLE void lock();
    // To read its configuration again.
    Q_INVOKABLE void configure();

Q_SIGNALS:
    void changed();
    // The session stays open.
    void failed();

private Q_SLOTS:
    void setLocked(bool locked);

private:
    void meet();
    void leave();

    QDBusConnection m_bus;
    bool m_available = false;
    bool m_locked = false;
    int m_question = 0;
};
} // namespace Orla
