#pragma once

#include "workspace.h"

namespace KWayland::Client
{
class ConnectionThread;
class PlasmaVirtualDesktop;
class PlasmaVirtualDesktopManagement;
class PlasmaWindow;
class PlasmaWindowManagement;
class Registry;
} // namespace KWayland::Client

namespace Orla
{
// The workspace of KWin, through org_kde_plasma_window_management and org_kde_plasma_virtual_desktop_management. The
// only place that knows them (ADR 0001).
class KWinWorkspace : public Workspace
{
    Q_OBJECT

public:
    // Needs a program that runs on Wayland.
    explicit KWinWorkspace(QObject *parent = nullptr);

    // Known once the compositor has told what it offers.
    [[nodiscard]] bool isAvailable() const
    {
        return m_management != nullptr;
    }

    [[nodiscard]] QList<WindowInfo> windows() const override;
    [[nodiscard]] QList<DesktopInfo> desktops() const override;
    [[nodiscard]] QString currentDesktop() const override;

    void activate(const QString &window) override;
    void setMinimized(const QString &window, bool minimized) override;
    void setMaximized(const QString &window, bool maximized) override;
    void setKeptAbove(const QString &window, bool above) override;
    void close(const QString &window) override;
    void moveTo(const QString &window, const QString &desktop) override;
    void activateDesktop(const QString &desktop) override;
    void addDesktop(const QString &name) override;
    void renameDesktop(const QString &desktop, const QString &name) override;
    void removeDesktop(const QString &desktop) override;
    void showDesktop() override;

Q_SIGNALS:
    // The compositor told all that it offers, for the first time.
    void announced();

private:
    void followWindow(KWayland::Client::PlasmaWindow *window);
    void followDesktop(const QString &id);
    [[nodiscard]] KWayland::Client::PlasmaWindow *find(const QString &window) const;
    void notify();

    KWayland::Client::ConnectionThread *m_connection = nullptr;
    KWayland::Client::Registry *m_registry = nullptr;
    KWayland::Client::PlasmaWindowManagement *m_management = nullptr;
    KWayland::Client::PlasmaVirtualDesktopManagement *m_desktops = nullptr;
    QList<KWayland::Client::PlasmaWindow *> m_windows; // In the order they were opened.
    bool m_notifying = false;
};
} // namespace Orla
