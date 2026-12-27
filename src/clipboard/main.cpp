#include "clipboard_keeper.h"

#include <KSystemClipboard>
#include <QGuiApplication>
#include <QSocketNotifier>

#include <array>

#include <unistd.h>

using namespace Qt::StringLiterals;

// orla-clipboard: keeps what was copied when the program that copied it ends (spec 0038). It is a program of its own
// because reading a copy waits for whoever made it, and the shell never waits. It ends with the standard input, so that
// it never outlives the shell.
int main(int argc, char **argv)
{
    QGuiApplication::setApplicationName(u"orla-clipboard"_s);
    // Without this, a lost connection to the compositor would make Qt look for an X server.
    qputenv("QT_QPA_PLATFORM", "wayland");
    qunsetenv("QT_WAYLAND_RECONNECT");
    // It has no window, and needs neither what helps to write nor the look of others.
    qputenv("QT_IM_MODULES", "compose");
    qunsetenv("QT_IM_MODULE");
    qputenv("QT_NO_XDG_DESKTOP_PORTAL", "1");
    QGuiApplication::setDesktopSettingsAware(false);
    QGuiApplication::setQuitOnLastWindowClosed(false);
    const QGuiApplication application(argc, argv);

    QSocketNotifier input(STDIN_FILENO, QSocketNotifier::Read);
    QObject::connect(&input, &QSocketNotifier::activated, &application, [] {
        std::array<char, 64> unused{};
        if (::read(STDIN_FILENO, unused.data(), unused.size()) <= 0) {
            QGuiApplication::quit();
        }
    });
    const Orla::ClipboardKeeper keeper(*KSystemClipboard::instance());
    return QGuiApplication::exec();
}
