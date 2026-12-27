#pragma once

#include <QList>
#include <QObject>
#include <QQuickWindow>
#include <QRectF>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// The parts of a transparent window that exist for the person: clicks elsewhere reach what is behind, and only what is
// behind these parts is blurred. Declare it inside of that window.
class WindowShape : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickWindow *window READ window WRITE setWindow NOTIFY changed REQUIRED)
    // Where the window takes the pointer. With an empty list, nowhere.
    Q_PROPERTY(QList<QRectF> input MEMBER m_input NOTIFY inputChanged REQUIRED)
    // Parts of the ones above where it does not, because another window is there.
    Q_PROPERTY(QList<QRectF> holes MEMBER m_holes NOTIFY inputChanged)
    Q_PROPERTY(QList<QRectF> glass MEMBER m_glass NOTIFY glassChanged REQUIRED)
    Q_PROPERTY(int radius MEMBER m_radius NOTIFY changed REQUIRED)
    Q_PROPERTY(bool blurred MEMBER m_blurred NOTIFY changed REQUIRED)

public:
    explicit WindowShape(QObject *parent = nullptr);

    [[nodiscard]] QQuickWindow *window() const
    {
        return m_window;
    }
    void setWindow(QQuickWindow *window);
    // While it is absent, the window takes the pointer nowhere and blurs nothing, whatever its shape says.
    static void setAbsent(QQuickWindow *window, bool absent);
    // The region depends on the scale of the monitor.
    bool eventFilter(QObject *watched, QEvent *event) override;

Q_SIGNALS:
    void changed();
    void inputChanged(); // Of their own, because one is often bound to the other.
    void glassChanged();

private:
    void applyLater();
    void apply();
    void applyInput();
    void applyGlass();
    [[nodiscard]] bool isAbsent() const;

    QQuickWindow *m_window = nullptr;
    QList<QRectF> m_input;
    QList<QRectF> m_holes;
    QList<QRectF> m_glass;
    int m_radius = 0;
    bool m_blurred = false;
    bool m_pending = false;
};
} // namespace Orla
