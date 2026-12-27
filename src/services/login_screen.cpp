#include "login_screen.h"

#include "pending_call.h"
#include "power_actions.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QLoggingCategory>
#include <QQmlEngine>

#include <chrono>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

Q_LOGGING_CATEGORY(lcLogin, "orla.login")

namespace Orla
{
// A session as logind lists it.
struct ListedSession {
    QString id;
    uint user = 0;
    QString login;
    QString seat;
    QDBusObjectPath path;
};

QDBusArgument &operator<<(QDBusArgument &argument, const ListedSession &value)
{
    argument.beginStructure();
    argument << value.id << value.user << value.login << value.seat << value.path;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, ListedSession &value)
{
    argument.beginStructure();
    argument >> value.id >> value.user >> value.login >> value.seat >> value.path;
    argument.endStructure();
    return argument; // As Qt declares it. NOLINT(bugprone-return-const-ref-from-parameter)
}

namespace
{
constexpr auto gdm = "org.gnome.DisplayManager"_L1;
constexpr auto standard = "org.freedesktop.DisplayManager"_L1;
constexpr auto logind = "org.freedesktop.login1"_L1;
constexpr auto managerInterface = "org.freedesktop.login1.Manager"_L1;
constexpr auto sessionInterface = "org.freedesktop.login1.Session"_L1;
constexpr auto propertiesInterface = "org.freedesktop.DBus.Properties"_L1;
constexpr int patience = 10'000; // Milliseconds.
constexpr auto longestLock = 4s; // As before a suspension.

QDBusMessage message(const QString &service, const QString &path, const QString &interface, const QString &method)
{
    QDBusMessage result = QDBusMessage::createMethodCall(service, path, interface, method);
    result.setAutoStartService(false); // Only the one that began this session counts.
    return result;
}

QString ownSeat()
{
    return qEnvironmentVariable("XDG_SEAT", u"seat0"_s);
}

// Of the standard one, which writes it for the session.
QString placeOfSeat()
{
    return qEnvironmentVariable("XDG_SEAT_PATH");
}
} // namespace

LoginScreen::LoginScreen(const QDBusConnection &session, const QDBusConnection &system, bool allowed, QObject *parent)
    : QObject(parent), m_system(system), m_lock(session), m_allowed(allowed)
{
    qDBusRegisterMetaType<ListedSession>();
    qDBusRegisterMetaType<QList<ListedSession>>();
    m_waiting.setSingleShot(true);
    m_waiting.setInterval(longestLock);
    connect(&m_waiting, &QTimer::timeout, this, [this] { giveUp("The session was not locked"); });
    connect(&m_lock, &ScreenLock::failed, this, [this] {
        if (m_waiting.isActive()) {
            giveUp("The lock refused");
        }
    });
    connect(&m_lock, &ScreenLock::changed, this, [this] {
        if (m_waiting.isActive() && m_lock.isLocked()) {
            m_waiting.stop();
            show();
        }
        Q_EMIT changed();
    });
    auto *watcher = new QDBusServiceWatcher(this);
    watcher->setConnection(m_system);
    watcher->setWatchMode(QDBusServiceWatcher::WatchForOwnerChange);
    watcher->setWatchedServices({gdm, standard});
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &LoginScreen::look);
    look();
}

LoginScreen *LoginScreen::create(QQmlEngine *engine, QJSEngine *)
{
    return new LoginScreen(QDBusConnection::sessionBus(), QDBusConnection::systemBus(), PowerActions::isAllowed(),
                           engine);
}

void LoginScreen::look()
{
    if (!m_system.isConnected()) {
        return;
    }
    const QDBusMessage names =
        QDBusMessage::createMethodCall(u"org.freedesktop.DBus"_s, u"/"_s, u"org.freedesktop.DBus"_s, u"ListNames"_s);
    whenAnswered(m_system.asyncCall(names, patience), this, [this](const QDBusPendingCall &answer) {
        const QStringList all = QDBusPendingReply<QStringList>(answer).value();
        const Keeper keeper = all.contains(gdm)                                    ? Gdm
                              : all.contains(standard) && !placeOfSeat().isEmpty() ? Standard
                                                                                   : Nobody;
        if (std::exchange(m_keeper, keeper) != keeper) {
            Q_EMIT changed();
        }
    });
}

void LoginScreen::open()
{
    if (!isAvailable()) {
        Q_EMIT failed();
        return;
    }
    if (m_lock.isLocked()) {
        show();
    } else {
        m_waiting.start();
        m_lock.lock();
    }
}

void LoginScreen::show()
{
    if (m_keeper == Gdm) {
        showGdm();
        return;
    }
    const QDBusMessage call =
        message(standard, placeOfSeat(), u"org.freedesktop.DisplayManager.Seat"_s, u"SwitchToGreeter"_s);
    whenAnswered(m_system.asyncCall(call, patience), this, [this](const QDBusPendingCall &answer) {
        if (answer.isError()) {
            giveUp("The display manager refused");
        }
    });
}

void LoginScreen::showGdm()
{
    const QDBusMessage list = message(logind, u"/org/freedesktop/login1"_s, managerInterface, u"ListSessions"_s);
    whenAnswered(m_system.asyncCall(list, patience), this, [this](const QDBusPendingCall &answer) {
        QList<QDBusObjectPath> here;
        const QList<ListedSession> all = QDBusPendingReply<QList<ListedSession>>(answer).value();
        for (const ListedSession &one : all) {
            if (one.seat == ownSeat()) {
                here.append(one.path);
            }
        }
        lookAt(here, 0);
    });
}

void LoginScreen::lookAt(const QList<QDBusObjectPath> &sessions, qsizetype index)
{
    if (index == sessions.size()) {
        const QDBusMessage call =
            message(gdm, u"/org/gnome/DisplayManager/LocalDisplayFactory"_s,
                    u"org.gnome.DisplayManager.LocalDisplayFactory"_s, u"CreateTransientDisplay"_s);
        whenAnswered(m_system.asyncCall(call, patience), this, [this](const QDBusPendingCall &answer) {
            if (answer.isError()) {
                giveUp("GDM refused");
            }
        });
        return;
    }
    const QString path = sessions[index].path();
    QDBusMessage question = message(logind, path, propertiesInterface, u"GetAll"_s);
    question << QString(sessionInterface);
    whenAnswered(m_system.asyncCall(question, patience), this, [=, this](const QDBusPendingCall &answer) {
        const QVariantMap values = QDBusPendingReply<QVariantMap>(answer).value();
        if (values.value(u"Class"_s) != "greeter"_L1 || values.value(u"State"_s) == "closing"_L1) {
            lookAt(sessions, index + 1);
            return;
        }
        whenAnswered(m_system.asyncCall(message(logind, path, sessionInterface, u"Activate"_s), patience), this,
                     [=, this](const QDBusPendingCall &activation) {
                         if (activation.isError()) {
                             lookAt(sessions, index + 1);
                         }
                     });
    });
}

void LoginScreen::giveUp(const char *why)
{
    m_waiting.stop();
    qCWarning(lcLogin) << "The login screen does not come:" << why;
    Q_EMIT failed();
}
} // namespace Orla
