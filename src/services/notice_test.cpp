#include "notice_test.h"

#include "pending_call.h"

#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QGuiApplication>

using namespace Qt::StringLiterals;

namespace Orla
{
void NoticeTest::send(const QString &title, const QString &body)
{
    constexpr auto service = "org.freedesktop.Notifications"_L1;
    QDBusMessage call =
        QDBusMessage::createMethodCall(service, u"/org/freedesktop/Notifications"_s, service, u"Notify"_s);
    call.setArguments({QGuiApplication::applicationDisplayName(), m_last, QString(), title, body, QStringList(),
                       QVariantMap{{u"desktop-entry"_s, QGuiApplication::desktopFileName()}}, -1});
    whenAnswered(m_bus.asyncCall(call), this, [this](const QDBusPendingCall &answer) {
        const QDBusPendingReply<uint> reply = answer;
        if (reply.isError()) {
            Q_EMIT failed();
        } else {
            m_last = reply.value();
        }
    });
}
} // namespace Orla
