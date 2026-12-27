#pragma once

#include <QList>
#include <QObject>
#include <QQuickWindow>
#include <QRect>
#include <QtQmlIntegration/qqmlintegration.h>

namespace orla::proof {

// Asks the compositor to blur what is behind rounded shapes of a window. Declare it inside that window.
class BlurBehind : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickWindow *window READ window WRITE setWindow NOTIFY changed REQUIRED)
    Q_PROPERTY(QList<QRect> shapes MEMBER m_shapes NOTIFY changed REQUIRED)
    Q_PROPERTY(int radius MEMBER m_radius NOTIFY changed REQUIRED)
    Q_PROPERTY(bool enabled MEMBER m_enabled NOTIFY changed REQUIRED)

public:
    explicit BlurBehind(QObject *parent = nullptr);

    [[nodiscard]] QQuickWindow *window() const { return m_window; }
    void setWindow(QQuickWindow *window);
    // The region depends on the scale of the monitor.
    bool eventFilter(QObject *watched, QEvent *event) override;

Q_SIGNALS:
    void changed();

private:
    void apply();

    QQuickWindow *m_window = nullptr;
    QList<QRect> m_shapes;
    int m_radius = 0;
    bool m_enabled = false;
};

} // namespace orla::proof
