#include "sleep_guard.h"

#include "pending_call.h"
#include "power_actions.h"
#include "screen_lock.h"

#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QLoggingCategory>
#include <QQmlEngine>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcSleep, "orla.sleep")

namespace Orla
{
namespace
{
constexpr auto service = "org.freedesktop.login1"_L1;
constexpr auto path = "/org/freedesktop/login1"_L1;
constexpr auto managerInterface = "org.freedesktop.login1.Manager"_L1;
} // namespace

SleepGuard::SleepGuard(const QDBusConnection &bus, bool allowed, ScreenLock &lock, QObject *parent)
    : QObject(parent), m_bus(bus), m_lock(lock)
{
    m_limit.setSingleShot(true);
    m_limit.setInterval(longestWait);
    m_picture.setSingleShot(true);
    m_picture.setInterval(lastPicture);
    connect(&m_limit, &QTimer::timeout, this, [this] {
        qCWarning(lcSleep) << "The computer sleeps before the session said that it is locked";
        release();
    });
    connect(&m_picture, &QTimer::timeout, this, &SleepGuard::release);
    if (!allowed || !m_bus.isConnected()) {
        return;
    }
    connect(&m_lock, &ScreenLock::changed, this, &SleepGuard::follow);
    auto *watcher = new QDBusServiceWatcher(service, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this] {
        ++m_question;
        m_sleep = {};
        m_button = {};
        hold();
    });
    m_bus.connect(service, path, managerInterface, u"PrepareForSleep"_s, this, SLOT(prepareForSleep(bool)));
    hold();
}

SleepGuard *SleepGuard::create(QQmlEngine *engine, QJSEngine *)
{
    auto *lock = engine->singletonInstance<ScreenLock *>("Orla.Services", "ScreenLock");
    return lock ? new SleepGuard(QDBusConnection::systemBus(), PowerActions::isAllowed(), *lock, engine) : nullptr;
}

void SleepGuard::ask(const QString &what, const QString &why, const QString &mode,
                     QDBusUnixFileDescriptor SleepGuard::*place)
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, managerInterface, u"Inhibit"_s);
    message << what << u"Orla"_s << why << mode;
    whenAnswered(m_bus.asyncCall(message), this,
                 [this, what, place, question = m_question](const QDBusPendingCall &answer) {
                     const QDBusPendingReply<QDBusUnixFileDescriptor> reply = answer;
                     if (reply.error().type() == QDBusError::ServiceUnknown) {
                         return; // It may still come.
                     }
                     if (reply.isError()) {
                         qCWarning(lcSleep) << "Not allowed to hold" << what << reply.error().name();
                     } else if (question == m_question) {
                         this->*place = reply.value();
                     }
                 });
}

void SleepGuard::hold()
{
    ask(u"sleep"_s, tr("Locks the session before the computer sleeps"), u"delay"_s, &SleepGuard::m_sleep);
    if (!m_button.isValid()) {
        ask(u"handle-power-key"_s, tr("Asks before the computer turns off"), u"block"_s, &SleepGuard::m_button);
    }
}

void SleepGuard::prepareForSleep(bool sleeps)
{
    if (!sleeps) {
        m_sleeping = false;
        m_limit.stop();
        m_picture.stop();
        if (!m_sleep.isValid()) {
            hold();
        }
        return;
    }
    m_sleeping = true;
    if (!m_lock.isAvailable()) {
        release();
        return;
    }
    m_limit.start();
    // The compositor also does it by itself. It does nothing the second time.
    m_lock.lock();
    follow();
}

void SleepGuard::follow()
{
    if (m_sleeping && m_lock.isLocked() && m_sleep.isValid() && !m_picture.isActive()) {
        m_picture.start();
    }
}

void SleepGuard::release()
{
    m_limit.stop();
    m_picture.stop();
    m_sleep = {}; // Closes it, and logind goes on.
}
} // namespace Orla
