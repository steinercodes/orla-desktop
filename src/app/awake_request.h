#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Keeps the monitors on and the session open while something is shown to a person who touches nothing. It asks by the
// name that every desktop has for it, and a program that ends takes its request away.
class AwakeRequest : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool active READ isActive WRITE setActive NOTIFY activeChanged)
    // For the person, where the desktop shows who keeps it open.
    Q_PROPERTY(QString reason MEMBER m_reason NOTIFY reasonChanged)

public:
    explicit AwakeRequest(QObject *parent = nullptr) : AwakeRequest(QDBusConnection::sessionBus(), parent) {}
    explicit AwakeRequest(const QDBusConnection &bus, QObject *parent = nullptr) : QObject(parent), m_bus(bus) {}
    ~AwakeRequest() override;
    Q_DISABLE_COPY_MOVE(AwakeRequest)

    [[nodiscard]] bool isActive() const
    {
        return m_isActive;
    }
    void setActive(bool active);

Q_SIGNALS:
    void activeChanged();
    void reasonChanged();

private:
    void ask();
    void release(uint number);

    QDBusConnection m_bus;
    QString m_reason;
    bool m_isActive = false;
    bool m_isAsking = false;
    uint m_number = 0; // What ends it, or 0.
};
} // namespace Orla
