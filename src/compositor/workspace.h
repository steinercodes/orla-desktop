#pragma once

#include <QList>
#include <QObject>
#include <QRect>
#include <QString>
#include <QStringList>

namespace Orla
{
// A window as the compositor tells it.
struct WindowInfo {
    Q_GADGET
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString title MEMBER title)
    Q_PROPERTY(QStringList desktops MEMBER desktops)
    Q_PROPERTY(bool active MEMBER active)
    Q_PROPERTY(bool minimized MEMBER minimized)
    Q_PROPERTY(bool maximized MEMBER maximized)
    Q_PROPERTY(bool keptAbove MEMBER keptAbove)
    Q_PROPERTY(bool canClose MEMBER canClose)
    Q_PROPERTY(bool canMinimize MEMBER canMinimize)
    Q_PROPERTY(bool canMaximize MEMBER canMaximize)

public:
    QString id{};
    QString application{}; // Its app_id.
    QString title{};
    QStringList desktops{}; // Empty for a window that is on all of them.
    QRect geometry{};       // In the coordinates of all monitors together.
    int height = 0;         // The highest one is over the others.
    bool active = false;
    bool minimized = false;
    bool maximized = false;
    bool keptAbove = false;
    bool canClose = true;
    bool canMinimize = true;
    bool canMaximize = true;

    bool operator==(const WindowInfo &) const = default;

    [[nodiscard]] bool isOn(const QString &desktop) const
    {
        return desktops.isEmpty() || desktops.contains(desktop);
    }
};

struct DesktopInfo {
    Q_GADGET
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)

public:
    QString id{};
    QString name{};

    bool operator==(const DesktopInfo &) const = default;
};

// The windows and the virtual desktops of the session. The compositor decides: a request only asks, and what it accepts
// comes back through "changed". A request for something that no longer exists is ignored.
class Workspace : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    // Those a person works with, in the order they were opened.
    [[nodiscard]] virtual QList<WindowInfo> windows() const = 0;
    // In their order. Empty when the compositor does not tell them.
    [[nodiscard]] virtual QList<DesktopInfo> desktops() const = 0;
    [[nodiscard]] virtual QString currentDesktop() const = 0;

    virtual void activate(const QString &window) = 0;
    virtual void setMinimized(const QString &window, bool minimized) = 0;
    virtual void setMaximized(const QString &window, bool maximized) = 0;
    virtual void setKeptAbove(const QString &window, bool above) = 0;
    virtual void close(const QString &window) = 0;
    // An empty desktop means all of them.
    virtual void moveTo(const QString &window, const QString &desktop) = 0;

    virtual void activateDesktop(const QString &desktop) = 0;
    virtual void addDesktop(const QString &name) = 0;
    virtual void renameDesktop(const QString &desktop, const QString &name) = 0;
    virtual void removeDesktop(const QString &desktop) = 0;
    // Minimizes everything for a moment, until a window is used again.
    virtual void showDesktop() = 0;

Q_SIGNALS:
    // Once for everything that changed together.
    void changed();
};
} // namespace Orla
