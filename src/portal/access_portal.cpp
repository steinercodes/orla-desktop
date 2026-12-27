#include "access_portal.h"

#include "notice_text.h"
#include "requests.h"

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int longestTitle = 300;
constexpr int longestText = 1000;
constexpr int longestButton = 60;

QString buttonText(const QVariantMap &options, const QString &name, const QString &otherwise)
{
    const QString text = plainNoticeLine(options.value(name).toString(), longestButton);
    return text.isEmpty() ? otherwise : text;
}
} // namespace

AccessPortal::AccessPortal(ConsentQueue &queue, QObject *parent) : QDBusAbstractAdaptor(parent), m_queue(queue) {}

void AccessPortal::AccessDialog(const QDBusObjectPath &handle, const QString &application,
                                const QString & /*parentWindow*/, const QString &title, const QString &subtitle,
                                const QString &body, const QVariantMap &options, const QDBusMessage &message,
                                uint & /*response*/, QVariantMap & /*results*/)
{
    auto *request = new PortalRequest(handle, message, this);
    QStringList paragraphs{cleanNotice(subtitle, longestText), cleanNotice(body, longestText)};
    paragraphs.removeAll(QString());
    const ConsentQuestion question{
        .asker = application,
        .title = plainNoticeLine(title, longestTitle),
        .body = paragraphs.join(u'\n'),
        .acceptText = buttonText(options, u"grant_label"_s, tr("Allow")),
        .rejectText = buttonText(options, u"deny_label"_s, tr("Deny")),
    };
    const auto id = m_queue.ask(question, [request](const ConsentQueue::Reply &reply) {
        switch (reply.answer) {
        case ConsentAnswer::Accepted:
            request->reply(PortalResponse::Success);
            break;
        case ConsentAnswer::Rejected:
            request->reply(PortalResponse::Cancelled);
            break;
        case ConsentAnswer::Dismissed:
        case ConsentAnswer::Withdrawn:
            // The service would remember any answer as a refusal, which nobody gave. It does not remember an error.
            request->replyError(u"org.freedesktop.portal.Error.Cancelled"_s, u"Closed without an answer"_s);
            break;
        }
    });
    connect(request, &PortalRequest::closed, this, [this, id] { m_queue.withdraw(id); });
}
} // namespace Orla
