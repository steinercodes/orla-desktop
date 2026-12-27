#include "app_entry.h"

#include "app_identity.h"

#include <QCoreApplication>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
const QString browserPlace = u"browser"_s;
const QString terminalPlace = u"terminal"_s;

// The name of an application in the preferences.
QString pinOf(const AppCatalog &catalog, const QString &application)
{
    if (application.isEmpty()) {
        return {};
    }
    return application == catalog.browser()    ? browserPlace
           : application == catalog.terminal() ? terminalPlace
                                               : application;
}

QString applicationOfPin(const AppCatalog &catalog, const QString &pin)
{
    return pin == browserPlace ? catalog.browser() : pin == terminalPlace ? catalog.terminal() : pin;
}

// What tells apart the windows of an application, also of one that is not installed.
QString keyOf(const AppCatalog &catalog, const WindowInfo &window)
{
    const Application *application = applicationOfWindow(catalog.applications(), window.application);
    return application ? pinOf(catalog, application->id) : "window:"_L1 + window.application;
}

struct Running {
    QString key;
    QList<WindowInfo> windows; // The most recently used first.
};

QList<Running> runningApplications(const Surroundings &around)
{
    QList<Running> result;
    for (const WindowInfo &window : around.windows) {
        const QString key = keyOf(around.catalog, window);
        auto known = std::ranges::find(result, key, &Running::key);
        if (known == result.end()) {
            result.append({.key = key, .windows = {}});
            known = result.end() - 1;
        }
        known->windows.append(window);
    }
    for (Running &running : result) {
        std::ranges::stable_sort(running.windows, std::greater(), &WindowInfo::height);
    }
    return result;
}

AppEntry describe(const Surroundings &around, const Application &application)
{
    const QString pin = pinOf(around.catalog, application.id);
    const auto isIn = [&](const QStringList &names) { return names.contains(pin) || names.contains(application.id); };
    return {.id = pin,
            .application = application.id,
            .pin = pin,
            .name = application.name,
            .icon = application.icon,
            .ownIcon = application.ownIcon,
            .oneWindow = application.oneWindow,
            .pinned = isIn(around.preferences.pins),
            .favorite = isIn(around.preferences.favorites)};
}

void addWindows(AppEntry &entry, const QList<WindowInfo> &windows)
{
    entry.active = std::ranges::any_of(windows, &WindowInfo::active);
    std::ranges::transform(windows, std::back_inserter(entry.windows), &WindowInfo::id);
}
} // namespace

std::optional<AppEntry> entryOfPlace(const Surroundings &around, const QString &pin)
{
    if (const Application *application = around.catalog.find(applicationOfPin(around.catalog, pin))) {
        return describe(around, *application);
    }
    if (pin != browserPlace && pin != terminalPlace) {
        return std::nullopt;
    }
    return AppEntry{.id = pin,
                    .pin = pin,
                    .name = pin == browserPlace ? AppCatalog::tr("Browser") : AppCatalog::tr("Terminal"),
                    .icon = pin,
                    .ownIcon = true,
                    .available = false,
                    .pinned = around.preferences.pins.contains(pin),
                    .favorite = around.preferences.favorites.contains(pin)};
}

AppEntry entryOfWindow(const Surroundings &around, const WindowInfo &window)
{
    if (const Application *application = applicationOfWindow(around.catalog.applications(), window.application)) {
        return describe(around, *application);
    }
    if (window.application == "orla-shell"_L1) {
        return {.id = keyOf(around.catalog, window),
                .name = window.title,
                .icon = u"settings"_s,
                .ownIcon = true,
                .oneWindow = true};
    }
    // For a program that did not say which window it asks from.
    if (window.application == "orla-portal"_L1) {
        return {.id = keyOf(around.catalog, window),
                .name = window.title,
                .icon = u"files"_s,
                .ownIcon = true,
                .oneWindow = true};
    }
    return {.id = keyOf(around.catalog, window),
            .name = window.application.isEmpty() ? window.title : window.application,
            .icon = window.application};
}

QList<AppEntry> dockEntries(const Surroundings &around, bool labels)
{
    const QList<Running> running = runningApplications(around);
    const QString &desktop = around.currentDesktop;
    QList<AppEntry> result;
    for (const QString &pin : around.preferences.pins) {
        std::optional<AppEntry> entry = entryOfPlace(around, pin);
        if (!entry || std::ranges::contains(result, entry->id, &AppEntry::id)) {
            continue;
        }
        const auto open = std::ranges::find(running, entry->id, &Running::key);
        if (open != running.end()) {
            if (labels &&
                std::ranges::any_of(open->windows, [&desktop](const auto &window) { return window.isOn(desktop); })) {
                continue; // Its windows stand for it.
            }
            addWindows(*entry, open->windows);
        }
        result.append(*entry);
    }
    if (labels) {
        for (const WindowInfo &window : around.windows) {
            if (window.isOn(desktop)) {
                AppEntry entry = entryOfWindow(around, window);
                entry.id = window.id;
                entry.name = window.title.isEmpty() ? entry.name : window.title;
                entry.labelled = true;
                addWindows(entry, {window});
                result.append(entry);
            }
        }
        return result;
    }
    for (const Running &application : running) {
        if (!std::ranges::contains(result, application.key, &AppEntry::id)) {
            AppEntry entry = entryOfWindow(around, application.windows.constFirst());
            addWindows(entry, application.windows);
            result.append(entry);
        }
    }
    return result;
}

int dockApplications(const Surroundings &around)
{
    return static_cast<int>(dockEntries(around, false).size());
}

QList<AppEntry> entriesOf(const Surroundings &around, const Applications &applications)
{
    const QList<Running> running = runningApplications(around);
    QList<AppEntry> result;
    result.reserve(applications.size());
    for (const Application &application : applications) {
        AppEntry entry = describe(around, application);
        const auto open = std::ranges::find(running, entry.id, &Running::key);
        if (open != running.end()) {
            addWindows(entry, open->windows);
        }
        result.append(entry);
    }
    return result;
}

QList<AppEntry> favoriteEntries(const Surroundings &around)
{
    Applications applications;
    for (const QString &pin : around.preferences.favorites) {
        const Application *application = around.catalog.find(applicationOfPin(around.catalog, pin));
        if (application && !std::ranges::contains(applications, application->id, &Application::id)) {
            applications.append(*application);
        }
    }
    return entriesOf(around, applications);
}

QString nameOfPin(const AppCatalog &catalog, const QString &pin)
{
    return pinOf(catalog, applicationOfPin(catalog, pin));
}
} // namespace Orla
