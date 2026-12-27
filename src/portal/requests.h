#pragma once

#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QObject>
#include <QVariantMap>

namespace Orla
{
// The meaning of the numbers is of org.freedesktop.portal.Request.
enum class PortalResponse : quint8 { Success = 0, Cancelled = 1, Failed = 2 };

// One call of the portal service that is answered later. It is on the bus, where the service can close it, until then.
class PortalRequest : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.Request")

public:
    PortalRequest(const QDBusObjectPath &handle, const QDBusMessage &message, QObject *parent);

    // Each of these is the last use of the object.
    void reply(PortalResponse response, const QVariantMap &results = {});
    void replyError(const QString &name, const QString &text);

    Q_SCRIPTABLE void Close()
    {
        Q_EMIT closed();
    }

Q_SIGNALS:
    void closed();

private:
    void finish(const QDBusMessage &message);

    QDBusMessage m_message;
};

// Something that goes on after its call, until either side closes it.
class PortalSession : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.Session")
    Q_PROPERTY(uint version READ version CONSTANT SCRIPTABLE true)

public:
    PortalSession(const QDBusObjectPath &path, QObject *parent);

    [[nodiscard]] uint version() const // NOLINT(readability-convert-member-functions-to-static)
    {
        return 1;
    }
    [[nodiscard]] QString path() const
    {
        return m_path;
    }

    // Ends it and tells the application. The object goes away.
    void end();

    // Of the application, which needs no signal for it.
    Q_SCRIPTABLE void Close();

Q_SIGNALS:
    Q_SCRIPTABLE void Closed();
    void ended();

private:
    QString m_path;
    bool m_isEnded = false;
};

// Something that is there for as long as its request, without an answer: what the application asked for is over when it
// closes the request.
class PortalHold : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.Request")

public:
    PortalHold(const QDBusObjectPath &handle, QObject *parent);

    Q_SCRIPTABLE void Close();

Q_SIGNALS:
    void closed();
};
} // namespace Orla
