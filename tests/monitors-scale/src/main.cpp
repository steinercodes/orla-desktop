#include "nested_session_guard.h"
#include "output_model.h"
#include "primary_output_monitor.h"
#include "property_channel.h"

#include <QGuiApplication>
#include <QProcessEnvironment>
#include <QQmlApplicationEngine>
#include <QScreen>
#include <QTextStream>
#include <QUrl>

#include <cstdlib>
#include <memory>

using namespace Qt::StringLiterals;
using namespace orla::proof;

namespace {

constexpr int refusedExitCode = 3;

int refuse(const QString &reason)
{
    // Written directly: Qt logging may go to the journal instead of the terminal.
    QTextStream(stderr) << "orla-monitors: refusing to start: " << reason << Qt::endl;
    return refusedExitCode;
}

QStringList screenNames()
{
    QStringList names;
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (const QScreen *screen : screens) {
        names.append(screen->name());
    }
    return names;
}

} // namespace

int main(int argc, char *argv[])
{
    if (const auto reason = displayRefusal(QProcessEnvironment::systemEnvironment())) {
        return refuse(*reason);
    }

    // Restrict Qt to Wayland so a failed connection cannot fall back to an X server.
    qputenv("QT_QPA_PLATFORM", "wayland");
    // The private bus cannot start the helper service that libkscreen uses otherwise.
    qputenv("KSCREEN_BACKEND_INPROCESS", "1");
    QGuiApplication application(argc, argv);
    // Losing every monitor for a moment must not end the shell.
    QGuiApplication::setQuitOnLastWindowClosed(false);
    if (const auto reason = platformRefusal(QGuiApplication::platformName())) {
        return refuse(*reason);
    }

    OutputModel outputs;
    const auto followScreens = [&outputs] { outputs.setOutputs(screenNames()); };
    // Direct connections: the surfaces of a removed screen must be gone before Qt moves them to another one.
    QObject::connect(&application, &QGuiApplication::screenAdded, &outputs, followScreens);
    QObject::connect(&application, &QGuiApplication::screenRemoved, &outputs, followScreens);
    followScreens();

    PrimaryOutputMonitor primary;
    QObject::connect(&primary, &PrimaryOutputMonitor::primaryChanged, &outputs, &OutputModel::setPrimary);
    QObject::connect(&primary, &PrimaryOutputMonitor::unavailable, &outputs, [&outputs](const QString &reason) {
        qWarning("Primary monitor unknown, using the first one: %ls", qUtf16Printable(reason));
        outputs.setPrimary(screenNames().value(0));
    });

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral(ORLA_QML_DIR));
    engine.setInitialProperties({{u"designDirectory"_s, QUrl::fromLocalFile(QStringLiteral(ORLA_DESIGN_DIR "/"))},
                                 {u"outputs"_s, QVariant::fromValue(&outputs)}});
    engine.loadFromModule("Orla.Monitors"_L1, "Main"_L1);
    if (engine.rootObjects().isEmpty()) {
        return EXIT_FAILURE;
    }

    std::unique_ptr<PropertyChannel> channel;
    if (QCoreApplication::arguments().contains("--commands"_L1)) {
        channel = std::make_unique<PropertyChannel>(*engine.rootObjects().constFirst());
    }
    return QGuiApplication::exec();
}
