#include "command_channel.h"
#include "kwin_window_source.h"
#include "nested_session_guard.h"
#include "service_entries.h"
#include "window_list_model.h"

#include <QGuiApplication>
#include <QProcessEnvironment>
#include <QQmlApplicationEngine>
#include <QTextStream>

#include <cstdlib>
#include <memory>

using namespace Qt::StringLiterals;

namespace {

constexpr int refusedExitCode = 3;

int refuse(const QString &reason)
{
    // Written directly: Qt logging may go to the journal instead of the terminal.
    QTextStream(stderr) << "orla-window-list: refusing to start: " << reason << Qt::endl;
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

    orla::proof::KWinWindowSource source;
    orla::proof::WindowListModel model(source, orla::proof::AppIdentity(orla::proof::installedEntries()));

    std::unique_ptr<orla::proof::CommandChannel> commands;
    if (QCoreApplication::arguments().contains("--commands"_L1)) {
        commands = std::make_unique<orla::proof::CommandChannel>(model);
    }

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &application,
        [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.setInitialProperties({{u"windows"_s, QVariant::fromValue(&model)}});
    engine.loadFromModule("Orla.WindowList"_L1, "Main"_L1);
    return QGuiApplication::exec();
}
