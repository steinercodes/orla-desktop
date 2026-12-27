#include "app_host.h"

#include "icon_provider.h"
#include "own_files.h"

#include <KDBusService>
#include <KSignalHandler>
#include <KWindowSystem>

#include <QCommandLineParser>
#include <QDir>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QQmlApplicationEngine>
#include <QQmlEngine>
#include <QUrl>

#include <algorithm>
#include <csignal>

using namespace Qt::StringLiterals;

namespace Orla
{
AppHost &AppHost::instance()
{
    static AppHost host;
    return host;
}

AppHost *AppHost::create(QQmlEngine *, QJSEngine *)
{
    AppHost *host = &instance();
    QJSEngine::setObjectOwnership(host, QJSEngine::CppOwnership);
    return host;
}

void AppHost::request(const QStringList &arguments, const QString &purpose)
{
    if (m_windows.isEmpty()) {
        openWindow(arguments, purpose);
        return;
    }
    m_arguments = arguments;
    m_purpose = purpose;
    Q_EMIT requested();
}

void AppHost::setMaker(const std::function<void()> &maker)
{
    m_maker = maker;
}

void AppHost::openWindow(const QStringList &arguments, const QString &purpose)
{
    m_arguments = arguments;
    m_purpose = purpose;
    if (m_maker) {
        m_maker();
    }
}

void AppHost::add(QQuickWindow *window)
{
    if (!window || m_windows.contains(window)) {
        return;
    }
    m_windows.prepend(window);
    connect(window, &QObject::destroyed, this, &AppHost::forget);
    // Only by being closed: one that is minimized is still visible for Qt.
    connect(window, &QWindow::visibleChanged, this, [this, window](bool isVisible) {
        if (!isVisible) {
            forget(window);
            window->deleteLater();
        }
    });
    connect(window, &QWindow::activeChanged, this, [this, window] {
        if (window->isActive()) {
            prefer(window);
        }
    });
    Q_EMIT frontChanged();
}

void AppHost::setStays(bool stays)
{
    QGuiApplication::setQuitOnLastWindowClosed(!stays);
    if (!stays && m_windows.isEmpty()) {
        QCoreApplication::quit();
    }
}

void AppHost::prefer(QQuickWindow *window)
{
    if (window != front() && m_windows.removeOne(window)) {
        m_windows.prepend(window);
        Q_EMIT frontChanged();
    }
}

void AppHost::forget(QObject *window)
{
    const QQuickWindow *before = front();
    m_windows.removeIf([window](const QQuickWindow *one) { return one == window; });
    if (front() != before) {
        Q_EMIT frontChanged();
    }
}

void AppHost::bringToFront(QQuickWindow *window) const
{
    if (window) {
        KWindowSystem::updateStartupId(window);
        KWindowSystem::activateWindow(window);
    }
}

namespace
{
QStringList addresses(const QStringList &arguments, const QString &folder)
{
    QStringList result;
    for (const QString &argument : arguments) {
        result.append(QUrl::fromUserInput(argument, folder, QUrl::AssumeLocalFile).toString());
    }
    return result;
}
} // namespace

int runApplication(int argc, char **argv, const AppIdentity &identity)
{
    const QString id = u"org.orla."_s + identity.name;
    // KIO writes the name of every file that it copies. What a person has is not for the journal.
    QLoggingCategory::setFilterRules(u"kf.*.debug=false"_s);
    QGuiApplication application(argc, argv);
    // KDBusService makes its name of these two.
    QGuiApplication::setOrganizationDomain(u"orla.org"_s);
    QGuiApplication::setApplicationName(identity.name);
    QGuiApplication::setDesktopFileName(id);

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addPositionalArgument(identity.usage, {}, u'[' + identity.usage + u']');
    const QCommandLineOption another(u"new-window"_s, u"Open another window"_s);
    if (identity.hasManyWindows) {
        parser.addOption(another);
    }
    for (const QString &purpose : identity.purposes) {
        parser.addOption(QCommandLineOption(purpose));
    }
    parser.process(application);

    // When it is already open, this gives it the arguments and ends the program here. Without a session bus, it is one
    // more window, which is better than none.
    const KDBusService service(KDBusService::Unique | KDBusService::NoExitOnFailure);
    AppHost &host = AppHost::instance();
    const auto take = [&](const QString &folder) {
        const QStringList given = parser.positionalArguments();
        const QStringList arguments = identity.opensFiles ? addresses(given, folder) : given;
        const auto purpose =
            std::ranges::find_if(identity.purposes, [&](const QString &one) { return parser.isSet(one); });
        const QString asked = purpose != identity.purposes.cend() ? *purpose : QString();
        if (identity.hasManyWindows && parser.isSet(another)) {
            host.openWindow(arguments, asked);
        } else {
            host.request(arguments, asked);
        }
    };
    QObject::connect(&service, &KDBusService::activateRequested, &host,
                     [&](const QStringList &arguments, const QString &folder) {
                         // Without even the name of the program, when another one asks for it on the bus.
                         parser.parse(arguments.isEmpty() ? QStringList(identity.name) : arguments);
                         take(folder);
                     });

    QQmlApplicationEngine engine;
    findOwnModules(engine);
    engine.addImageProvider(u"application"_s, new IconProvider);
    if (identity.prepare) {
        identity.prepare(engine);
    }
    // The end of the session, or a person in a terminal: the windows close as by hand, and keep what they have.
    KSignalHandler::self()->watchSignal(SIGTERM);
    KSignalHandler::self()->watchSignal(SIGINT);
    QObject::connect(KSignalHandler::self(), &KSignalHandler::signalReceived, &application, &QCoreApplication::quit);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &application, [] { QCoreApplication::exit(1); },
        Qt::QueuedConnection);
    host.setMaker([&engine, module = identity.module] { engine.loadFromModule(module, "Main"); });
    take(QDir::currentPath());
    const int result = QGuiApplication::exec();
    host.setMaker({});
    return result;
}
} // namespace Orla
