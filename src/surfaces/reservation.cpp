#include "reservation.h"

#include "layer_shell.h"

#include <QPainter>

namespace Orla
{
namespace
{
using Shell = LayerShellQt::Window;

// Whole pixels at every scale that Orla offers. Of a thinner one KWin rounds the place, and beside a monitor of another
// scale it goes from one to the other without an end, and with it the scale of the surface.
constexpr int thickness = 4;

Qt::Edge opposite(Qt::Edge edge)
{
    switch (edge) {
    case Qt::TopEdge:
        return Qt::BottomEdge;
    case Qt::BottomEdge:
        return Qt::TopEdge;
    case Qt::LeftEdge:
        return Qt::RightEdge;
    case Qt::RightEdge:
        break;
    }
    return Qt::LeftEdge;
}
} // namespace

Reservation::Strip::Strip() : m_store(this)
{
    setSurfaceType(QSurface::RasterSurface);
    QSurfaceFormat format = this->format();
    format.setAlphaBufferSize(8);
    setFormat(format);
    setFlags(Qt::FramelessWindowHint | Qt::WindowTransparentForInput);
}

void Reservation::Strip::draw()
{
    if (!isExposed() || size().isEmpty()) {
        return;
    }
    const QRect area({}, size());
    m_store.resize(size());
    m_store.beginPaint(area);
    {
        QPainter painter(m_store.paintDevice());
        painter.setCompositionMode(QPainter::CompositionMode_Source);
        painter.fillRect(area, Qt::transparent);
    }
    m_store.endPaint();
    m_store.flush(area);
}

void Reservation::Strip::exposeEvent(QExposeEvent *)
{
    draw();
}

Reservation::Reservation(QObject *parent) : QObject(parent)
{
    connect(this, &Reservation::changed, this, &Reservation::apply);
}

void Reservation::componentComplete()
{
    m_complete = true;
    apply();
}

void Reservation::apply()
{
    QScreen *screen = m_complete ? findScreen(m_output) : nullptr;
    if (!screen) {
        return;
    }
    Shell *shell = Shell::get(&m_strip);
    if (!m_strip.isVisible()) {
        const bool lies = m_edge == Qt::TopEdge || m_edge == Qt::BottomEdge;
        m_strip.setScreen(screen);
        m_strip.resize(lies ? QSize(screen->size().width(), thickness) : QSize(thickness, screen->size().height()));
        shell->setScreen(screen);
        shell->setScope(QStringLiteral("orla-reservation"));
        shell->setLayer(Shell::LayerBottom);
        shell->setAnchors(
            anchorsOf(~Qt::Edges(opposite(m_edge)) & (Qt::TopEdge | Qt::BottomEdge | Qt::LeftEdge | Qt::RightEdge)));
        shell->setKeyboardInteractivity(Shell::KeyboardInteractivityNone);
        shell->setActivateOnShow(false);
    }
    shell->setExclusiveZone(m_space);
    m_strip.show();
    // The space only takes effect with the next picture.
    m_strip.draw();
}
} // namespace Orla
