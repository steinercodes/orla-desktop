#include "window_glass.h"

#include <KWindowEffects>

#include <QEvent>

namespace Orla
{
WindowGlass::WindowGlass(QObject *parent) : QObject(parent)
{
    connect(this, &WindowGlass::changed, this, &WindowGlass::apply);
}

void WindowGlass::setWindow(QQuickWindow *window)
{
    if (window == m_window) {
        return;
    }
    if (m_window) {
        m_window->removeEventFilter(this);
    }
    m_window = window;
    if (m_window) {
        m_window->installEventFilter(this);
    }
    Q_EMIT changed();
}

bool WindowGlass::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::PlatformSurface) {
        // A window that opens again has a new surface, without the blur of the one before.
        QMetaObject::invokeMethod(this, &WindowGlass::apply, Qt::QueuedConnection);
    }
    return QObject::eventFilter(watched, event);
}

void WindowGlass::apply()
{
    if (m_window && m_window->handle()) {
        KWindowEffects::enableBlurBehind(m_window, m_blurred);
        // It only takes effect with the next frame.
        m_window->update();
    }
}
} // namespace Orla
