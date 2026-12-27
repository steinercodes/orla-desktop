#include "nested_session_guard.h"
#include "property_channel.h"

#include <QGuiApplication>
#include <QProcessEnvironment>
#include <QQmlApplicationEngine>
#include <QTextStream>
#include <QUrl>

#include <cstdlib>
#include <memory>

using namespace Qt::StringLiterals;

namespace {

constexpr int refusedExitCode = 3;

int refuse(const QString &reason)
{
    // Written directly: Qt logging may go to the journal instead of the terminal.
    QTextStream(stderr) << "orla-glass: refusing to start: " << reason << Qt::endl;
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
    engine.addImportPath(QStringLiteral(ORLA_QML_DIR));
    engine.setInitialProperties({{u"designDirectory"_s, QUrl::fromLocalFile(QStringLiteral(ORLA_DESIGN_DIR "/"))}});
    engine.loadFromModule("Orla.Glass"_L1, "Main"_L1);
    if (engine.rootObjects().isEmpty()) {
        return EXIT_FAILURE;
    }

    std::unique_ptr<orla::proof::PropertyChannel> channel;
    if (QCoreApplication::arguments().contains("--commands"_L1)) {
        channel = std::make_unique<orla::proof::PropertyChannel>(*engine.rootObjects().constFirst());
    }
    return QGuiApplication::exec();
}
