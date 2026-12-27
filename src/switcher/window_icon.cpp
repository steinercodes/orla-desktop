#include "window_icon.h"

#include <QPainter>

namespace Orla
{
void WindowIcon::setIcon(const QVariant &icon)
{
    m_icon = icon.value<QIcon>();
    Q_EMIT iconChanged();
    update();
}

void WindowIcon::paint(QPainter *painter)
{
    m_icon.paint(painter, boundingRect().toRect());
}
} // namespace Orla
