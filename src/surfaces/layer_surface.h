#pragma once

#include <QObject>
#include <QQmlParserStatus>
#include <QQuickWindow>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Makes a window a part of the desktop, and keeps it where its properties say. Declare it inside of that window, which
// has to stay hidden until "ready".
class LayerSurface : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    QML_ELEMENT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(QQuickWindow *window MEMBER m_window NOTIFY changed REQUIRED)
    // The name of a monitor. A change only has effect while the window is hidden.
    Q_PROPERTY(QString output MEMBER m_output NOTIFY changed REQUIRED)
    Q_PROPERTY(Layer layer MEMBER m_layer NOTIFY changed REQUIRED)
    // Between two opposite edges the compositor gives the length.
    Q_PROPERTY(Qt::Edges edges MEMBER m_edges NOTIFY changed REQUIRED)
    Q_PROPERTY(int thickness MEMBER m_thickness NOTIFY changed)
    // How much of the edge windows may not cover. With -1 the surface itself ignores what others reserve.
    Q_PROPERTY(int zone MEMBER m_zone NOTIFY changed)
    Q_PROPERTY(Keyboard keyboard MEMBER m_keyboard NOTIFY changed)
    // KWin takes some names as a type of window. All but "desktop" and "dock" disappear when it shows the desktop.
    Q_PROPERTY(QString role MEMBER m_role NOTIFY changed REQUIRED)
    Q_PROPERTY(bool ready READ isReady NOTIFY readyChanged)
    // See rehearse(). A window whose "visible" follows something else has to be hidden for it.
    Q_PROPERTY(bool rehearsing READ isRehearsing NOTIFY rehearsingChanged)

public:
    // With a smaller type, the QML compiler of Qt 6.12.1 crashes. NOLINTBEGIN(performance-enum-size)
    enum class Layer { Background, Below, Above, Overlay };
    Q_ENUM(Layer)
    enum class Keyboard { Never, OnDemand, Always };
    Q_ENUM(Keyboard)
    // NOLINTEND(performance-enum-size)

    explicit LayerSurface(QObject *parent = nullptr);

    void classBegin() override {}
    void componentComplete() override;

    [[nodiscard]] bool isReady() const
    {
        return m_ready;
    }
    [[nodiscard]] bool isRehearsing() const
    {
        return m_rehearsing;
    }

    // A window that shows for the first time connects to the graphics card, and prepares all that it has to draw. That
    // takes longer than several frames, in which the other windows wait too. So it can show once before anybody opens
    // it, with nothing to see, and without pointer and keyboard. "output" is for one that has no monitor yet.
    Q_INVOKABLE void rehearse(const QString &output);
    // At once, because the person opens it. Nothing happens when it does not rehearse.
    Q_INVOKABLE void stopRehearsal();

Q_SIGNALS:
    void changed();
    void readyChanged();
    void rehearsingChanged();
    // Also when there was nothing to do.
    void rehearsed();

private:
    void apply();
    [[nodiscard]] bool hasThickness() const;
    void resizeOn(const QScreen *screen);
    void keepThickness();
    void countFrame();
    void watch();

    QQuickWindow *m_window = nullptr;
    QString m_output;
    QString m_role;
    Layer m_layer = Layer::Above;
    Keyboard m_keyboard = Keyboard::Never;
    Qt::Edges m_edges;
    int m_thickness = 0;
    int m_zone = -1;
    bool m_complete = false;
    bool m_ready = false;
    bool m_rehearsing = false;
    int m_frames = 0;
    // Since something changed.
    int m_corrections = 0;
    // The compositor may not ask for any frame, as while the screen is off.
    QTimer m_patience;
};
} // namespace Orla
