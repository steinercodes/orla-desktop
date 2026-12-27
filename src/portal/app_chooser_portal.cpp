#include "app_chooser_portal.h"

#include "notice_text.h"
#include "requests.h"

#include <QUrl>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int longestThing = 120;

// What is going to be opened, short enough for a sentence.
QString thingOf(const QVariantMap &options)
{
    if (const QString file = options.value(u"filename"_s).toString(); !file.isEmpty()) {
        return plainNoticeLine(file, longestThing);
    }
    const QUrl address(options.value(u"uri"_s).toString());
    if (address.isLocalFile()) {
        return plainNoticeLine(address.fileName(), longestThing);
    }
    // Who is on the other side matters, and a password in the address is not for the screen.
    return plainNoticeLine(address.host().isEmpty() ? address.scheme() : address.host(), longestThing);
}
} // namespace

AppChooserPortal::AppChooserPortal(ConsentQueue &queue, const Choices &choices, QObject *parent)
    : QDBusAbstractAdaptor(parent), m_queue(queue), m_choices(choices)
{
}

void AppChooserPortal::ChooseApplication(const QDBusObjectPath &handle, const QString &application,
                                         const QString & /*parentWindow*/, const QStringList &choices,
                                         const QVariantMap &options, const QDBusMessage &message, uint & /*response*/,
                                         QVariantMap & /*results*/)
{
    auto *request = new PortalRequest(handle, message, this);
    const QString path = handle.path();
    const QString last = options.value(u"last_choice"_s).toString();
    const QList<Choice> applications = installed(choices, last);
    const QString thing = thingOf(options);
    const QString asking = m_choices.nameOf(application);
    const ConsentQuestion question{
        .asker = application,
        .title = thing.isEmpty() ? tr("Open with") : tr("Open “%1” with").arg(thing),
        .body = applications.isEmpty() ? tr("%1 wants to open it, and no installed application can.").arg(asking)
                                       : tr("%1 wants to open it in another application.").arg(asking),
        .acceptText = tr("Open"),
        .rejectText = tr("Cancel"),
        .kinds = ChoiceKind::Application,
        .applications = applications,
    };
    const auto id = m_queue.ask(question, [this, request, path](const ConsentQueue::Reply &reply) {
        m_asked.remove(path);
        if (reply.answer != ConsentAnswer::Accepted) {
            request->reply(PortalResponse::Cancelled);
            return;
        }
        QVariantMap results{{u"choice"_s, reply.choice}};
        if (!reply.activationToken.isEmpty()) {
            results.insert(u"activation_token"_s, reply.activationToken);
        }
        request->reply(PortalResponse::Success, results);
    });
    m_asked.insert(path, {.id = id, .last = last});
    connect(request, &PortalRequest::closed, this, [this, id] { m_queue.withdraw(id); });
}

void AppChooserPortal::UpdateChoices(const QDBusObjectPath &handle, const QStringList &choices)
{
    if (const auto asked = m_asked.constFind(handle.path()); asked != m_asked.cend()) {
        m_queue.setApplications(asked->id, installed(choices, asked->last));
    }
}

QList<Choice> AppChooserPortal::installed(const QStringList &ids, const QString &last) const
{
    // Some programs have a second entry, which is hidden from the menu and looks the same.
    const auto isThere = [](const QList<Choice> &list, const Choice &one) {
        return std::ranges::any_of(list, [&one](const Choice &other) {
            return other.id == one.id || (other.name == one.name && other.icon == one.icon);
        });
    };
    QList<Choice> result;
    for (const bool inMenu : {true, false}) {
        for (const QString &id : ids) {
            const auto one = m_choices.application(id);
            if (one && m_choices.isInMenu(id) == inMenu && result.size() < most && !isThere(result, *one)) {
                result.append(*one);
            }
        }
    }
    // The one of the last time first, and not chosen.
    std::ranges::stable_partition(result, [&last](const Choice &one) { return one.id == last; });
    return result;
}
} // namespace Orla
