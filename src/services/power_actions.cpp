#include "power_actions.h"

#include "pending_call.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QLoggingCategory>
#include <QQmlEngine>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcPower, "orla.power")

namespace Orla
{
namespace
{
constexpr auto service = "org.freedesktop.login1"_L1;
constexpr auto path = "/org/freedesktop/login1"_L1;
constexpr auto managerInterface = "org.freedesktop.login1.Manager"_L1;
constexpr int patience = 10'000;       // Milliseconds.
constexpr int asking = 2 * 60'000;     // While the person proves who they are.
constexpr qsizetype longestText = 120; // Any program writes these texts.

struct Words {
    QLatin1StringView question;
    QLatin1StringView method;
    QLatin1StringView blocked;
};
// In the order of PowerActions::Action.
constexpr std::array words{
    Words{.question = "CanSuspend"_L1, .method = "Suspend"_L1, .blocked = "sleep"_L1},
    Words{.question = "CanReboot"_L1, .method = "Reboot"_L1, .blocked = "shutdown"_L1},
    Words{.question = "CanPowerOff"_L1, .method = "PowerOff"_L1, .blocked = "shutdown"_L1},
};
constexpr std::array actions{PowerActions::Suspend, PowerActions::Restart, PowerActions::TurnOff};

QDBusMessage message(QLatin1StringView method)
{
    return QDBusMessage::createMethodCall(service, path, managerInterface, method);
}

QString line(const QString &text)
{
    return text.simplified().left(longestText);
}
} // namespace

// An inhibitor of logind: what it stops, who asks, why, how, and of which user and process.
struct Inhibitor {
    QString what;
    QString who;
    QString why;
    QString mode;
    uint user = 0;
    uint process = 0;
};

QDBusArgument &operator<<(QDBusArgument &argument, const Inhibitor &value)
{
    argument.beginStructure();
    argument << value.what << value.who << value.why << value.mode << value.user << value.process;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, Inhibitor &value)
{
    argument.beginStructure();
    argument >> value.what >> value.who >> value.why >> value.mode >> value.user >> value.process;
    argument.endStructure();
    return argument; // As Qt declares it. NOLINT(bugprone-return-const-ref-from-parameter)
}

bool PowerActions::isAllowed()
{
    // The bus of the invented services is always named, and the one of the computer never is.
    return qEnvironmentVariable("ORLA_SERVICE_MODE") == "mock"_L1
               ? qEnvironmentVariableIsSet("DBUS_SYSTEM_BUS_ADDRESS")
               : qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(u':').contains("Orla"_L1);
}

PowerActions::PowerActions(const QDBusConnection &bus, bool allowed, QObject *parent)
    : QObject(parent), m_bus(bus), m_allowed(allowed)
{
    qDBusRegisterMetaType<Inhibitor>();
    qDBusRegisterMetaType<QList<Inhibitor>>();
    auto *watcher = new QDBusServiceWatcher(service, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &PowerActions::ask);
    ask();
}

PowerActions *PowerActions::create(QQmlEngine *engine, QJSEngine *)
{
    return new PowerActions(QDBusConnection::systemBus(), isAllowed(), engine);
}

void PowerActions::ask()
{
    ++m_question;
    m_possible.fill(false);
    Q_EMIT changed();
    if (!m_allowed || !m_bus.isConnected()) {
        return;
    }
    for (const Action action : actions) {
        whenAnswered(m_bus.asyncCall(message(words[action].question), patience), this,
                     [this, action, question = m_question](const QDBusPendingCall &answer) {
                         const QDBusPendingReply<QString> reply = answer;
                         if (question != m_question) {
                             return;
                         }
                         if (reply.isError()) {
                             if (wasSilent(answer)) {
                                 QTimer::singleShot(pauseAfterSilence, this, [this, question] {
                                     if (question == m_question) {
                                         ask();
                                     }
                                 });
                             }
                             return;
                         }
                         // With "challenge", the system asks who the person is.
                         m_possible[action] = reply.value() == "yes"_L1 || reply.value() == "challenge"_L1;
                         Q_EMIT changed();
                     });
    }
}

void PowerActions::look(Action action)
{
    if (!can(action)) {
        Q_EMIT refused(action);
        return;
    }
    whenAnswered(m_bus.asyncCall(message("ListInhibitors"_L1), patience), this,
                 [this, action](const QDBusPendingCall &answer) {
                     QList<PowerBlock> blocks;
                     const QList<Inhibitor> all = QDBusPendingReply<QList<Inhibitor>>(answer).value();
                     for (const Inhibitor &one : all) {
                         // The others only ask for a moment, which logind gives them.
                         if (one.mode.startsWith("block"_L1) && one.what.split(u':').contains(words[action].blocked)) {
                             blocks.append({.who = line(one.who), .why = line(one.why)});
                         }
                     }
                     Q_EMIT blocksFound(action, blocks);
                 });
}

void PowerActions::run(Action action)
{
    if (!can(action)) {
        Q_EMIT refused(action);
        return;
    }
    QDBusMessage order = message(words[action].method);
    order << true; // It may ask the person who they are.
    whenAnswered(m_bus.asyncCall(order, asking), this, [this, action](const QDBusPendingCall &answer) {
        if (answer.isError()) {
            qCWarning(lcPower) << "The computer did not accept it:" << answer.error().name();
            Q_EMIT refused(action);
        } else {
            Q_EMIT accepted(action);
        }
    });
}
} // namespace Orla
