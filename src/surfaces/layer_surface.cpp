#include "layer_surface.h"

#include "layer_shell.h"
#include "window_shape.h"

#include <LayerShellQt/Window>

#include <QQuickItem>
#include <QScreen>

#include <chrono>

namespace Orla
{
namespace
{
using Shell = LayerShellQt::Window;

Shell::Layer layerOf(LayerSurface::Layer layer)
{
    switch (layer) {
    case LayerSurface::Layer::Background:
        return Shell::LayerBackground;
    case LayerSurface::Layer::Below:
        return Shell::LayerBottom;
    case LayerSurface::Layer::Above:
        return Shell::LayerTop;
    case LayerSurface::Layer::Overlay:
        break;
    }
    return Shell::LayerOverlay;
}

Shell::KeyboardInteractivity keyboardOf(LayerSurface::Keyboard keyboard)
{
    switch (keyboard) {
    case LayerSurface::Keyboard::Never:
        return Shell::KeyboardInteractivityNone;
    case LayerSurface::Keyboard::OnDemand:
        return Shell::KeyboardInteractivityOnDemand;
    case LayerSurface::Keyboard::Always:
        break;
    }
    return Shell::KeyboardInteractivityExclusive;
}

// The second frame has all that the first one could not finish.
constexpr int rehearsedFrames = 2;
constexpr std::chrono::seconds rehearsalTime(1);
// Qt does not draw what is more transparent than this, and nobody can see it.
constexpr qreal unseen = 0.002;
// A compositor that insists has its reasons.
constexpr int mostCorrections = 5;
} // namespace

LayerSurface::LayerSurface(QObject *parent) : QObject(parent)
{
    connect(this, &LayerSurface::changed, this, &LayerSurface::apply);
    m_patience.setSingleShot(true);
    m_patience.setInterval(rehearsalTime);
    connect(&m_patience, &QTimer::timeout, this, &LayerSurface::stopRehearsal);
}

void LayerSurface::componentComplete()
{
    m_complete = true;
    connect(m_window, &QWindow::visibleChanged, this, &LayerSurface::watch);
    // After all that changes with it.
    connect(m_window, &QWindow::widthChanged, this, &LayerSurface::keepThickness, Qt::QueuedConnection);
    connect(m_window, &QWindow::heightChanged, this, &LayerSurface::keepThickness, Qt::QueuedConnection);
    apply();
}

// The compositor gives the length.
bool LayerSurface::hasThickness() const
{
    const bool wide = m_edges.testFlags(Qt::LeftEdge | Qt::RightEdge);
    const bool high = m_edges.testFlags(Qt::TopEdge | Qt::BottomEdge);
    return (wide || m_window->width() == m_thickness) && (high || m_window->height() == m_thickness);
}

void LayerSurface::resizeOn(const QScreen *screen)
{
    const bool wide = m_edges.testFlags(Qt::LeftEdge | Qt::RightEdge);
    const bool high = m_edges.testFlags(Qt::TopEdge | Qt::BottomEdge);
    m_window->resize(wide ? screen->size().width() : m_thickness, high ? screen->size().height() : m_thickness);
}

// When the edge changes twice in a moment, the answer to the first change comes after the second one, with a size that
// is no longer right. KWin sends no other: it still knows the surface with the one before both. The dock would stay as
// large as the monitor, and out of it.
void LayerSurface::keepThickness()
{
    const QScreen *screen = findScreen(m_output);
    if (!m_ready || !screen || !m_window->isVisible() || hasThickness() || m_corrections == mostCorrections) {
        return;
    }
    ++m_corrections;
    resizeOn(screen);
    m_window->update();
}

void LayerSurface::apply()
{
    if (!m_complete || !m_window) {
        return;
    }
    QScreen *screen = findScreen(m_output);
    if (!screen) {
        return;
    }
    Shell *shell = Shell::get(m_window);
    if (!m_window->isVisible()) {
        // Qt's own choice gives the sizes of the screen, but is lost before the surface is created.
        m_window->setScreen(screen);
        shell->setScreen(screen);
        shell->setScope(m_role);
        shell->setActivateOnShow(false);
    }
    const Shell::Anchors anchors = anchorsOf(m_edges);
    m_corrections = 0;
    // The size of before would stay when the surface changes its edge.
    if (!m_ready || anchors != shell->anchors() || !hasThickness()) {
        resizeOn(screen);
    }
    shell->setAnchors(anchors);
    shell->setLayer(layerOf(m_layer));
    shell->setExclusiveZone(m_zone);
    shell->setKeyboardInteractivity(m_rehearsing ? Shell::KeyboardInteractivityNone : keyboardOf(m_keyboard));
    // All of it only takes effect with the next frame.
    m_window->update();
    if (!m_ready) {
        m_ready = true;
        Q_EMIT readyChanged();
    }
}

void LayerSurface::rehearse(const QString &output)
{
    if (m_output.isEmpty()) {
        m_output = output;
        Q_EMIT changed();
    }
    if (!m_ready || m_rehearsing || m_window->isVisible()) {
        Q_EMIT rehearsed();
        return;
    }
    m_frames = 0;
    m_rehearsing = true;
    Q_EMIT rehearsingChanged();
    m_window->contentItem()->setOpacity(unseen);
    WindowShape::setAbsent(m_window, true);
    apply();
    connect(m_window, &QQuickWindow::frameSwapped, this, &LayerSurface::countFrame, Qt::QueuedConnection);
    m_patience.start();
    m_window->show();
}

void LayerSurface::countFrame()
{
    if (!m_rehearsing) {
        return;
    }
    if (++m_frames >= rehearsedFrames) {
        stopRehearsal();
    } else {
        // Of a window where nothing moves there would be no other.
        m_window->update();
    }
}

void LayerSurface::watch()
{
    if (m_window->isVisible()) {
        return;
    }
    // Hidden by somebody else. The surface is still there now: see stopRehearsal().
    QMetaObject::invokeMethod(this, &LayerSurface::stopRehearsal, Qt::QueuedConnection);
    // The last picture of a hidden window would stay in the memory of the graphics card: 33 MB for a monitor of
    // 2560x1080. What takes long to prepare stays, so it opens again just as fast.
    QMetaObject::invokeMethod(
        this,
        [this] {
            if (!m_window->isVisible()) {
                m_window->destroy();
            }
        },
        Qt::QueuedConnection);
}

void LayerSurface::stopRehearsal()
{
    if (!m_rehearsing) {
        return;
    }
    disconnect(m_window, &QQuickWindow::frameSwapped, this, &LayerSurface::countFrame);
    m_patience.stop();
    // The window says that it is hidden a moment before its surface goes away. What follows has to wait for that: with
    // its own keyboard back, a surface that is still there takes it from the window where the person writes.
    m_window->hide();
    m_rehearsing = false;
    m_window->contentItem()->setOpacity(1);
    WindowShape::setAbsent(m_window, false);
    apply();
    Q_EMIT rehearsingChanged();
    Q_EMIT rehearsed();
}
} // namespace Orla
