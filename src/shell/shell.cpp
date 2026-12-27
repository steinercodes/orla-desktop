#include "shell.h"

#include "activation_token.h"
#include "app_identity.h"
#include "app_search.h"
#include "autostart.h"
#include "default_applications.h"
#include "desktop_settings.h"
#include "exit_codes.h"
#include "icon_provider.h"
#include "kwin_workspace.h"
#include "output_monitor.h"
#include "places.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLoggingCategory>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

Q_DECLARE_LOGGING_CATEGORY(lcShell)

namespace Orla
{
namespace
{
constexpr auto ownFiles = "org.orla.Files"_L1;
// Another program could ask for as many as it wants.
constexpr qsizetype mostFolders = 5;
// VirtualDesktopManager::maximum() of KWin.
constexpr int mostDesktops = 25;

// Only the application of Orla is known to understand more than an address.
bool isOwnViewer(const AppEntry &entry)
{
    return entry.application == "org.orla.Files.desktop"_L1;
}

// As this application understands it: the others only know the trash as a whole.
QString placeFor(const AppEntry &viewer, const QUrl &place)
{
    return place.isLocalFile() ? place.toLocalFile() : isOwnViewer(viewer) ? place.toString() : u"trash:///"_s;
}
} // namespace

Shell::Shell(std::unique_ptr<AppCatalog> catalog, std::unique_ptr<Workspace> workspace, DesktopSettings &settings,
             QObject *parent)
    : QObject(parent), m_catalog(std::move(catalog)), m_workspace(std::move(workspace)), m_settings(settings),
      m_around{.catalog = *m_catalog, .preferences = settings.desktop()}
{
    m_patience.setSingleShot(true);
    m_patience.setInterval(std::chrono::seconds(5));
    connect(&m_patience, &QTimer::timeout, this, &Shell::someoneStayed);
    const QDBusConnection bus = QDBusConnection::sessionBus();
    const auto *files = new QDBusServiceWatcher(ownFiles, bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    const auto learn = [this](bool isOpen) {
        m_isFilesOpen = isOpen;
        finishClosing();
    };
    connect(files, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [learn](const QString &, const QString &, const QString &owner) { learn(!owner.isEmpty()); });
    // It may have been there before this shell, when the one before failed.
    QDBusMessage question = QDBusMessage::createMethodCall(u"org.freedesktop.DBus"_s, u"/org/freedesktop/DBus"_s,
                                                           u"org.freedesktop.DBus"_s, u"NameHasOwner"_s);
    question.setArguments({QString(ownFiles)});
    connect(new QDBusPendingCallWatcher(bus.asyncCall(question), this), &QDBusPendingCallWatcher::finished, this,
            [learn](QDBusPendingCallWatcher *answer) {
                answer->deleteLater();
                learn(QDBusPendingReply<bool>(*answer).value());
            });
    // The compositor first says that the window is no longer active, and only then gives the keyboard to the shell.
    m_inactive.setSingleShot(true);
    m_inactive.setInterval(std::chrono::milliseconds(100));
    connect(&m_inactive, &QTimer::timeout, this, &Shell::updateActive);
    connect(qGuiApp, &QGuiApplication::focusWindowChanged, &m_inactive, qOverload<>(&QTimer::start));
    m_catalog->setTerminal(m_settings.terminal());
    connect(m_catalog.get(), &AppCatalog::changed, this, [this] {
        IconProvider::lookAgain();
        update();
        Q_EMIT applicationsChanged();
    });
    connect(m_workspace.get(), &Workspace::changed, this, &Shell::update);
    connect(&m_settings, &DesktopSettings::changed, this, [this] {
        m_catalog->setTerminal(m_settings.terminal());
        update();
        Q_EMIT applicationsChanged(); // The favorites.
    });
    connect(&m_settings, &DesktopSettings::saveFailed, this,
            [this] { Q_EMIT message(tr("The change could not be saved")); });
    update();
}

Shell::~Shell() = default;

Shell *Shell::create(QQmlEngine *engine, QJSEngine *)
{
    auto *settings = engine->singletonInstance<DesktopSettings *>("Orla.Settings", "Desktop");
    if (!settings) {
        return nullptr;
    }
    auto *shell = new Shell(std::make_unique<AppCatalog>(), std::make_unique<KWinWorkspace>(), *settings, engine);
    new OutputMonitor(shell->m_outputs, shell);
    return shell;
}

bool Shell::isSafe()
{
    return usesDefaultPreferences();
}

void Shell::update()
{
    const QList<WindowInfo> known = std::exchange(m_around.windows, m_workspace->windows());
    const bool opened = std::ranges::any_of(m_around.windows, [&known](const WindowInfo &window) {
        return !std::ranges::contains(known, window.id, &WindowInfo::id);
    });
    m_around.currentDesktop = m_workspace->currentDesktop();
    const auto active = std::ranges::find_if(m_around.windows, &WindowInfo::active);
    if (active != m_around.windows.end()) {
        m_active = active->id;
        m_lastUsed = m_active;
    } else if (!m_active.isEmpty()) {
        m_inactive.start();
        if (const auto before = std::ranges::find(m_around.windows, m_active, &WindowInfo::id);
            before != m_around.windows.end()) {
            before->active = !before->minimized && before->isOn(m_around.currentDesktop);
        }
    }
    m_dock.setItems(dockEntries(m_around, m_around.preferences.arrangement.showsWindowNames()));
    const QList<DesktopInfo> desktops = m_workspace->desktops();
    if (m_arrival && desktops.size() > m_desktops.rowCount()) {
        const Arrival arrival = *m_arrival;
        m_arrival.reset();
        const auto added = std::ranges::find_if(desktops, [this](const DesktopInfo &desktop) {
            return !std::ranges::contains(m_desktops.items(), desktop.id, &DesktopInfo::id);
        });
        if (added != desktops.end()) {
            // After this update, which it would start again.
            QMetaObject::invokeMethod(
                this,
                [this, arrival, desktop = added->id] {
                    if (!arrival.window.isEmpty()) {
                        m_workspace->moveTo(arrival.window, desktop);
                    }
                    if (arrival.shown) {
                        m_workspace->activateDesktop(desktop);
                    }
                },
                Qt::QueuedConnection);
        }
    }
    m_desktops.setItems(desktops);
    m_applicationCount = dockApplications(m_around);
    finishClosing();
    Q_EMIT changed();
    if (opened) {
        Q_EMIT windowOpened();
    }
}

// Without a window of the shell that has the keyboard, no window is active at all.
void Shell::updateActive()
{
    const QList<WindowInfo> windows = m_workspace->windows();
    if (!m_active.isEmpty() && !QGuiApplication::focusWindow() && std::ranges::none_of(windows, &WindowInfo::active)) {
        m_active.clear();
        update();
    }
}

QList<WindowInfo> Shell::windows() const
{
    QList<WindowInfo> result;
    std::ranges::copy_if(m_around.windows, std::back_inserter(result),
                         [this](const WindowInfo &window) { return window.isOn(m_around.currentDesktop); });
    return result;
}

QList<WindowInfo> Shell::windowsOn(const QString &output, const QString &desktop) const
{
    QList<WindowInfo> result;
    std::ranges::copy_if(m_around.windows, std::back_inserter(result), [&](const WindowInfo &window) {
        return window.isOn(desktop) && m_outputs.of(window.geometry).name == output;
    });
    return result;
}

QVariantList Shell::desktopStates() const
{
    QVariantList result;
    for (const DesktopInfo &desktop : m_desktops.items()) {
        const auto windows = std::ranges::count_if(
            m_around.windows, [&desktop](const WindowInfo &window) { return window.isOn(desktop.id); });
        result.append(QVariantMap{{u"id"_s, desktop.id},
                                  {u"name"_s, desktop.name},
                                  {u"windows"_s, static_cast<int>(windows)},
                                  {u"current"_s, desktop.id == m_around.currentDesktop}});
    }
    return result;
}

WindowInfo Shell::activeWindow() const
{
    const auto found = std::ranges::find_if(m_around.windows, &WindowInfo::active);
    return found == m_around.windows.end() ? WindowInfo() : *found;
}

WindowInfo Shell::window(const QString &id) const
{
    const auto found = std::ranges::find(m_around.windows, id, &WindowInfo::id);
    return found == m_around.windows.end() ? WindowInfo() : *found;
}

AppEntry Shell::applicationOf(const QString &window) const
{
    const WindowInfo info = this->window(window);
    return info.id.isEmpty() ? AppEntry() : entryOfWindow(m_around, info);
}

ScreenPart Shell::locate(const QString &window, const QPointF &position) const
{
    const WindowInfo info = this->window(window);
    if (info.id.isEmpty()) {
        return {};
    }
    const QPoint point = info.geometry.topLeft() + position.toPoint();
    const Output output = m_outputs.at(point);
    return output.name.isEmpty()
               ? ScreenPart()
               : ScreenPart{.output = output.name, .area = {point - output.geometry.topLeft(), QSize(1, 1)}};
}

QString Shell::outputOf(const QString &window) const
{
    const WindowInfo info = this->window(window);
    return info.id.isEmpty() ? QString() : m_outputs.of(info.geometry).name;
}

QList<DesktopInfo> Shell::otherDesktops(const WindowInfo &window) const
{
    QList<DesktopInfo> result = m_desktops.items();
    result.removeIf([&window](const DesktopInfo &desktop) {
        return window.desktops.size() == 1 && window.desktops.constFirst() == desktop.id;
    });
    return result;
}

AppEntry Shell::activeApplication() const
{
    const WindowInfo active = activeWindow();
    if (active.id.isEmpty()) {
        return {};
    }
    const QString id = entryOfWindow(m_around, active).id;
    const QList<AppEntry> open = dockEntries(m_around, false);
    const auto found = std::ranges::find(open, id, &AppEntry::id);
    return found == open.end() ? AppEntry() : *found;
}

ScreenLayout Shell::layout(const Arrangement &arrangement, const QRect &screen, int applications, bool hasDock) const
{
    return screenLayout(arrangement, screen.size(), applications, hasDock);
}

bool Shell::isCovered(const QRect &area) const
{
    return std::ranges::any_of(m_around.windows, [this, &area](const WindowInfo &window) {
        return !window.minimized && window.isOn(m_around.currentDesktop) && window.geometry.intersects(area);
    });
}

QList<AppEntry> Shell::applications(const QString &search) const
{
    return entriesOf(m_around, searchApplications(m_catalog->applications(), search));
}

QList<AppEntry> Shell::favorites() const
{
    return favoriteEntries(m_around);
}

AppEntry Shell::application(const QString &id) const
{
    const Application *application = id.isEmpty() ? nullptr : m_catalog->find(id);
    return application ? entriesOf(m_around, {*application}).value(0) : AppEntry();
}

AppEntry Shell::applicationNamed(const QString &entry, const QString &name) const
{
    const Application *application = Orla::applicationNamed(m_catalog->applications(), entry, name);
    return application ? entriesOf(m_around, {*application}).value(0) : AppEntry();
}

void Shell::lookForNewApplications()
{
    m_catalog->refresh();
}

// dockClick of design/Main.dc.html, and the click on a window with its name.
void Shell::use(const AppEntry &entry, QQuickWindow *from)
{
    if (entry.windows.isEmpty()) {
        open(entry, from);
        return;
    }
    const QString active = activeWindow().id;
    if (!entry.windows.contains(active)) {
        activate(entry.windows.constFirst());
    } else if (entry.windows.size() == 1) {
        setMinimized(active, true);
    } else {
        activate(entry.windows.constLast());
    }
}

void Shell::open(const AppEntry &entry, QQuickWindow *from)
{
    if (!entry.available) {
        Q_EMIT message(entry.pin == "browser"_L1 ? tr("No browser is installed") : tr("No terminal is installed"));
        return;
    }
    startFrom(from, {}, entry);
}

void Shell::turnTo(const QString &application, const QString &activationToken)
{
    const AppEntry entry = this->application(application);
    if (entry.id.isEmpty()) {
        return;
    }
    if (entry.windows.isEmpty()) {
        start(entry, activationToken);
    } else {
        activate(entry.windows.constFirst());
    }
}

void Shell::withToken(QQuickWindow *from, const QString &application, const QJSValue &function)
{
    whenActivationToken(from, application, this, [function](const QString &token) { function.call({token}); });
}

void Shell::openAddress(const QString &address, QQuickWindow *from, const QString &activationToken)
{
    const auto entry = entryOfPlace(m_around, u"browser"_s);
    if (!entry || entry->application.isEmpty()) {
        Q_EMIT message(tr("No browser is installed"));
        return;
    }
    startFrom(from, activationToken, *entry, {address});
}

std::optional<AppEntry> Shell::viewer()
{
    auto entry = entryOfPlace(m_around, folderViewer());
    if (!entry || entry->application.isEmpty()) {
        Q_EMIT message(tr("No application to see the files is installed"));
        return {};
    }
    return entry;
}

void Shell::openFolder(const QUrl &folder, QQuickWindow *from, bool another)
{
    const auto entry = viewer();
    if (!entry) {
        return;
    }
    QStringList arguments{placeFor(*entry, folder)};
    if (another && isOwnViewer(*entry)) {
        arguments.prepend(u"--new-window"_s);
    }
    startFrom(from, {}, *entry, arguments);
}

void Shell::showFiles(const QList<QUrl> &files, bool withProperties, const QString &activationToken)
{
    const auto entry = viewer();
    if (!entry || files.isEmpty()) {
        return;
    }
    if (!isOwnViewer(*entry)) {
        QList<QUrl> folders;
        for (const QUrl &file : files) {
            const QUrl folder = Places::parentOf(file);
            if (!folder.isEmpty() && !folders.contains(folder)) {
                folders.append(folder);
            }
        }
        showFolders(folders, activationToken);
        return;
    }
    QStringList arguments{withProperties ? u"--properties"_s : u"--select"_s};
    for (const QUrl &file : files) {
        arguments.append(placeFor(*entry, file));
    }
    start(*entry, activationToken, arguments);
}

void Shell::showFolders(const QList<QUrl> &folders, const QString &activationToken)
{
    const auto entry = viewer();
    if (!entry) {
        return;
    }
    for (const QUrl &folder : folders.first(std::min(folders.size(), mostFolders))) {
        QStringList arguments{placeFor(*entry, folder)};
        if (isOwnViewer(*entry)) {
            arguments.prepend(u"--new-window"_s);
        }
        start(*entry, activationToken, arguments);
    }
}

QUrl Shell::helpFile(const QString &name)
{
    const QFileInfo file(QCoreApplication::applicationDirPath() + "/../share/orla/help/"_L1 + name);
    return file.isFile() ? QUrl::fromLocalFile(file.canonicalPath() + u'/' + file.fileName()) : QUrl();
}

void Shell::openPlace(const QString &place, const QString &activationToken)
{
    if (const auto entry = entryOfPlace(m_around, place)) {
        entry->available ? start(*entry, activationToken) : open(*entry, nullptr);
    }
}

void Shell::openSettings(const QString &section, QQuickWindow *from, const QString &thing,
                         const QString &activationToken)
{
    QStringList arguments{section, thing};
    arguments.removeAll(QString());
    openOwn(u"org.orla.Settings.desktop"_s, tr("Settings"), arguments, from, activationToken);
}

void Shell::openClock(bool atTimer, QQuickWindow *from, const QString &activationToken)
{
    openOwn(u"org.orla.Clock.desktop"_s, tr("Clock"), atTimer ? QStringList{u"--timer"_s} : QStringList(), from,
            activationToken);
}

void Shell::openCalendar(const QString &day, QQuickWindow *from, const QString &activationToken)
{
    openOwn(u"org.orla.Calendar.desktop"_s, tr("Calendar"), day.isEmpty() ? QStringList() : QStringList{day}, from,
            activationToken);
}

// An application of Orla. The name is for when it is not there.
void Shell::openOwn(const QString &id, const QString &name, const QStringList &arguments, QQuickWindow *from,
                    const QString &activationToken)
{
    if (const auto entry = entryOfPlace(m_around, id)) {
        startFrom(from, activationToken, *entry, arguments);
    } else {
        Q_EMIT message(explain(name, LaunchProblem::Unknown));
    }
}

void Shell::openAtStart()
{
    const Autostart autostart;
    autostart.repair();
    const QStringList applications = autostart.applications();
    for (const QString &id : applications) {
        if (m_catalog->launch(id)) {
            qCWarning(lcShell) << "This application did not open together with the session:" << id;
        }
    }
}

// With the token, the compositor lets the new window take the focus.
void Shell::startFrom(QQuickWindow *from, const QString &activationToken, const AppEntry &entry,
                      const QStringList &arguments)
{
    if (!activationToken.isEmpty()) {
        start(entry, activationToken, arguments);
        return;
    }
    whenActivationToken(from, entry.application, this,
                        [this, entry, arguments](const QString &token) { start(entry, token, arguments); });
}

void Shell::start(const AppEntry &entry, const QString &activationToken, const QStringList &arguments)
{
    if (const auto problem = m_catalog->launch(entry.application, activationToken, arguments)) {
        Q_EMIT message(explain(entry.name, *problem));
    } else {
        Q_EMIT turnedToWindow();
    }
}

QString Shell::explain(const QString &name, LaunchProblem problem)
{
    switch (problem) {
    case LaunchProblem::Unknown:
        return tr("%1 is no longer installed").arg(name);
    case LaunchProblem::NoCommand:
    case LaunchProblem::InvalidCommand:
        return tr("%1 did not open: its command is not valid").arg(name);
    case LaunchProblem::MissingProgram:
        return tr("%1 did not open: its program was not found").arg(name);
    case LaunchProblem::NoTerminal:
        return tr("%1 did not open: it needs a terminal").arg(name);
    case LaunchProblem::NotStarted:
        break;
    }
    return tr("%1 did not open: the system refused to start it").arg(name);
}

void Shell::activate(const QString &window)
{
    m_workspace->activate(window);
    Q_EMIT turnedToWindow();
}

void Shell::returnKeyboard()
{
    const auto window = std::ranges::find(m_around.windows, m_lastUsed, &WindowInfo::id);
    if (window != m_around.windows.end() && !window->minimized && window->isOn(m_around.currentDesktop)) {
        m_workspace->activate(window->id);
    }
}

void Shell::setMinimized(const QString &window, bool minimized)
{
    m_workspace->setMinimized(window, minimized);
}

void Shell::setMaximized(const QString &window, bool maximized)
{
    m_workspace->setMaximized(window, maximized);
}

void Shell::setKeptAbove(const QString &window, bool above)
{
    m_workspace->setKeptAbove(window, above);
}

void Shell::close(const QStringList &windows)
{
    std::ranges::for_each(windows, [this](const QString &window) { m_workspace->close(window); });
}

void Shell::moveTo(const QString &window, const QString &desktop)
{
    m_workspace->moveTo(window, desktop);
}

void Shell::moveToNew(const QString &window)
{
    addDesktopFor({.window = window, .shown = true});
}

void Shell::sendToNew(const QString &window)
{
    addDesktopFor({.window = window, .shown = false});
}

void Shell::addDesktopFor(const Arrival &arrival)
{
    // The compositor does not make more, and says nothing. The window would go to one that comes much later.
    if (m_desktops.rowCount() < mostDesktops) {
        m_arrival = arrival;
        m_workspace->addDesktop(newDesktopName());
    }
}

QString Shell::nameOfPin(const QString &pin) const
{
    return Orla::nameOfPin(*m_catalog, pin);
}

// The first number that no other one has.
QString Shell::newDesktopName() const
{
    const QList<DesktopInfo> &all = m_desktops.items();
    qsizetype number = all.size() + 1;
    QString name = tr("Desktop %1").arg(number);
    while (std::ranges::contains(all, name, &DesktopInfo::name)) {
        name = tr("Desktop %1").arg(++number);
    }
    return name;
}

void Shell::activateDesktop(const QString &desktop)
{
    m_workspace->activateDesktop(desktop);
}

void Shell::stepDesktop(int step)
{
    const QList<DesktopInfo> &all = m_desktops.items();
    const auto current = std::ranges::find(all, m_around.currentDesktop, &DesktopInfo::id);
    const auto wanted = std::distance(all.begin(), current) + step;
    if (current != all.end() && wanted >= 0 && wanted < all.size()) {
        activateDesktop(all.at(wanted).id);
    }
}

void Shell::addDesktop()
{
    moveToNew({});
}

void Shell::addDesktopBehind()
{
    m_workspace->addDesktop(newDesktopName());
}

void Shell::renameDesktop(const QString &desktop, const QString &name)
{
    m_workspace->renameDesktop(desktop, name);
}

void Shell::removeDesktop(const QString &desktop)
{
    if (m_desktops.rowCount() > 1) {
        m_workspace->removeDesktop(desktop);
        m_settings.setDesktopWallpaper(desktop, {});
    }
}

void Shell::showDesktop()
{
    m_workspace->showDesktop();
}

void Shell::leave()
{
    closeAll(Purpose::Leave, [] { QCoreApplication::quit(); });
}

void Shell::closeAll(Purpose purpose, const std::function<void()> &then, const std::function<void()> &otherwise)
{
    if (isAllClosed() || m_insisting == purpose) {
        then();
        return;
    }
    if (m_closing && m_closing->otherwise) {
        m_closing->otherwise();
    }
    m_closing = {.purpose = purpose, .then = then, .otherwise = otherwise};
    m_patience.start();
    // A copy, because the list changes with each window that closes.
    const QList<WindowInfo> windows = m_around.windows;
    for (const WindowInfo &window : windows) {
        m_workspace->close(window.id);
    }
}

bool Shell::isAllClosed() const
{
    return m_around.windows.isEmpty() && !m_isMovingFiles && !m_isFilesOpen;
}

void Shell::finishClosing()
{
    if (m_closing && isAllClosed()) {
        m_patience.stop();
        const auto then = std::move(m_closing->then);
        m_closing.reset();
        then();
    }
}

void Shell::setMovingFiles(bool moving)
{
    if (m_isMovingFiles != moving) {
        m_isMovingFiles = moving;
        Q_EMIT movingFilesChanged();
        finishClosing();
    }
}

void Shell::someoneStayed()
{
    const std::optional<Closing> closing = std::exchange(m_closing, std::nullopt);
    if (!closing) {
        return;
    }
    m_insisting = closing->purpose;
    QTimer::singleShot(std::chrono::seconds(30), this, [this] { m_insisting.reset(); });
    const bool areFiles = m_around.windows.isEmpty();
    switch (closing->purpose) {
    case Purpose::Leave:
        Q_EMIT message(areFiles ? tr("Files are still being copied or moved. Leave again to end the session anyway")
                                : tr("Some applications are still open. Leave again to end the session anyway"));
        break;
    case Purpose::Restart:
        Q_EMIT message(areFiles ? tr("Files are still being copied or moved. Restart again to do it anyway")
                                : tr("Some applications are still open. Restart again to do it anyway"));
        break;
    case Purpose::TurnOff:
        Q_EMIT message(areFiles ? tr("Files are still being copied or moved. Turn off again to do it anyway")
                                : tr("Some applications are still open. Turn off again to do it anyway"));
        break;
    }
    if (closing->otherwise) {
        closing->otherwise();
    }
}

void Shell::reopen()
{
    QCoreApplication::exit(OpenAgain);
}
} // namespace Orla
