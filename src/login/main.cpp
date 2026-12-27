#include "compositor_check.h"
#include "own_files.h"
#include "power_actions.h"

#include <QGuiApplication>
#include <QLoggingCategory>
#include <QQmlApplicationEngine>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcEntrance, "orla.login.program")

// The login screen, for greetd (ADR 0017). It runs in an account of its own, inside of a compositor that only has this
// program. It knows no password: it carries what the person writes to greetd, which asks PAM.
int main(int argc, char **argv)
{
    QGuiApplication::setApplicationName(u"orla-login"_s);
    // Without this, a lost connection to the compositor would make Qt look for an X server.
    qputenv("QT_QPA_PLATFORM", "wayland");
    qunsetenv("QT_WAYLAND_RECONNECT");
    // The text of a password does not go through another program.
    qunsetenv("QT_IM_MODULE");
    qputenv("QT_IM_MODULES", "compose");
    // And it would open the portals, which are of no use here.
    qputenv("QT_NO_XDG_DESKTOP_PORTAL", "1");
    if (qEnvironmentVariableIsEmpty("GREETD_SOCK")) {
        qCCritical(lcEntrance) << "Only greetd starts the login screen";
        return 1;
    }
    QGuiApplication::setQuitOnLastWindowClosed(false);
    const QGuiApplication application(argc, argv);

    const QStringList missing = Orla::missingInterfaces({"zwlr_layer_shell_v1"});
    if (!missing.isEmpty()) {
        qCCritical(lcEntrance) << "This compositor does not have" << missing;
        return 1;
    }
    QQmlApplicationEngine engine;
    Orla::findOwnModules(engine);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &application, [] { QCoreApplication::exit(1); },
        Qt::QueuedConnection);
    engine.loadFromModule("Orla.Login", "Main");
    return QGuiApplication::exec();
}
