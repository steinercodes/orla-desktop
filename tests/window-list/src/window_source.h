#pragma once

#include "window_info.h"

#include <QList>
#include <QObject>

namespace orla::proof {

// Narrow view of a compositor's windows. Requests are asynchronous: the compositor decides,
// and accepted changes come back through the signals. A request returns false when the window
// no longer exists or does not support the operation.
class WindowSource : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    [[nodiscard]] virtual QList<WindowInfo> windows() const = 0;
    virtual bool activate(const QString &id) = 0;
    virtual bool setMinimized(const QString &id, bool minimized) = 0;
    virtual bool close(const QString &id) = 0;
    virtual bool moveToDesktop(const QString &id, const QString &desktopId) = 0;

Q_SIGNALS:
    void windowAdded(const orla::proof::WindowInfo &window);
    void windowChanged(const orla::proof::WindowInfo &window);
    void windowRemoved(const QString &id);
};

} // namespace orla::proof
