#include "input_region.h"

#include <QRegion>

namespace orla::proof {

QQuickWindow *InputRegion::window() const
{
    return m_window;
}

void InputRegion::setWindow(QQuickWindow *window)
{
    if (m_window == window) {
        return;
    }
    m_window = window;
    apply();
    Q_EMIT windowChanged();
}

QList<QRect> InputRegion::rects() const
{
    return m_rects;
}

void InputRegion::setRects(const QList<QRect> &rects)
{
    if (m_rects == rects) {
        return;
    }
    m_rects = rects;
    apply();
    Q_EMIT rectsChanged();
}

void InputRegion::apply()
{
    if (!m_window) {
        return;
    }
    QRegion region;
    for (const QRect &rect : std::as_const(m_rects)) {
        region += rect;
    }
    m_window->setMask(region);
}

} // namespace orla::proof
