#pragma once

#include <QString>
#include <QStringList>

namespace orla::proof {

struct WindowInfo {
    QString id;
    QString appId;
    QString title;
    QStringList desktops;
    bool active = false;
    bool minimized = false;
    bool skipTaskbar = false;

    bool operator==(const WindowInfo &) const = default;
};

} // namespace orla::proof
