#pragma once

#include "object_tree.h"

#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The wireless network that this computer makes, to share its connection. NetworkManager makes it and keeps its
// password.
class Hotspot : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The radio of this computer is able to.
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    // Why it cannot now: "off", without the radio, "alone", without another connection to share, or empty.
    Q_PROPERTY(QString obstacle READ obstacle NOTIFY changed)
    Q_PROPERTY(bool on READ isOn WRITE setOn NOTIFY changed)
    Q_PROPERTY(bool starting READ isStarting NOTIFY changed)
    // What the others see.
    Q_PROPERTY(QString name READ name NOTIFY changed)

public:
    explicit Hotspot(const QDBusConnection &bus = QDBusConnection::systemBus(), QObject *parent = nullptr);
    static Hotspot *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isAvailable() const;
    [[nodiscard]] QString obstacle() const;
    // Also while it begins.
    [[nodiscard]] bool isOn() const;
    void setOn(bool on);
    [[nodiscard]] bool isStarting() const;
    [[nodiscard]] QString name() const;

    // Only when the person wants to see it. It answers with password().
    Q_INVOKABLE void askPassword();

    // Without the letters and digits that look like each other.
    [[nodiscard]] static QString newPassword();

Q_SIGNALS:
    void changed();
    void password(const QString &text);
    // "permission" or "other".
    void failed(const QString &reason);

private:
    void look();
    void begin();
    void create();
    void stop();
    void end(const QDBusError &error);
    [[nodiscard]] QString radio() const;
    [[nodiscard]] QString active() const;

    ObjectTree m_tree;
    // It takes a moment until the service has it in its list or takes it away, and the person may change their mind
    // before.
    bool m_asked = false;
    bool m_unwanted = false;
    bool m_stopping = false;
    // The service accepted it, and it did not work yet.
    bool m_beginning = false;
};
} // namespace Orla
