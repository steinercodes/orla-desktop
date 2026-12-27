#pragma once

#include <QDBusConnection>
#include <QList>
#include <QObject>
#include <QUrl>
#include <QWindow>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Asks the application that shows folders for something, by the name that every desktop uses in the session bus. In a
// session of Orla, src/shell/folder_shower.h answers.
class FileManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit FileManager(QObject *parent = nullptr) : FileManager(QDBusConnection::sessionBus(), parent) {}
    explicit FileManager(const QDBusConnection &bus, QObject *parent = nullptr) : QObject(parent), m_bus(bus) {}

    // In their folder, selected. "from" is the window where the person asked.
    Q_INVOKABLE void show(const QList<QUrl> &files, QWindow *from);
    Q_INVOKABLE void showProperties(const QList<QUrl> &files, QWindow *from);

Q_SIGNALS:
    void refused();

private:
    void ask(const QString &method, const QList<QUrl> &files, QWindow *from);

    QDBusConnection m_bus;
};
} // namespace Orla
