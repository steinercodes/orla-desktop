#pragma once

#include <QHash>
#include <QObject>
#include <QPointF>
#include <QQmlEngine>
#include <QString>
#include <QTimer>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

class QDBusPendingCall;

namespace Orla
{
class Shell;

// Whether the overview is open, on all monitors at once. The shell draws it, and the effect of src/overview, inside of
// the compositor, draws the windows smaller at the places that each monitor tells here.
class Overview : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The monitors have to tell their places. It is not open yet: that depends on the compositor.
    Q_PROPERTY(bool requested READ isRequested NOTIFY requestedChanged)
    Q_PROPERTY(bool open READ isOpen NOTIFY openChanged)
    // Milliseconds of the way of the windows, or 0 without motion.
    Q_PROPERTY(int movement MEMBER m_movement NOTIFY movementChanged)

public:
    explicit Overview(Shell &shell, QObject *parent = nullptr);
    static Overview *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isRequested() const
    {
        return m_requested;
    }
    [[nodiscard]] bool isOpen() const
    {
        return m_open;
    }

    Q_INVOKABLE void toggle();
    Q_INVOKABLE void show();
    Q_INVOKABLE void hide();
    // The windows of one monitor: OverviewScreen::places(). Nothing for a monitor that left.
    Q_INVOKABLE void setPlaces(const QString &output, const QVariantMap &places);
    // The window follows the pointer, with its middle here, until "drop" takes it back to its place.
    Q_INVOKABLE void drag(const QString &window, const QPointF &middle);
    // Or, when it "leaves" to another desktop, only if that does not happen.
    Q_INVOKABLE void drop(bool leaves);
    // For the bar and the dock, when they no longer need it. While the overview is open, it stays there.
    Q_INVOKABLE void returnKeyboard();

Q_SIGNALS:
    void requestedChanged();
    void openChanged();
    void movementChanged();
    // A short text for the person.
    void message(const QString &text);

private:
    void send();
    void setState(bool requested, bool open);
    static QDBusPendingCall ask(const QString &method, const QVariantList &arguments);

    Shell &m_shell;
    bool m_requested = false;
    bool m_open = false;
    int m_movement = 0;
    QHash<QString, QVariantMap> m_places; // By monitor.
    QString m_sent;
    QTimer m_later; // The monitors tell theirs one after the other.
};
} // namespace Orla
