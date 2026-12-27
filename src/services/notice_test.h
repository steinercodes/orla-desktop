#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Sends a notice as any program does, to see how they arrive.
class NoticeTest : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit NoticeTest(QObject *parent = nullptr) : NoticeTest(QDBusConnection::sessionBus(), parent) {}
    explicit NoticeTest(const QDBusConnection &bus, QObject *parent = nullptr) : QObject(parent), m_bus(bus) {}

    Q_INVOKABLE void send(const QString &title, const QString &body);

Q_SIGNALS:
    // Nobody in this session receives them.
    void failed();

private:
    QDBusConnection m_bus;
    uint m_last = 0; // Another one takes its place.
};
} // namespace Orla
