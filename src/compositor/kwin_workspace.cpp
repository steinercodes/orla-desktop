#include "kwin_workspace.h"

#include <KWayland/Client/connection_thread.h>
#include <KWayland/Client/plasmavirtualdesktop.h>
#include <KWayland/Client/plasmawindowmanagement.h>
#include <KWayland/Client/registry.h>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QPointer>

#include <algorithm>

using namespace KWayland::Client;
using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
QString idOf(const PlasmaWindow &window)
{
    return QString::fromUtf8(window.uuid());
}

// Whom a person sees it as part of. A portal opens windows for the applications, over the window of the one that asked.
QString applicationOf(const PlasmaWindow &window)
{
    const PlasmaWindow *shown = &window;
    // No compositor makes a circle of them, but this is not the place to count on it.
    for (int steps = 0; steps < 8 && shown->parentWindow(); ++steps) {
        shown = shown->parentWindow();
    }
    return shown->appId();
}
} // namespace

KWinWorkspace::KWinWorkspace(QObject *parent) : Workspace(parent), m_connection(ConnectionThread::fromApplication(this))
{
    if (!m_connection) {
        return;
    }
    m_registry = new Registry(this);
    connect(m_registry, &Registry::plasmaWindowManagementAnnounced, this, [this](quint32 name, quint32 version) {
        m_management = m_registry->createPlasmaWindowManagement(name, version, this);
        connect(m_management, &PlasmaWindowManagement::windowCreated, this, &KWinWorkspace::followWindow);
        connect(m_management, &PlasmaWindowManagement::stackingOrderUuidsChanged, this, &KWinWorkspace::notify);
    });
    connect(
        m_registry, &Registry::plasmaVirtualDesktopManagementAnnounced, this, [this](quint32 name, quint32 version) {
            m_desktops = m_registry->createPlasmaVirtualDesktopManagement(name, version, this);
            connect(m_desktops, &PlasmaVirtualDesktopManagement::desktopCreated, this, &KWinWorkspace::followDesktop);
            connect(m_desktops, &PlasmaVirtualDesktopManagement::desktopRemoved, this, &KWinWorkspace::notify);
            connect(m_desktops, &PlasmaVirtualDesktopManagement::done, this, &KWinWorkspace::notify);
        });
    connect(m_registry, &Registry::interfacesAnnounced, this, &KWinWorkspace::announced);
    m_registry->create(m_connection);
    m_registry->setup();
}

// Changes come in groups: a click on a window changes the active one, the one before and their order.
void KWinWorkspace::notify()
{
    if (!m_notifying) {
        m_notifying = true;
        QMetaObject::invokeMethod(
            this,
            [this] {
                m_notifying = false;
                Q_EMIT changed();
            },
            Qt::QueuedConnection);
    }
}

QList<WindowInfo> KWinWorkspace::windows() const
{
    const QList<QByteArray> order = m_management ? m_management->stackingOrderUuids() : QList<QByteArray>();
    QList<WindowInfo> result;
    result.reserve(m_windows.size());
    for (const PlasmaWindow *window : m_windows) {
        if (window->skipTaskbar()) {
            continue;
        }
        result.append({
            .id = idOf(*window),
            .application = applicationOf(*window),
            .title = window->title(),
            .desktops = window->isOnAllDesktops() ? QStringList() : window->plasmaVirtualDesktops(),
            .geometry = window->geometry(),
            .height = static_cast<int>(order.indexOf(window->uuid())),
            .active = window->isActive(),
            .minimized = window->isMinimized(),
            .maximized = window->isMaximized(),
            .keptAbove = window->isKeepAbove(),
            .canClose = window->isCloseable(),
            .canMinimize = window->isMinimizeable(),
            .canMaximize = window->isMaximizeable(),
        });
    }
    return result;
}

QList<DesktopInfo> KWinWorkspace::desktops() const
{
    QList<PlasmaVirtualDesktop *> known = m_desktops ? m_desktops->desktops() : QList<PlasmaVirtualDesktop *>();
    std::ranges::stable_sort(known, {}, &PlasmaVirtualDesktop::position);
    QList<DesktopInfo> result;
    result.reserve(known.size());
    for (const PlasmaVirtualDesktop *desktop : std::as_const(known)) {
        result.append({.id = desktop->id(), .name = desktop->name()});
    }
    return result;
}

QString KWinWorkspace::currentDesktop() const
{
    if (m_desktops) {
        const QList<PlasmaVirtualDesktop *> known = m_desktops->desktops();
        const auto found = std::ranges::find_if(known, &PlasmaVirtualDesktop::isActive);
        if (found != known.end()) {
            return (*found)->id();
        }
    }
    return {};
}

void KWinWorkspace::activate(const QString &window)
{
    if (PlasmaWindow *found = find(window)) {
        found->requestActivate();
    }
}

void KWinWorkspace::setMinimized(const QString &window, bool minimized)
{
    PlasmaWindow *found = find(window);
    if (found && found->isMinimizeable() && found->isMinimized() != minimized) {
        found->requestToggleMinimized();
    }
}

void KWinWorkspace::setMaximized(const QString &window, bool maximized)
{
    PlasmaWindow *found = find(window);
    if (found && found->isMaximizeable() && found->isMaximized() != maximized) {
        found->requestToggleMaximized();
    }
}

void KWinWorkspace::setKeptAbove(const QString &window, bool above)
{
    PlasmaWindow *found = find(window);
    if (found && found->isKeepAbove() != above) {
        found->requestToggleKeepAbove();
    }
}

void KWinWorkspace::close(const QString &window)
{
    PlasmaWindow *found = find(window);
    if (found && found->isCloseable()) {
        found->requestClose();
    }
}

void KWinWorkspace::moveTo(const QString &window, const QString &desktop)
{
    PlasmaWindow *found = find(window);
    const QList<DesktopInfo> known = desktops();
    if (!found || !found->isVirtualDesktopChangeable() ||
        (!desktop.isEmpty() && !std::ranges::contains(known, desktop, &DesktopInfo::id))) {
        return;
    }
    // Enter first: a window that belongs to no desktop is on all of them.
    const QStringList before = found->plasmaVirtualDesktops();
    if (!desktop.isEmpty()) {
        found->requestEnterVirtualDesktop(desktop);
    }
    for (const QString &other : before) {
        if (other != desktop) {
            found->requestLeaveVirtualDesktop(other);
        }
    }
}

void KWinWorkspace::activateDesktop(const QString &desktop)
{
    if (m_desktops && std::ranges::contains(desktops(), desktop, &DesktopInfo::id)) {
        m_desktops->getVirtualDesktop(desktop)->requestActivate();
    }
}

void KWinWorkspace::addDesktop(const QString &name)
{
    if (m_desktops) {
        m_desktops->requestCreateVirtualDesktop(name);
    }
}

// The protocol of the windows has no request for this one.
void KWinWorkspace::renameDesktop(const QString &desktop, const QString &name)
{
    if (std::ranges::contains(desktops(), desktop, &DesktopInfo::id)) {
        QDBusMessage message =
            QDBusMessage::createMethodCall(u"org.kde.KWin"_s, u"/VirtualDesktopManager"_s,
                                           u"org.kde.KWin.VirtualDesktopManager"_s, u"setDesktopName"_s);
        message.setArguments({desktop, name});
        QDBusConnection::sessionBus().send(message);
    }
}

void KWinWorkspace::removeDesktop(const QString &desktop)
{
    if (m_desktops && desktops().size() > 1) {
        m_desktops->requestRemoveVirtualDesktop(desktop);
    }
}

void KWinWorkspace::showDesktop()
{
    if (m_management) {
        m_management->showDesktop();
    }
}

PlasmaWindow *KWinWorkspace::find(const QString &window) const
{
    const auto found =
        std::ranges::find_if(m_windows, [&window](const PlasmaWindow *known) { return idOf(*known) == window; });
    return found == m_windows.end() ? nullptr : *found;
}

void KWinWorkspace::followWindow(PlasmaWindow *window)
{
    m_windows.append(window);
    const auto forget = [this, window] {
        if (m_windows.removeAll(window) > 0) {
            notify();
        }
    };
    connect(window, &PlasmaWindow::unmapped, this, forget);
    connect(window, &QObject::destroyed, this, forget);
    for (const auto signal :
         {&PlasmaWindow::titleChanged, &PlasmaWindow::appIdChanged, &PlasmaWindow::activeChanged,
          &PlasmaWindow::minimizedChanged, &PlasmaWindow::maximizedChanged, &PlasmaWindow::keepAboveChanged,
          &PlasmaWindow::skipTaskbarChanged, &PlasmaWindow::onAllDesktopsChanged, &PlasmaWindow::closeableChanged,
          &PlasmaWindow::minimizeableChanged, &PlasmaWindow::maximizeableChanged, &PlasmaWindow::geometryChanged,
          &PlasmaWindow::parentWindowChanged}) {
        connect(window, signal, this, &KWinWorkspace::notify);
    }
    connect(window, &PlasmaWindow::plasmaVirtualDesktopEntered, this, &KWinWorkspace::notify);
    connect(window, &PlasmaWindow::plasmaVirtualDesktopLeft, this, &KWinWorkspace::notify);
    notify();
}

void KWinWorkspace::followDesktop(const QString &id)
{
    const PlasmaVirtualDesktop *desktop = m_desktops->getVirtualDesktop(id);
    connect(desktop, &PlasmaVirtualDesktop::activated, this, &KWinWorkspace::notify);
    connect(desktop, &PlasmaVirtualDesktop::deactivated, this, &KWinWorkspace::notify);
    connect(desktop, &PlasmaVirtualDesktop::positionChanged, this, &KWinWorkspace::notify);
    connect(desktop, &PlasmaVirtualDesktop::done, this, &KWinWorkspace::notify);
    notify();
}
} // namespace Orla
