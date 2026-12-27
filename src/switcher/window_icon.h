#pragma once

#include <QIcon>
#include <QQuickPaintedItem>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// The icon of a window as KWin gives it, which is not a file that Image could open.
class WindowIcon : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariant icon READ icon WRITE setIcon NOTIFY iconChanged REQUIRED)

public:
    using QQuickPaintedItem::QQuickPaintedItem;

    [[nodiscard]] QVariant icon() const
    {
        return m_icon;
    }
    void setIcon(const QVariant &icon);
    void paint(QPainter *painter) override;

Q_SIGNALS:
    void iconChanged();

private:
    QIcon m_icon;
};
} // namespace Orla
