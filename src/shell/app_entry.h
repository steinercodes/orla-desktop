#pragma once

#include "app_catalog.h"
#include "desktop.h"
#include "workspace.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// An application, or one of its windows, as the dock, the bar and the menu of applications show it.
struct AppEntry {
    Q_GADGET
    QML_VALUE_TYPE(appEntry)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString application MEMBER application)
    Q_PROPERTY(QString pin MEMBER pin)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString icon MEMBER icon)
    Q_PROPERTY(bool ownIcon MEMBER ownIcon)
    Q_PROPERTY(bool available MEMBER available)
    Q_PROPERTY(bool oneWindow MEMBER oneWindow)
    Q_PROPERTY(bool pinned MEMBER pinned)
    Q_PROPERTY(bool favorite MEMBER favorite)
    Q_PROPERTY(bool active MEMBER active)
    Q_PROPERTY(bool labelled MEMBER labelled)
    Q_PROPERTY(QStringList windows MEMBER windows)

public:
    QString id{};
    QString application{}; // The id of its desktop entry. Empty for a window that no installed application claims.
    QString pin{};         // How the preferences name it: like "application", or the place "browser" or "terminal".
    QString name{};        // Of the application, or the title of the window when "labelled".
    QString icon{};
    bool ownIcon = false;  // "icon" is one of Orla.
    bool available = true; // False for a place of the design without an installed application.
    bool oneWindow = false;
    bool pinned = false;
    bool favorite = false;
    bool active = false;
    bool labelled = false; // It stands for a single window, with its title.
    QStringList windows{}; // Their ids, the most recently used first.

    bool operator==(const AppEntry &) const = default;
};

// What there is to show. All of it is a snapshot, so the functions below are easy to test.
struct Surroundings {
    const AppCatalog &catalog;
    const Desktop &preferences;
    QList<WindowInfo> windows{};
    QString currentDesktop{};
};

// The pinned ones, and then the open ones in the order of their first window. With "labels", the pinned ones without a
// window on this desktop, and then every window of it.
[[nodiscard]] QList<AppEntry> dockEntries(const Surroundings &around, bool labels);
// How many applications the dock has to fit, with labels or not.
[[nodiscard]] int dockApplications(const Surroundings &around);
[[nodiscard]] QList<AppEntry> entriesOf(const Surroundings &around, const Applications &applications);
[[nodiscard]] QList<AppEntry> favoriteEntries(const Surroundings &around);
// Of something in the dock. A place of the design stays even without an application, so that the person learns the
// reason. Another pin whose application is gone is only skipped, and comes back when it is installed again.
[[nodiscard]] std::optional<AppEntry> entryOfPlace(const Surroundings &around, const QString &pin);
[[nodiscard]] AppEntry entryOfWindow(const Surroundings &around, const WindowInfo &window);
// The preferences may have the same application twice: by itself, and as the place "browser" or "terminal" that it came
// to be later. This is the name that its entry has.
[[nodiscard]] QString nameOfPin(const AppCatalog &catalog, const QString &pin);
} // namespace Orla
