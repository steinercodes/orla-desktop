#pragma once

#include "window_source.h"

#include <QHash>

namespace KWayland::Client {
class ConnectionThread;
class PlasmaVirtualDesktopManagement;
class PlasmaWindow;
class PlasmaWindowManagement;
class Registry;
}

namespace orla::proof {

// Reads and controls windows through org_kde_plasma_window_management.
class KWinWindowSource : public WindowSource
{
    Q_OBJECT

public:
    // Requires a QGuiApplication running on the wayland platform.
    explicit KWinWindowSource(QObject *parent = nullptr);

    [[nodiscard]] bool isAvailable() const;

    [[nodiscard]] QList<WindowInfo> windows() const override;
    bool activate(const QString &id) override;
    bool setMinimized(const QString &id, bool minimized) override;
    bool close(const QString &id) override;
    bool moveToDesktop(const QString &id, const QString &desktopId) override;

Q_SIGNALS:
    void availableChanged();

private:
    void track(KWayland::Client::PlasmaWindow *window);

    KWayland::Client::ConnectionThread *m_connection = nullptr;
    KWayland::Client::Registry *m_registry = nullptr;
    KWayland::Client::PlasmaWindowManagement *m_management = nullptr;
    KWayland::Client::PlasmaVirtualDesktopManagement *m_desktops = nullptr;
    QHash<QString, KWayland::Client::PlasmaWindow *> m_windows;
};

} // namespace orla::proof
