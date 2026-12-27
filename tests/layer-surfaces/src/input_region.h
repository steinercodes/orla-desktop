#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QQuickWindow>
#include <QRect>
#include <QtQmlIntegration/qqmlintegration.h>

namespace orla::proof {

// Limits pointer input of a window to the given rectangles; clicks elsewhere reach the surface below.
// An empty list means the whole window accepts input, matching QWindow::setMask().
class InputRegion : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickWindow *window READ window WRITE setWindow NOTIFY windowChanged REQUIRED)
    Q_PROPERTY(QList<QRect> rects READ rects WRITE setRects NOTIFY rectsChanged REQUIRED)

public:
    using QObject::QObject;

    [[nodiscard]] QQuickWindow *window() const;
    void setWindow(QQuickWindow *window);
    [[nodiscard]] QList<QRect> rects() const;
    void setRects(const QList<QRect> &rects);

Q_SIGNALS:
    void windowChanged();
    void rectsChanged();

private:
    void apply();

    QPointer<QQuickWindow> m_window;
    QList<QRect> m_rects;
};

} // namespace orla::proof
