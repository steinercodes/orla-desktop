#include "session_start.h"

#include "close_on_signals.h"

#include <KUpdateLaunchEnvironmentJob>

#include <QCoreApplication>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDir>
#include <QLoggingCategory>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcLogin, "orla.start")

namespace Orla
{
namespace
{
constexpr int patience = 5000; // Milliseconds for an answer of systemd.
constexpr std::chrono::seconds openingTime(60);
constexpr std::chrono::seconds closingTime(5);

QDBusMessage systemdCall(const QString &method, const QVariantList &arguments)
{
    QDBusMessage call = QDBusMessage::createMethodCall(u"org.freedesktop.systemd1"_s, u"/org/freedesktop/systemd1"_s,
                                                       u"org.freedesktop.systemd1.Manager"_s, method);
    call.setArguments(arguments);
    // The one of the session answers, or nobody does.
    call.setAutoStartService(false);
    return call;
}

void askSystemd(const QString &method, const QVariantList &arguments)
{
    const QDBusMessage answer =
        QDBusConnection::sessionBus().call(systemdCall(method, arguments), QDBus::Block, patience);
    if (answer.type() == QDBusMessage::ErrorMessage) {
        qCWarning(lcLogin) << "systemd did not take" << method << answer.errorName();
    }
}

bool isAnotherSessionOpen(const QDBusConnection &bus)
{
    const QDBusReply<QDBusObjectPath> unit =
        bus.call(systemdCall(u"GetUnit"_s, {u"graphical-session.target"_s}), QDBus::Block, patience);
    if (!unit.isValid()) {
        return false;
    }
    QDBusMessage call = QDBusMessage::createMethodCall(u"org.freedesktop.systemd1"_s, unit.value().path(),
                                                       u"org.freedesktop.DBus.Properties"_s, u"Get"_s);
    call.setArguments({u"org.freedesktop.systemd1.Unit"_s, u"ActiveState"_s});
    const QDBusReply<QVariant> state = bus.call(call, QDBus::Block, patience);
    return state.isValid() && (state.value() == "active"_L1 || state.value() == "activating"_L1);
}
} // namespace

SessionStart::SessionStart(SessionEnvironment environment, QString prefix, QString system, Purpose purpose,
                           QObject *parent)
    : QObject(parent), m_environment(std::move(environment)), m_prefix(std::move(prefix)), m_system(std::move(system)),
      m_purpose(purpose)
{
    for (QProcess *process : {&m_compositor, &m_program}) {
        process->setProcessChannelMode(QProcess::ForwardedChannels);
        process->setStandardInputFile(QProcess::nullDevice());
        process->setChildProcessModifier(releaseSignals);
    }
    m_opening.setSingleShot(true);
    connect(&m_opening, &QTimer::timeout, this, [this] {
        qCCritical(lcLogin, "KWin did not open the session");
        end(1);
    });
    connect(&m_compositor, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            qCCritical(lcLogin, "KWin could not be started");
            end(1);
        }
    });
    connect(&m_compositor, &QProcess::finished, this, [this] {
        if (!m_isEnding) {
            qCWarning(lcLogin, "KWin ended, and with it the session");
            end(1);
        }
    });
    connect(&m_program, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            qCCritical(lcLogin, "The shell or the login screen could not be started");
            end(1);
        }
    });
    connect(&m_program, &QProcess::finished, this,
            [this](int code, QProcess::ExitStatus status) { end(status == QProcess::NormalExit ? code : 1); });
}

QString SessionStart::refusal(const QProcessEnvironment &environment, const QDBusConnection &bus)
{
    for (const QString &name : {u"WAYLAND_DISPLAY"_s, u"DISPLAY"_s}) {
        if (!environment.value(name).isEmpty()) {
            return u"This is already inside of a graphical session"_s;
        }
    }
    if (!bus.isConnected()) {
        return u"There is no D-Bus session"_s;
    }
    const bool isOpen = bus.interface()->isServiceRegistered(QString::fromLatin1(service)) || isAnotherSessionOpen(bus);
    return isOpen ? u"Another graphical session of this account is open"_s : QString();
}

void SessionStart::begin(const QStringList &extra)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerObject(QString::fromLatin1(path), this, QDBusConnection::ExportScriptableSlots) ||
        !bus.registerService(QString::fromLatin1(service))) {
        qCCritical(lcLogin) << "D-Bus:" << bus.lastError().name();
        end(1);
        return;
    }
    if (!m_environment.makeCompositorConfig()) {
        qCWarning(lcLogin, "KWin has no place for what it changes, or does not find the preferences of the person");
    }
    m_compositor.setProcessEnvironment(m_environment.forCompositor());
    m_compositor.start(m_system + "/bin/kwin_wayland_wrapper"_L1,
                       SessionEnvironment::compositorArguments(m_purpose) + extra +
                           QStringList{QCoreApplication::applicationFilePath() + " --ready"_L1},
                       QProcess::ReadOnly);
    m_opening.start(openingTime);
}

void SessionStart::Ready(const QVariantMap &displays)
{
    // Again after a failure of KWin. The displays are the same, and the shell already found them.
    if (m_isReady || m_isEnding) {
        return;
    }
    m_isReady = true;
    m_opening.stop();
    for (const QString &name : SessionEnvironment::displayNames()) {
        // KWin has an empty one for what it does not offer.
        if (const QString value = displays.value(name).toString(); !value.isEmpty()) {
            m_displays.insert(name, value);
        }
    }
    if (m_purpose == Purpose::Login) {
        openProgram();
    } else {
        publish();
    }
}

void SessionStart::publish()
{
    auto *job = new KUpdateLaunchEnvironmentJob(m_environment.toPublish(m_displays)); // Deletes itself.
    connect(job, &KUpdateLaunchEnvironmentJob::finished, this, [this] {
        if (!m_isEnding) {
            askSystemd(u"StartUnit"_s, {QString::fromLatin1(target), u"replace"_s});
            openProgram();
        }
    });
}

void SessionStart::openProgram()
{
    m_program.setProcessEnvironment(m_environment.forPerson(m_displays));
    if (m_purpose == Purpose::Login) {
        m_program.start(m_prefix + "/lib/orla/orla-login"_L1, {}, QProcess::ReadOnly);
    } else {
        m_program.start(m_prefix + "/lib/orla/orla-session"_L1, {m_prefix + "/bin/orla-shell"_L1}, QProcess::ReadOnly);
    }
}

void SessionStart::end(int code)
{
    if (std::exchange(m_isEnding, true)) {
        return;
    }
    m_code = code;
    m_opening.stop();
    // Not from inside of the signal of a process.
    QTimer::singleShot(0, this, &SessionStart::finish);
}

void SessionStart::finish()
{
    const auto close = [](QProcess &process, std::chrono::milliseconds time) {
        if (process.state() == QProcess::NotRunning) {
            return;
        }
        process.terminate();
        if (!process.waitForFinished(static_cast<int>(time.count()))) {
            process.kill();
            process.waitForFinished();
        }
    };
    close(m_program, closingTime);
    const bool isPublished = m_isReady && m_purpose == Purpose::Desktop;
    if (isPublished) {
        askSystemd(u"StopUnit"_s, {QString::fromLatin1(target), u"replace"_s});
    }
    // It waits for KWin on its own.
    close(m_compositor, 2 * closingTime);
    if (isPublished) {
        askSystemd(u"UnsetEnvironment"_s, {SessionEnvironment::toWithdraw()});
    }
    QCoreApplication::exit(m_code);
}
} // namespace Orla
