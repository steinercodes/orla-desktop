#include "background_programs.h"
#include "clipboard_program.h"
#include "compositor_check.h"
#include "exit_codes.h"
#include "folder_shower.h"
#include "heartbeat.h"
#include "icon_provider.h"
#include "notices.h"
#include "own_files.h"
#include "permissions.h"
#include "sent_pictures.h"
#include "shell.h"
#include "sound.h"
#include "stored_values.h"
#include "thumbnails.h"

#include <QCommandLineParser>
#include <QDeadlineTimer>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QQmlApplicationEngine>

#include <optional>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcStart, "orla.shell")

namespace
{
// Of the environment, with another value only for Qt in this program.
class Variable
{
public:
    Variable(const char *name, const QByteArray &value)
        : m_name(name), m_before(qEnvironmentVariableIsSet(name) ? std::optional(qgetenv(name)) : std::nullopt)
    {
        value.isEmpty() ? qunsetenv(name) : qputenv(name, value);
    }
    void restore() const
    {
        m_before ? qputenv(m_name, *m_before) : qunsetenv(m_name);
    }

private:
    const char *m_name;
    std::optional<QByteArray> m_before;
};
} // namespace

// The bar, the dock, the wallpaper and the menus of Orla. "orla-session" keeps it open.
int main(int argc, char **argv)
{
    QGuiApplication::setApplicationName(u"orla-shell"_s);
    QGuiApplication::setDesktopFileName(u"orla-shell"_s);
    // The library of polkit writes every step of a conversation there, and the ones of files the names of these. All of
    // the messages of Orla have a category.
    QLoggingCategory::setFilterRules(u"default.debug=false\nkf.*.debug=false"_s);
    // The window of a monitor that left closes before the one of the next monitor opens.
    QGuiApplication::setQuitOnLastWindowClosed(false);
    // An application that was started is not a reason to end.
    QCoreApplication::setQuitLockEnabled(false);
    // Without this, a lost connection to the compositor would make Qt look for an X server.
    const Variable platform("QT_QPA_PLATFORM", "wayland");
    // It ends with the compositor, and "orla-session" opens it again: what it knows about the windows and the desktops
    // is of the one that failed.
    const Variable reconnect("QT_WAYLAND_RECONNECT", {});
    QGuiApplication application(argc, argv);
    const Orla::HeartbeatSender heartbeat;
    // The applications that it opens choose for themselves.
    platform.restore();
    reconnect.restore();

    QCommandLineParser parser;
    parser.addHelpOption();
    const QCommandLineOption safe(u"safe"_s, u"Use the default preferences, without glass, and store nothing."_s);
    parser.addOption(safe);
    const QCommandLineOption first(u"session-start"_s,
                                   u"Also open what the person chose for the start of the session."_s);
    parser.addOption(first);
    parser.process(application);
    if (parser.isSet(safe)) {
        Orla::useDefaultPreferences();
    }

    const QStringList missing = Orla::missingInterfaces({"zwlr_layer_shell_v1"});
    if (!missing.isEmpty()) {
        qCCritical(lcStart) << "Orla needs its own session. This compositor does not have" << missing;
        return Orla::CompositorRefused;
    }

    const Orla::ClipboardProgram clipboard;
    QQmlApplicationEngine engine;
    Orla::findOwnModules(engine);
    engine.addImageProvider(u"application"_s, new Orla::IconProvider);
    engine.addImageProvider(u"thumbnail"_s, new Orla::ThumbnailProvider);
    using Orla::SentPictures;
    engine.addImageProvider(
        u"notice"_s, new SentPictures(Orla::SentPicture::Photo, [&engine](const QString &id) {
            return engine.singletonInstance<Orla::Notices *>("Orla.Services", "Notices")->picture(id);
        }));
    engine.addImageProvider(
        u"program"_s, new SentPictures(Orla::SentPicture::Icon, [&engine](const QString &id) {
            return engine.singletonInstance<Orla::BackgroundPrograms *>("Orla.Services", "BackgroundPrograms")
                ->picture(id);
        }));
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &application, [] { QCoreApplication::exit(1); },
        Qt::QueuedConnection);
    engine.loadFromModule("Orla.Shell", "Main");
    if (auto *shell = engine.singletonInstance<Orla::Shell *>("Orla.Shell", "Shell")) {
        engine.singletonInstance<Orla::Notices *>("Orla.Services", "Notices")
            ->setIdentify([shell](const QString &entry, const QString &name) {
                const Orla::AppEntry known = shell->applicationNamed(entry, name);
                return Orla::NoticeSender{.application = known.application,
                                          .name = known.name.isEmpty() ? name : known.name,
                                          .icon = known.icon,
                                          .ownIcon = known.ownIcon};
            });
        const auto recognize = [shell](const Orla::Process &process) {
            Orla::AppEntry known = shell->applicationNamed(process.entry, process.program);
            // A part of Orla asks for itself, for example to open a disc.
            if (known.name.isEmpty() && process.program == "orla-shell"_L1) {
                known.name = u"Orla"_s;
            }
            return Orla::KnownProgram{
                .application = known.application, .name = known.name, .icon = known.icon, .ownIcon = known.ownIcon};
        };
        engine.singletonInstance<Orla::BackgroundPrograms *>("Orla.Services", "BackgroundPrograms")
            ->setRecognize(recognize);
        engine.singletonInstance<Orla::Permissions *>("Orla.Services", "Permissions")->setRecognize(recognize);
        engine.singletonInstance<Orla::Sound *>("Orla.Services", "Sound")->setRecognize(recognize);
        new Orla::FolderShower(
            {.showFolders = [shell](const auto &folders, const QString &token) { shell->showFolders(folders, token); },
             .showFiles = [shell](const auto &files, bool withProperties,
                                  const QString &token) { shell->showFiles(files, withProperties, token); }},
            shell);
        if (parser.isSet(first)) {
            // Once there is an output, which the sound server only finds after it starts. Unless it takes so long that
            // the person is already doing something else.
            auto *sound = engine.singletonInstance<Orla::Sound *>("Orla.Services", "Sound");
            auto *greeting = new QObject(shell);
            QObject::connect(sound, &Orla::Sound::changed, greeting,
                             [sound, greeting, limit = QDeadlineTimer(std::chrono::seconds(10))] {
                                 if (!limit.hasExpired() && sound->output().id.isEmpty()) {
                                     return;
                                 }
                                 QObject::disconnect(sound, nullptr, greeting, nullptr);
                                 greeting->deleteLater();
                                 if (!limit.hasExpired()) {
                                     sound->play(u"enter"_s);
                                 }
                             });
            shell->openAtStart();
        }
    }
    return QGuiApplication::exec();
}
