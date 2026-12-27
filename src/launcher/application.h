#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace Orla
{
// What Orla shows and needs to know of an installed application. The rest stays in its desktop entry.
struct Application {
    QString id{};          // Of the desktop entry: "firefox.desktop".
    QString name{};        // The one shown.
    QString description{}; // Only searched for, like the names below.
    QStringList otherNames{};
    QString icon{};         // A name of the icon theme or a path, or the name of an icon of Orla.
    bool ownIcon = false;   // "icon" is one of Orla, from design/img.
    QString windowClass{};  // StartupWMClass.
    QString program{};      // The file that it runs, without its folder. Empty for what runs any program.
    bool oneWindow = false; // It never has a second window.

    bool operator==(const Application &) const = default;
};
using Applications = QList<Application>;
} // namespace Orla
