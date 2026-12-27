#pragma once

#include "workspace.h"

// A compositor that does what it is asked, and remembers it.
class FakeWorkspace : public Orla::Workspace
{
public:
    QList<Orla::WindowInfo> open;
    QList<Orla::DesktopInfo> places{{.id = QStringLiteral("one"), .name = QStringLiteral("Desktop 1")},
                                    {.id = QStringLiteral("two"), .name = QStringLiteral("Desktop 2")}};
    QString current = QStringLiteral("one");
    QStringList asked;
    // Windows that ask something instead of closing.
    QStringList stubborn;

    [[nodiscard]] QList<Orla::WindowInfo> windows() const override
    {
        return open;
    }
    [[nodiscard]] QList<Orla::DesktopInfo> desktops() const override
    {
        return places;
    }
    [[nodiscard]] QString currentDesktop() const override
    {
        return current;
    }

    // Opens a window over the others.
    void add(const QString &id, const QString &application, const QStringList &desktops = {})
    {
        open.append({.id = id, .application = application, .title = "Title of " + id, .desktops = desktops});
        activate(id);
        asked.clear();
    }
    // No window is active, as when the desktop or the shell has the keyboard.
    void deactivate()
    {
        for (Orla::WindowInfo &window : open) {
            window.active = false;
        }
        Q_EMIT changed();
    }

    void activate(const QString &window) override
    {
        asked.append("activate " + window);
        for (Orla::WindowInfo &other : open) {
            other.active = other.id == window;
            if (other.active) {
                other.minimized = false;
                other.height = ++m_highest;
            }
        }
        Q_EMIT changed();
    }
    void setMinimized(const QString &window, bool minimized) override
    {
        asked.append((minimized ? "minimize " : "restore ") + window);
        for (Orla::WindowInfo &other : open) {
            if (other.id == window) {
                other.minimized = minimized;
                other.active = false;
            }
        }
        Q_EMIT changed();
    }
    void setMaximized(const QString &window, bool maximized) override
    {
        asked.append((maximized ? "maximize " : "unmaximize ") + window);
    }
    void setKeptAbove(const QString &window, bool above) override
    {
        asked.append((above ? "above " : "not above ") + window);
    }
    void close(const QString &window) override
    {
        asked.append("close " + window);
        if (!stubborn.contains(window)) {
            open.removeIf([&window](const Orla::WindowInfo &other) { return other.id == window; });
            Q_EMIT changed();
        }
    }
    void moveTo(const QString &window, const QString &desktop) override
    {
        asked.append("move " + window + " to " + desktop);
    }
    void activateDesktop(const QString &desktop) override
    {
        asked.append("desktop " + desktop);
        current = desktop;
        Q_EMIT changed();
    }
    void renameDesktop(const QString &desktop, const QString &name) override
    {
        asked.append("rename " + desktop + " to " + name);
    }
    void addDesktop(const QString &name) override
    {
        asked.append("add " + name);
        places.append({.id = name, .name = name});
        Q_EMIT changed();
    }
    void removeDesktop(const QString &desktop) override
    {
        asked.append("remove " + desktop);
    }
    void showDesktop() override
    {
        asked.append(QStringLiteral("show desktop"));
    }

private:
    int m_highest = 0;
};
