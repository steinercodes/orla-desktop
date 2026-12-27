#include "own_files.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>

using namespace Qt::StringLiterals;

// Asks the person what to do when the shell does not open. orla-session starts it, and reads the answer from its exit
// code, which is one of exit_codes.h.
//
// Usage: orla-recovery [LIBRARY...], with the libraries that the shell does not find.
int main(int argc, char **argv)
{
    // Without this, a lost connection to the compositor would make Qt look for an X server.
    qputenv("QT_QPA_PLATFORM", "wayland");
    qunsetenv("QT_WAYLAND_RECONNECT");
    // It would open the portals, which are not needed here.
    qputenv("QT_NO_XDG_DESKTOP_PORTAL", "1");
    QGuiApplication::setApplicationName(u"orla-recovery"_s);
    QGuiApplication::setDesktopFileName(u"orla-recovery"_s);
    // The window has its own answer for this.
    QGuiApplication::setQuitOnLastWindowClosed(false);
    const QGuiApplication application(argc, argv);

    QQmlApplicationEngine engine;
    Orla::findOwnModules(engine);
    engine.setInitialProperties({{u"missing"_s, QCoreApplication::arguments().sliced(1)}});
    engine.loadFromModule("Orla.Recovery", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    // It has no desktop entry, from which the frame of the window would take the symbol. This one comes with the
    // module.
    QGuiApplication::setWindowIcon(QIcon(u":/qt/qml/Orla/icons/launcher.svg"_s));
    return QGuiApplication::exec();
}
