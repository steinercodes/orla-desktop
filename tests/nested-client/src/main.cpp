#include "nested_session_guard.h"

#include <QGuiApplication>
#include <QProcessEnvironment>
#include <QQmlApplicationEngine>
#include <QTextStream>

#include <cstdlib>

using namespace Qt::StringLiterals;

namespace {

constexpr int refusedExitCode = 3;

int refuse(const QString &reason)
{
    // Written directly: Qt logging may go to the journal instead of the terminal.
    QTextStream(stderr) << "orla-nested-client: refusing to start: " << reason << Qt::endl;
    return refusedExitCode;
}

} // namespace

int main(int argc, char *argv[])
{
    const QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    if (const auto reason = orla::proof::displayRefusal(environment)) {
        return refuse(*reason);
    }

    // Restrict Qt to Wayland so a failed connection cannot fall back to an X server.
    qputenv("QT_QPA_PLATFORM", "wayland");
    QGuiApplication application(argc, argv);
    if (const auto reason = orla::proof::platformRefusal(QGuiApplication::platformName())) {
        return refuse(*reason);
    }

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &application,
        [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.setInitialProperties({{u"socketName"_s, environment.value(u"WAYLAND_DISPLAY"_s)}});
    engine.loadFromModule("Orla.NestedClient"_L1, "Main"_L1);
    return QGuiApplication::exec();
}
