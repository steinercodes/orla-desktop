#include "awake_request.h"

#include <QCoreApplication>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto service = "org.freedesktop.ScreenSaver"_L1;

QDBusMessage question(const QString &method, const QVariantList &arguments)
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, u"/ScreenSaver"_s, service, method);
    message.setArguments(arguments);
    // Nothing starts because of it. Without a lock, there is nothing to keep open.
    message.setAutoStartService(false);
    return message;
}
} // namespace

AwakeRequest::~AwakeRequest()
{
    release(m_number);
}

void AwakeRequest::setActive(bool active)
{
    if (active == m_isActive) {
        return;
    }
    m_isActive = active;
    if (active) {
        ask();
    } else {
        release(std::exchange(m_number, 0));
    }
    Q_EMIT activeChanged();
}

void AwakeRequest::ask()
{
    if (m_isAsking || m_number != 0) {
        return;
    }
    m_isAsking = true;
    const auto call = m_bus.asyncCall(question(u"Inhibit"_s, {QCoreApplication::applicationName(), m_reason}));
    auto *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        m_isAsking = false;
        const QDBusPendingReply<uint> answer = *watcher;
        m_number = answer.isError() ? 0 : answer.value();
        // It may have ended before the answer.
        if (!m_isActive) {
            release(std::exchange(m_number, 0));
        }
    });
}

void AwakeRequest::release(uint number)
{
    if (number != 0) {
        m_bus.asyncCall(question(u"UnInhibit"_s, {number}));
    }
}
} // namespace Orla
