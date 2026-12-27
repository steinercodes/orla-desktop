#include "requests.h"

#include <QDBusConnection>

#include <utility>

namespace Orla
{
PortalRequest::PortalRequest(const QDBusObjectPath &handle, const QDBusMessage &message, QObject *parent)
    : QObject(parent), m_message(message)
{
    m_message.setDelayedReply(true);
    QDBusConnection::sessionBus().registerObject(handle.path(), this, QDBusConnection::ExportScriptableInvokables);
}

void PortalRequest::reply(PortalResponse response, const QVariantMap &results)
{
    finish(m_message.createReply({static_cast<uint>(response), results}));
}

void PortalRequest::replyError(const QString &name, const QString &text)
{
    finish(m_message.createErrorReply(name, text));
}

void PortalRequest::finish(const QDBusMessage &message)
{
    QDBusConnection::sessionBus().send(message);
    // Not a moment longer: nobody may close what was answered.
    disconnect(this, &PortalRequest::closed, nullptr, nullptr);
    deleteLater();
}

PortalSession::PortalSession(const QDBusObjectPath &path, QObject *parent) : QObject(parent), m_path(path.path())
{
    QDBusConnection::sessionBus().registerObject(m_path, this,
                                                 QDBusConnection::ExportScriptableInvokables |
                                                     QDBusConnection::ExportScriptableSignals |
                                                     QDBusConnection::ExportScriptableProperties);
}

void PortalSession::end()
{
    if (!m_isEnded) {
        Q_EMIT Closed();
        Close();
    }
}

void PortalSession::Close()
{
    if (!std::exchange(m_isEnded, true)) {
        Q_EMIT ended();
        deleteLater();
    }
}

PortalHold::PortalHold(const QDBusObjectPath &handle, QObject *parent) : QObject(parent)
{
    QDBusConnection::sessionBus().registerObject(handle.path(), this, QDBusConnection::ExportScriptableInvokables);
}

void PortalHold::Close()
{
    Q_EMIT closed();
    deleteLater();
}
} // namespace Orla
