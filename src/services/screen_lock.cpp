#include "screen_lock.h"

#include "pending_call.h"

#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QLoggingCategory>
#include <QQmlEngine>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcLock, "orla.lock")

namespace Orla
{
namespace
{
// Only the compositor has this name. The one of the standard belongs to any desktop.
constexpr auto service = "org.kde.screensaver"_L1;
constexpr auto path = "/ScreenSaver"_L1;
constexpr auto standardInterface = "org.freedesktop.ScreenSaver"_L1;
constexpr int patience = 5'000; // Milliseconds.

QDBusMessage message(QLatin1StringView interface, QLatin1StringView method)
{
    QDBusMessage result = QDBusMessage::createMethodCall(service, path, interface, method);
    result.setAutoStartService(false);
    return result;
}
} // namespace

ScreenLock::ScreenLock(const QDBusConnection &bus, QObject *parent) : QObject(parent), m_bus(bus)
{
    auto *watcher = new QDBusServiceWatcher(service, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) {
                leave();
                if (!owner.isEmpty()) {
                    meet();
                }
            });
    m_bus.connect(service, path, standardInterface, u"ActiveChanged"_s, this, SLOT(setLocked(bool)));
    if (m_bus.isConnected()) {
        meet();
    }
}

ScreenLock *ScreenLock::create(QQmlEngine *engine, QJSEngine *)
{
    return new ScreenLock(QDBusConnection::sessionBus(), engine);
}

void ScreenLock::meet()
{
    whenAnswered(m_bus.asyncCall(message(standardInterface, "GetActive"_L1), patience), this,
                 [this, question = ++m_question](const QDBusPendingCall &answer) {
                     const QDBusPendingReply<bool> reply = answer;
                     if (question != m_question) {
                         return;
                     }
                     if (!reply.isError()) {
                         m_available = true;
                         m_locked = reply.value();
                         Q_EMIT changed();
                     } else if (wasSilent(answer)) {
                         QTimer::singleShot(pauseAfterSilence, this, [this, question] {
                             if (question == m_question) {
                                 meet();
                             }
                         });
                     }
                 });
}

void ScreenLock::leave()
{
    ++m_question;
    if (m_available || m_locked) {
        m_available = m_locked = false;
        Q_EMIT changed();
    }
}

void ScreenLock::setLocked(bool locked)
{
    // It says so at the same time that the first question is answered.
    ++m_question;
    if (!m_available || m_locked != locked) {
        m_available = true;
        m_locked = locked;
        Q_EMIT changed();
    }
}

void ScreenLock::lock()
{
    if (!m_available) {
        Q_EMIT failed();
        return;
    }
    whenAnswered(m_bus.asyncCall(message(standardInterface, "Lock"_L1), patience), this,
                 [this](const QDBusPendingCall &answer) {
                     if (answer.isError()) {
                         qCWarning(lcLock) << "The session was not locked:" << answer.error().name();
                         Q_EMIT failed();
                     }
                 });
}

void ScreenLock::configure()
{
    if (m_available) {
        m_bus.asyncCall(message("org.kde.screensaver"_L1, "configure"_L1), patience);
    }
}
} // namespace Orla
