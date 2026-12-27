#include "close_on_signals.h"
#include "compositor_probe.h"
#include "exit_codes.h"
#include "heartbeat.h"
#include "missing_libraries.h"
#include "restart_policy.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QProcess>
#include <QTimer>

#include <fcntl.h>
#include <functional>
#include <memory>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcSession, "orla.session")

// Keeps the shell open during the session. The compositor ends the session together with this program, so a failure of
// the shell does not close the applications. When it cannot be opened at all, orla-recovery asks the person what to do.
// When the compositor itself is gone, as after its window was closed, there is nowhere to open it and the session ends.
//
// Usage: orla-session SHELL [ARGUMENTS...]
int main(int argc, char **argv)
{
    QCoreApplication application(argc, argv);
    const QStringList arguments = QCoreApplication::arguments().sliced(1);
    if (arguments.isEmpty() || !QFileInfo(arguments.constFirst()).isExecutable()) {
        qCCritical(lcSession, "Usage: orla-session SHELL [ARGUMENTS...]");
        return 2;
    }

    QProcess shell;
    shell.setProcessChannelMode(QProcess::ForwardedChannels);
    shell.setStandardInputFile(QProcess::nullDevice());
    shell.setProgram(arguments.constFirst());

    QElapsedTimer opened;
    std::unique_ptr<Orla::HeartbeatListener> heartbeat;
    Orla::RestartPolicy policy;
    bool closing = false;
    // Only the first time does the shell open what the person chose for the start of the session.
    QStringList start{u"--session-start"_s};
    const auto open = [&](bool safe) {
        opened.start();
        heartbeat = std::make_unique<Orla::HeartbeatListener>();
        QObject::connect(heartbeat.get(), &Orla::HeartbeatListener::silent, &shell, [&shell] {
            qCWarning(lcSession, "The shell does not answer. It is closed, to be opened again");
            shell.kill();
        });
        // The same number on the other side. It stays open there, and the shell hides it from the applications.
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert(QString::fromLatin1(Orla::Heartbeat::variable), QString::number(heartbeat->senderEnd()));
        shell.setProcessEnvironment(environment);
        shell.setChildProcessModifier([pipe = heartbeat->senderEnd()] {
            Orla::releaseSignals();
            ::fcntl(pipe, F_SETFD, 0);
        });
        shell.setArguments(arguments.sliced(1) + (safe ? QStringList{u"--safe"_s} : std::exchange(start, {})));
        shell.start(QProcess::ReadOnly);
        heartbeat->letGo();
    };

    Orla::CompositorProbe compositor;
    std::function<void()> next;
    const auto onceThere = [&](const std::function<void()> &step) {
        next = step;
        compositor.ask();
    };
    QObject::connect(&compositor, &Orla::CompositorProbe::answered, &application, [&] {
        if (!closing) {
            next();
        }
    });
    QObject::connect(&compositor, &Orla::CompositorProbe::gone, &application, [] {
        qCInfo(lcSession, "The compositor is gone, and the session with it");
        QCoreApplication::quit();
    });

    QProcess recovery;
    recovery.setProcessChannelMode(QProcess::ForwardedChannels);
    recovery.setStandardInputFile(QProcess::nullDevice());
    recovery.setProgram(QCoreApplication::applicationDirPath() + "/orla-recovery"_L1);
    recovery.setChildProcessModifier([] { Orla::releaseSignals(); });
    const auto openLater = [&] {
        QTimer::singleShot(Orla::RestartPolicy::pause, &shell, [&] { onceThere([&open] { open(true); }); });
    };
    const auto ask = [&](const QStringList &missing) {
        qCWarning(lcSession) << "The shell does not open. Asking the person what to do. Missing libraries:" << missing;
        recovery.setArguments(missing);
        recovery.start(QProcess::ReadOnly);
    };
    const auto recovered = [&](int code) {
        if (closing || code == Orla::PersonLeft) {
            QCoreApplication::quit();
        } else if (code == Orla::OpenAgain) {
            policy = {};
            open(false);
        } else if (code == Orla::cannotLoad) {
            // Nothing of Orla can be shown. The login is the only place from where the person can go on.
            qCCritical(lcSession, "Neither the shell nor its recovery can be loaded. The session ends");
            QCoreApplication::exit(Orla::PartsMissing);
        } else {
            openLater();
        }
    };
    QObject::connect(&recovery, &QProcess::finished, &application, [&](int code, QProcess::ExitStatus status) {
        recovered(status == QProcess::NormalExit ? code : -1);
    });
    QObject::connect(&recovery, &QProcess::errorOccurred, &application, [&](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            recovered(-1);
        }
    });

    const auto failed = [&] {
        const auto step = policy.failed(std::chrono::milliseconds(opened.elapsed()));
        if (step == Orla::RestartPolicy::Step::Ask) {
            onceThere([&ask] { ask({}); });
            return;
        }
        const bool safe = step == Orla::RestartPolicy::Step::OpenSafe;
        onceThere([&open, safe] {
            qCWarning(lcSession) << "The shell failed. Opening it again" << (safe ? "in the safe mode" : "");
            open(safe);
        });
    };
    QObject::connect(&shell, &QProcess::finished, &application, [&](int code, QProcess::ExitStatus status) {
        if (closing || (status == QProcess::NormalExit && code == Orla::PersonLeft)) {
            QCoreApplication::quit();
        } else if (status == QProcess::NormalExit && code == Orla::CompositorRefused) {
            QCoreApplication::exit(code);
        } else if (status == QProcess::NormalExit && code == Orla::OpenAgain) {
            policy = {};
            open(false);
        } else if (const QStringList missing =
                       code == Orla::cannotLoad ? Orla::missingLibraries(shell.program()) : QStringList();
                   !missing.isEmpty()) {
            // It would not open the next time either.
            ask(missing);
        } else {
            failed();
        }
    });
    QObject::connect(&shell, &QProcess::errorOccurred, &application, [&](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            failed();
        }
    });
    Orla::closeOnSignals(application, [&] {
        closing = true;
        if (recovery.state() != QProcess::NotRunning) {
            recovery.terminate();
            QTimer::singleShot(std::chrono::seconds(1), &recovery, &QProcess::kill);
        } else if (shell.state() == QProcess::NotRunning) {
            QCoreApplication::quit();
        } else {
            shell.terminate();
            QTimer::singleShot(std::chrono::seconds(3), &shell, &QProcess::kill);
        }
    });
    open(false);
    return QCoreApplication::exec();
}
