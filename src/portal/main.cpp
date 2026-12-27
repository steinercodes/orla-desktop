#include "access_portal.h"
#include "active_share.h"
#include "app_catalog.h"
#include "app_chooser_portal.h"
#include "choices.h"
#include "compositor_check.h"
#include "consent_queue.h"
#include "file_chooser_portal.h"
#include "icon_provider.h"
#include "inhibit_portal.h"
#include "kwin_workspace.h"
#include "last_folders.h"
#include "notice_messenger.h"
#include "notification_portal.h"
#include "own_files.h"
#include "permission_policy.h"
#include "screencast_portal.h"
#include "screenshot_portal.h"
#include "settings_portal.h"
#include "sharing_notices.h"
#include "thumbnails.h"

#include <KWaylandExtras>
#include <KWindowSystem>

#include <QDBusConnection>
#include <QFuture>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QScreen>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

Q_LOGGING_CATEGORY(lcPortal, "orla.portal")

namespace
{
constexpr auto readingTime = 600ms; // As in QuestionContent.qml of the shell.

QList<Orla::Choice> currentMonitors()
{
    QList<Orla::Choice> monitors;
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (const QScreen *screen : screens) {
        // Without any monitor, Qt keeps one that has no name.
        if (!screen->name().isEmpty()) {
            const QSizeF size = QSizeF(screen->size()) * screen->devicePixelRatio();
            const QString model = screen->model().simplified();
            monitors.append({.id = screen->name(),
                             .kind = Orla::ChoiceKind::Monitor,
                             .name = model.isEmpty() || model == screen->name()
                                         ? screen->name()
                                         : u"%1 (%2)"_s.arg(model, screen->name()),
                             .detail = u"%1 × %2"_s.arg(qRound(size.width())).arg(qRound(size.height()))});
        }
    }
    return monitors;
}

void makeToken(QQuickWindow *window, const QString &application, const std::function<void(const QString &)> &work)
{
    KWaylandExtras::xdgActivationToken(window, application).then(window, work).onCanceled(window, [work] { work({}); });
}

// The window with the files, over the one of the application. All of it is only loaded when somebody asks.
bool showChooser(QQmlEngine &engine, Orla::FileChoice *choice, const QString &parentWindow)
{
    if (!engine.imageProvider(u"thumbnail"_s)) {
        engine.addImageProvider(u"thumbnail"_s, new Orla::ThumbnailProvider);
    }
    QQmlComponent component(&engine, "Orla.FilesApp", "ChooserWindow");
    auto *window = qobject_cast<QQuickWindow *>(
        component.createWithInitialProperties({{u"choice"_s, QVariant::fromValue(choice)}, {u"visible"_s, false}}));
    if (!window) {
        qCWarning(lcPortal) << component.errors();
        return false;
    }
    choice->setParent(window);
    if (constexpr auto kind = "wayland:"_L1; parentWindow.startsWith(kind)) {
        KWindowSystem::setMainWindow(window, parentWindow.sliced(kind.size()));
    }
    window->show();
    window->requestActivate();
    return true;
}
} // namespace

// What the applications ask to the desktop through the portal service: the questions about it, and its answers. It is
// not a part of the shell, because KWin leaves the windows of the program that asks out of what is shared.
int main(int argc, char **argv)
{
    QGuiApplication::setApplicationName(u"orla-portal"_s);
    QGuiApplication::setDesktopFileName(u"orla-portal"_s);
    QGuiApplication::setQuitOnLastWindowClosed(false);
    QCoreApplication::setQuitLockEnabled(false);
    // Without this, a lost connection to the compositor would make Qt look for an X server.
    qputenv("QT_QPA_PLATFORM", "wayland");
    // It ends with the compositor, and the bus opens it again when somebody asks: nothing that was shared goes on.
    qunsetenv("QT_WAYLAND_RECONNECT");
    // KIO writes the name of every file that it changes. What a person has is not for the journal.
    QLoggingCategory::setFilterRules(u"kf.*.debug=false"_s);
    const QGuiApplication application(argc, argv);

    const QStringList missing = Orla::missingInterfaces({"zwlr_layer_shell_v1"});
    if (!missing.isEmpty()) {
        qCCritical(lcPortal) << "Orla needs its own session. This compositor does not have" << missing;
        return 1;
    }

    const Orla::AppCatalog catalog;
    const Orla::KWinWorkspace workspace;
    Orla::Choices choices(workspace, catalog);
    const auto readMonitors = [&choices] { choices.setMonitors(currentMonitors()); };
    QObject::connect(&catalog, &Orla::AppCatalog::changed, &application, &Orla::IconProvider::lookAgain);
    QObject::connect(&application, &QGuiApplication::screenAdded, &choices, readMonitors);
    QObject::connect(&application, &QGuiApplication::screenRemoved, &choices, readMonitors, Qt::QueuedConnection);
    readMonitors();

    Orla::ConsentQueue consent(readingTime);
    consent.setTokenMaker(makeToken);
    Orla::ActiveShares shares;
    Orla::SharedAppearance appearance;
    Orla::NoticeMessenger messenger(QDBusConnection::sessionBus());

    QQmlApplicationEngine engine;
    Orla::findOwnModules(engine);
    engine.addImageProvider(u"application"_s, new Orla::IconProvider);
    engine.setInitialProperties({{u"consent"_s, QVariant::fromValue(&consent)},
                                 {u"choices"_s, QVariant::fromValue(&choices)},
                                 {u"shares"_s, QVariant::fromValue(&shares)},
                                 {u"appearance"_s, QVariant::fromValue(&appearance)}});
    engine.loadFromModule("Orla.Portal", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    // After the interface, which brings the translation of their texts and the appearance.
    QObject portal;
    new Orla::AccessPortal(consent, &portal);
    new Orla::ScreenshotPortal(consent, choices, &portal);
    new Orla::ScreenCastPortal(consent, choices, shares, &portal);
    new Orla::AppChooserPortal(consent, choices, &portal);
    Orla::LastFolders folders(KSharedConfig::openStateConfig(u"orla-portalstaterc"_s));
    new Orla::FileChooserPortal(
        choices, folders,
        [&engine](Orla::FileChoice *choice, const QString &parent) { return showChooser(engine, choice, parent); },
        &portal);
    new Orla::SettingsPortal(appearance, &portal);
    new Orla::NotificationPortal(messenger, choices, &portal);
    new Orla::InhibitPortal(choices, &portal);
    const Orla::SharingNotices sharing(messenger, shares);

    // The name comes last: whoever sees it can already use the portal.
    Orla::askUnidentifiedProgramsEveryTime([&portal] {
        QDBusConnection bus = QDBusConnection::sessionBus();
        if (!bus.registerObject(u"/org/freedesktop/portal/desktop"_s, &portal, QDBusConnection::ExportAdaptors) ||
            !bus.registerService(u"org.freedesktop.impl.portal.desktop.orla"_s)) {
            qCCritical(lcPortal) << "D-Bus:" << bus.lastError().name();
            QCoreApplication::exit(1);
        }
    });
    return QGuiApplication::exec();
}
