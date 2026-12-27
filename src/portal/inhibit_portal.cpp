#include "inhibit_portal.h"

#include "notice_text.h"
#include "pending_call.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QPointer>

#include <algorithm>
#include <optional>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr uint idleFlag = 8;
constexpr uint runningState = 1;
constexpr int longestReason = 200;
constexpr uint screenPolicy = 4; // ChangeScreenSettings of the policy agent.

// Something that keeps the computer awake for as long as this object lives.
class Awake : public QObject
{
    Q_OBJECT

public:
    struct Service {
        QString name;
        QString path;
        QString interface;
        QString release;
    };

    Awake(const Service &service, const QString &method, const QVariantList &arguments, QObject *parent)
        : QObject(parent), m_service(service)
    {
        QDBusMessage call = message(method);
        call.setArguments(arguments);
        // Its answer is needed even when this object is gone by then.
        whenAnswered(QDBusConnection::sessionBus().asyncCall(call), parent->parent(),
                     [guard = QPointer(this), service](const QDBusPendingCall &answer) {
                         const QDBusPendingReply<uint> reply = answer;
                         if (reply.isError()) {
                             return;
                         }
                         if (guard) {
                             guard->m_number = reply.value();
                         } else {
                             release(service, reply.value());
                         }
                     });
    }
    ~Awake() override
    {
        if (m_number) {
            release(m_service, *m_number);
        }
    }
    Q_DISABLE_COPY_MOVE(Awake)

private:
    [[nodiscard]] QDBusMessage message(const QString &method) const
    {
        return messageOf(m_service, method);
    }
    static QDBusMessage messageOf(const Service &service, const QString &method)
    {
        QDBusMessage call = QDBusMessage::createMethodCall(service.name, service.path, service.interface, method);
        call.setAutoStartService(false);
        return call;
    }
    static void release(const Service &service, uint number)
    {
        QDBusMessage call = messageOf(service, service.release);
        call.setArguments({number});
        QDBusConnection::sessionBus().asyncCall(call);
    }

    Service m_service;
    std::optional<uint> m_number;
};

// The one that locks, of the compositor. It also asks the next one, but it does not exist in a session without a lock.
const Awake::Service locker{.name = u"org.freedesktop.ScreenSaver"_s,
                            .path = u"/org/freedesktop/ScreenSaver"_s,
                            .interface = u"org.freedesktop.ScreenSaver"_s,
                            .release = u"UnInhibit"_s};
// The one that turns the monitors off, of the shell: KeepAwake in src/services.
const Awake::Service monitors{.name = u"org.kde.Solid.PowerManagement.PolicyAgent"_s,
                              .path = u"/org/kde/Solid/PowerManagement/PolicyAgent"_s,
                              .interface = u"org.kde.Solid.PowerManagement.PolicyAgent"_s,
                              .release = u"ReleaseInhibition"_s};
} // namespace

InhibitPortal::InhibitPortal(const Choices &choices, QObject *parent) : QDBusAbstractAdaptor(parent), m_choices(choices)
{
    QDBusConnection::sessionBus().connect(locker.name, locker.path, locker.interface, u"ActiveChanged"_s, this,
                                          SLOT(setLocked(bool)));
    // Without the portal service, no application could take back what it asked for.
    auto *service = new QDBusServiceWatcher(u"org.freedesktop.portal.Desktop"_s, QDBusConnection::sessionBus(),
                                            QDBusServiceWatcher::WatchForUnregistration, this);
    connect(service, &QDBusServiceWatcher::serviceUnregistered, this, [this] {
        const auto holds = findChildren<PortalHold *>(Qt::FindDirectChildrenOnly);
        std::ranges::for_each(holds, &PortalHold::Close);
        const auto sessions = m_monitors.values();
        std::ranges::for_each(sessions, &PortalSession::Close);
    });
}

void InhibitPortal::Inhibit(const QDBusObjectPath &handle, const QString &application, const QString & /*window*/,
                            uint flags, const QVariantMap &options)
{
    auto *hold = new PortalHold(handle, this);
    if ((flags & idleFlag) == 0) {
        return; // This object owns it. NOLINT(clang-analyzer-cplusplus.NewDeleteLeaks)
    }
    const QString name = m_choices.nameOf(application);
    const QString reason = plainNoticeLine(options.value(u"reason"_s).toString(), longestReason);
    new Awake(locker, u"Inhibit"_s, {name, reason}, hold);
    new Awake(monitors, u"AddInhibition"_s, {screenPolicy, name, reason}, hold);
}

uint InhibitPortal::CreateMonitor(const QDBusObjectPath & /*handle*/, const QDBusObjectPath &sessionHandle,
                                  const QString & /*application*/, const QString & /*window*/)
{
    const QString path = sessionHandle.path();
    if (m_monitors.contains(path)) {
        return std::to_underlying(PortalResponse::Failed);
    }
    auto *session = new PortalSession(sessionHandle, this);
    connect(session, &PortalSession::ended, this, [this, path] { m_monitors.remove(path); });
    m_monitors.insert(path, session);
    // After the answer, which is what makes the session known on the other side.
    QMetaObject::invokeMethod(this, [this, path] { tell(path); }, Qt::QueuedConnection);
    return std::to_underlying(PortalResponse::Success);
}

void InhibitPortal::QueryEndResponse(const QDBusObjectPath & /*sessionHandle*/) {}

void InhibitPortal::setLocked(bool locked)
{
    m_isLocked = locked;
    const QStringList paths = m_monitors.keys();
    for (const QString &path : paths) {
        tell(path);
    }
}

void InhibitPortal::tell(const QString &path)
{
    if (m_monitors.contains(path)) {
        Q_EMIT StateChanged(QDBusObjectPath(path),
                            {{u"screensaver-active"_s, m_isLocked}, {u"session-state"_s, runningState}});
    }
}
} // namespace Orla

#include "inhibit_portal.moc"
