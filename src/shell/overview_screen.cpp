#include "overview_screen.h"

#include <algorithm>
#include <cmath>

namespace Orla
{
OverviewScreen::OverviewScreen(QObject *parent) : QObject(parent)
{
    connect(this, &OverviewScreen::wanted, this, &OverviewScreen::update);
}

void OverviewScreen::setShell(Shell *shell)
{
    if (shell == m_shell) {
        return;
    }
    if (m_shell) {
        m_shell->disconnect(this);
    }
    m_shell = shell;
    if (m_shell) {
        connect(m_shell, &Shell::changed, this, &OverviewScreen::update);
    }
    Q_EMIT shellChanged();
    update();
}

void OverviewScreen::update()
{
    if (!m_active || !m_shell || m_geometry.isEmpty()) {
        return;
    }
    m_measures = overviewMeasures(m_metrics.insetsWithDock, m_geometry.size());
    m_windows.setItems(currentWindows());
    m_desktops.setItems(allDesktops());
    Q_EMIT changed();
}

QList<WindowCell> OverviewScreen::currentWindows() const
{
    QList<WindowInfo> open = m_shell->windowsOn(m_output, m_shell->currentDesktop());
    open.removeIf([](const WindowInfo &window) { return window.minimized; });
    QList<QSize> sizes;
    std::ranges::transform(open, std::back_inserter(sizes),
                           [](const WindowInfo &window) { return window.geometry.size(); });
    const QList<SmallWindow> small = smallWindows(m_measures, sizes);
    QList<WindowCell> result;
    for (qsizetype i = 0; i < open.size(); ++i) {
        const QSizeF size = QSizeF(sizes[i]) * small[i].scale;
        result.append({.id = open[i].id,
                       .title = open[i].title,
                       .application = m_shell->applicationOf(open[i].id),
                       .area = QRectF(small[i].center - QPointF(size.width(), size.height()) / 2, size),
                       .scale = small[i].scale,
                       .canClose = open[i].canClose});
    }
    return result;
}

// "thumb" of design/Main.dc.html.
QList<DesktopCell> OverviewScreen::allDesktops() const
{
    const double scale = double(m_measures.miniature.width()) / m_geometry.width();
    QList<DesktopCell> result;
    for (const DesktopInfo &desktop : m_shell->desktopList()) {
        QList<WindowInfo> open = m_shell->windowsOn(m_output, desktop.id);
        open.removeIf([](const WindowInfo &window) { return window.minimized; });
        std::ranges::stable_sort(open, {}, &WindowInfo::height);
        DesktopCell entry{.id = desktop.id, .name = desktop.name, .current = desktop.id == m_shell->currentDesktop()};
        for (const WindowInfo &window : std::as_const(open)) {
            const QRectF area(QPointF(window.geometry.topLeft() - m_geometry.topLeft()) * scale,
                              QSizeF(window.geometry.size()) * scale);
            entry.windows.append(
                {.application = m_shell->applicationOf(window.id),
                 .area = area,
                 .iconSize = static_cast<int>(std::floor(std::clamp(area.height() * 0.4, 12.0, 26.0) + 0.5))});
        }
        result.append(entry);
    }
    return result;
}

QVariantMap OverviewScreen::places() const
{
    QVariantMap result;
    for (const WindowCell &window : m_windows.items()) {
        const QPointF center = window.area.center() + m_geometry.topLeft();
        result.insert(window.id, QVariantList{center.x(), center.y(), window.scale});
    }
    return result;
}

QStringList OverviewScreen::windowIds() const
{
    QStringList result;
    std::ranges::transform(m_windows.items(), std::back_inserter(result), &WindowCell::id);
    return result;
}
} // namespace Orla
