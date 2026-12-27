#include "window_shape.h"

#include "rounded_region.h"

#include <KWindowEffects>

#include <QEvent>

#include <algorithm>

namespace Orla
{
namespace
{
constexpr const char *absence = "orlaAbsent";
}

WindowShape::WindowShape(QObject *parent) : QObject(parent)
{
    for (const auto change : {&WindowShape::changed, &WindowShape::inputChanged, &WindowShape::glassChanged}) {
        connect(this, change, this, &WindowShape::applyLater);
    }
}

// Several properties change together, so the window gets the result once.
void WindowShape::applyLater()
{
    if (!m_pending) {
        m_pending = true;
        QMetaObject::invokeMethod(this, &WindowShape::apply, Qt::QueuedConnection);
    }
}

void WindowShape::setWindow(QQuickWindow *window)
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

void WindowShape::setAbsent(QQuickWindow *window, bool absent)
{
    window->setProperty(absence, absent);
}

bool WindowShape::isAbsent() const
{
    return m_window->property(absence).toBool();
}

bool WindowShape::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::DynamicPropertyChange) {
        // Before the window shows.
        apply();
    }
    if (event->type() == QEvent::DevicePixelRatioChange) {
        applyGlass();
    } else if (event->type() == QEvent::PlatformSurface) {
        // A window that opens again has a new surface, without the blur of the one before.
        Q_EMIT changed();
    }
    return QObject::eventFilter(watched, event);
}

void WindowShape::apply()
{
    m_pending = false;
    if (m_window) {
        applyInput();
        applyGlass();
    }
}

void WindowShape::applyInput()
{
    QRegion region;
    if (!isAbsent()) {
        for (const QRectF &rect : std::as_const(m_input)) {
            region += rect.toAlignedRect();
        }
    }
    for (const QRectF &rect : std::as_const(m_holes)) {
        region -= rect.toAlignedRect();
    }
    // An empty mask is the whole window for Qt.
    m_window->setFlag(Qt::WindowTransparentForInput, region.isEmpty());
    m_window->setMask(region);
}

void WindowShape::applyGlass()
{
    if (!m_window || !m_window->handle()) {
        return;
    }
    QList<QRect> shapes;
    std::ranges::transform(m_glass, std::back_inserter(shapes), &QRectF::toRect);
    const QRegion region =
        m_blurred && !isAbsent() ? roundedRegion(shapes, m_radius, m_window->devicePixelRatio()) : QRegion();
    // KWindowEffects reads an empty region as the whole window, so an empty one must disable it.
    KWindowEffects::enableBlurBehind(m_window, !region.isEmpty(), region);
    // The region only takes effect with the next frame.
    m_window->update();
}
} // namespace Orla
