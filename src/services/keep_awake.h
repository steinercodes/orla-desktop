#pragma once

#include <QDBusConnection>
#include <QDBusContext>
#include <QHash>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QDBusServiceWatcher;
class QJSEngine;
class QQmlEngine;

namespace Orla
{
// Whether a program asked to keep the monitors on, for example because it plays a video. The compositor stops counting
// the time for those that ask it directly. The others ask org.freedesktop.ScreenSaver, which is the lock of the
// compositor: it does not lock then, and asks whoever turns the monitors off to wait too. In Orla that is the shell,
// and the name and the numbers of the question are of the lock (interface.cpp of kscreenlocker).
class KeepAwake : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool active READ isActive NOTIFY changed)

public:
    static constexpr qsizetype most = 200; // Requests at the same time.

    explicit KeepAwake(const QDBusConnection &bus, QObject *parent = nullptr);
    ~KeepAwake() override;
    Q_DISABLE_COPY_MOVE(KeepAwake)
    static KeepAwake *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isActive() const
    {
        return !m_requests.isEmpty();
    }

    // Returns the number that ends it, or 0.
    [[nodiscard]] uint add(const QString &program, uint policies);
    void release(const QString &program, uint number);

Q_SIGNALS:
    void changed();

private:
    void forget(const QString &program);

    QDBusConnection m_bus;
    QDBusServiceWatcher *m_programs;
    QHash<uint, QString> m_requests; // Who asked, by number.
    uint m_last = 0;
};
} // namespace Orla
