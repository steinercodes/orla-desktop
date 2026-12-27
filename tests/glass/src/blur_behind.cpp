#include "blur_behind.h"

#include "rounded_region.h"

#include <KWindowEffects>

#include <QEvent>

namespace orla::proof {

BlurBehind::BlurBehind(QObject *parent)
    : QObject(parent)
{
    connect(this, &BlurBehind::changed, this, &BlurBehind::apply);
}

void BlurBehind::setWindow(QQuickWindow *window)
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

bool BlurBehind::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::DevicePixelRatioChange) {
        apply();
    }
    return QObject::eventFilter(watched, event);
}

void BlurBehind::apply()
{
    if (!m_window) {
        return;
    }
    const QRegion region = m_enabled ? roundedRegion(m_shapes, m_radius, m_window->devicePixelRatio())
                                      : QRegion();
    // KWindowEffects reads an empty region as the whole window, so an empty one must disable it.
    KWindowEffects::enableBlurBehind(m_window, !region.isEmpty(), region);
    // The region only takes effect with the next surface commit.
    m_window->update();
}

} // namespace orla::proof
