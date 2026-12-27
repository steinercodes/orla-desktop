#include "kwin_window_source.h"

#include <KWayland/Client/connection_thread.h>
#include <KWayland/Client/plasmavirtualdesktop.h>
#include <KWayland/Client/plasmawindowmanagement.h>
#include <KWayland/Client/registry.h>

#include <algorithm>

using namespace KWayland::Client;

namespace orla::proof {

namespace {

WindowInfo describe(const PlasmaWindow &window)
{
    return {
        .id = QString::fromUtf8(window.uuid()),
        .appId = window.appId(),
        .title = window.title(),
        .desktops = window.plasmaVirtualDesktops(),
        .active = window.isActive(),
        .minimized = window.isMinimized(),
        .skipTaskbar = window.skipTaskbar(),
    };
}

} // namespace

KWinWindowSource::KWinWindowSource(QObject *parent)
    : WindowSource(parent)
    , m_connection(ConnectionThread::fromApplication(this))
{
    if (!m_connection) {
        return;
    }
    m_registry = new Registry(this);
    connect(m_registry, &Registry::plasmaWindowManagementAnnounced, this, [this](quint32 name, quint32 version) {
        m_management = m_registry->createPlasmaWindowManagement(name, version, this);
        connect(m_management, &PlasmaWindowManagement::windowCreated, this, &KWinWindowSource::track);
        Q_EMIT availableChanged();
    });
    connect(m_registry, &Registry::plasmaVirtualDesktopManagementAnnounced, this,
            [this](quint32 name, quint32 version) {
                m_desktops = m_registry->createPlasmaVirtualDesktopManagement(name, version, this);
            });
    m_registry->create(m_connection);
    m_registry->setup();
}

bool KWinWindowSource::isAvailable() const
{
    return m_management != nullptr;
}

QList<WindowInfo> KWinWindowSource::windows() const
{
    QList<WindowInfo> result;
    result.reserve(m_windows.size());
    for (const PlasmaWindow *window : m_windows) {
        result.append(describe(*window));
    }
    return result;
}

bool KWinWindowSource::activate(const QString &id)
{
    PlasmaWindow *window = m_windows.value(id);
    if (!window) {
        return false;
    }
    window->requestActivate();
    return true;
}

bool KWinWindowSource::setMinimized(const QString &id, bool minimized)
{
    PlasmaWindow *window = m_windows.value(id);
    if (!window || !window->isMinimizeable()) {
        return false;
    }
    if (window->isMinimized() != minimized) {
        window->requestToggleMinimized();
    }
    return true;
}

bool KWinWindowSource::close(const QString &id)
{
    PlasmaWindow *window = m_windows.value(id);
    if (!window || !window->isCloseable()) {
        return false;
    }
    window->requestClose();
    return true;
}

bool KWinWindowSource::moveToDesktop(const QString &id, const QString &desktopId)
{
    PlasmaWindow *window = m_windows.value(id);
    if (!window || !m_desktops || !window->isVirtualDesktopChangeable()) {
        return false;
    }
    const QList<PlasmaVirtualDesktop *> known = m_desktops->desktops();
    const bool exists = std::any_of(known.begin(), known.end(), [&](const PlasmaVirtualDesktop *desktop) {
        return desktop->id() == desktopId;
    });
    if (!exists) {
        return false;
    }
    // Enter first: a window that belongs to no desktop is shown on all of them.
    const QStringList previous = window->plasmaVirtualDesktops();
    window->requestEnterVirtualDesktop(desktopId);
    for (const QString &desktop : previous) {
        if (desktop != desktopId) {
            window->requestLeaveVirtualDesktop(desktop);
        }
    }
    return true;
}

void KWinWindowSource::track(PlasmaWindow *window)
{
    const QString id = QString::fromUtf8(window->uuid());
    m_windows.insert(id, window);

    const auto forget = [this, id] {
        if (m_windows.remove(id) > 0) {
            Q_EMIT windowRemoved(id);
        }
    };
    connect(window, &PlasmaWindow::unmapped, this, forget);
    connect(window, &QObject::destroyed, this, forget);

    const auto changed = [this, window, id] {
        // State changes can still arrive after the window was unmapped.
        if (m_windows.contains(id)) {
            Q_EMIT windowChanged(describe(*window));
        }
    };
    connect(window, &PlasmaWindow::titleChanged, this, changed);
    connect(window, &PlasmaWindow::appIdChanged, this, changed);
    connect(window, &PlasmaWindow::activeChanged, this, changed);
    connect(window, &PlasmaWindow::minimizedChanged, this, changed);
    connect(window, &PlasmaWindow::skipTaskbarChanged, this, changed);
    connect(window, &PlasmaWindow::plasmaVirtualDesktopEntered, this, changed);
    connect(window, &PlasmaWindow::plasmaVirtualDesktopLeft, this, changed);

    Q_EMIT windowAdded(describe(*window));
}

} // namespace orla::proof
