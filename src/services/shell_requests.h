#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QWindow>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// What an application of Orla asks the shell to open: src/shell/shell_commands.h.
class ShellRequests : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit ShellRequests(QObject *parent = nullptr) : ShellRequests(QDBusConnection::sessionBus(), parent) {}
    explicit ShellRequests(const QDBusConnection &bus, QObject *parent = nullptr) : QObject(parent), m_bus(bus) {}

    // The settings, in one of their sections. "from" is the window where the person asked.
    Q_INVOKABLE void openSettings(const QString &section, QWindow *from);
    // For the virtual desktop in front, when each one has its own wallpaper.
    Q_INVOKABLE void useWallpaper(const QString &id);
    Q_INVOKABLE void showWelcome();

Q_SIGNALS:
    // The shell is not there.
    void refused();

private:
    void ask(const QString &method, const QVariantList &arguments);

    QDBusConnection m_bus;
};
} // namespace Orla
