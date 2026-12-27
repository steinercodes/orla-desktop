#pragma once

#include <QObject>
#include <QQuickWindow>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// The blur behind all of a window. It has to be transparent itself, and draw the color of the glass. Declare it inside
// of that window. See WindowShape for a window of the desktop, where only parts of it have glass.
class WindowGlass : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickWindow *window READ window WRITE setWindow NOTIFY changed REQUIRED)
    Q_PROPERTY(bool blurred MEMBER m_blurred NOTIFY changed REQUIRED)

public:
    explicit WindowGlass(QObject *parent = nullptr);

    [[nodiscard]] QQuickWindow *window() const
    {
        return m_window;
    }
    void setWindow(QQuickWindow *window);
    bool eventFilter(QObject *watched, QEvent *event) override;

Q_SIGNALS:
    void changed();

private:
    void apply();

    QQuickWindow *m_window = nullptr;
    bool m_blurred = false;
};
} // namespace Orla
