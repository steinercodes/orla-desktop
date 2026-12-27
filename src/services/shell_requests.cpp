#include "shell_requests.h"

#include "activation_token.h"
#include "pending_call.h"

#include <QDBusMessage>

using namespace Qt::StringLiterals;

namespace Orla
{
void ShellRequests::openSettings(const QString &section, QWindow *from)
{
    whenActivationToken(from, u"org.orla.Settings"_s, this,
                        [this, section](const QString &token) { ask(u"OpenSettings"_s, {section, token}); });
}

void ShellRequests::useWallpaper(const QString &id)
{
    ask(u"UseWallpaper"_s, {id});
}

void ShellRequests::showWelcome()
{
    ask(u"ShowWelcome"_s, {});
}

void ShellRequests::ask(const QString &method, const QVariantList &arguments)
{
    constexpr auto service = "org.orla.Shell"_L1;
    QDBusMessage message = QDBusMessage::createMethodCall(service, u"/org/orla/Shell"_s, service, method);
    message.setArguments(arguments);
    message.setAutoStartService(false);
    whenAnswered(m_bus.asyncCall(message), this, [this](const QDBusPendingCall &answer) {
        if (answer.isError()) {
            Q_EMIT refused();
        }
    });
}
} // namespace Orla
