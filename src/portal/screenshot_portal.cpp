#include "screenshot_portal.h"

#include "screenshot_file.h"

#include <QStandardPaths>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace Orla
{
ScreenshotPortal::ScreenshotPortal(ConsentQueue &queue, Choices &choices, QObject *parent)
    : QDBusAbstractAdaptor(parent), m_queue(queue), m_choices(choices)
{
}

void ScreenshotPortal::Screenshot(const QDBusObjectPath &handle, const QString &application,
                                  const QString & /*parentWindow*/, const QVariantMap &options,
                                  const QDBusMessage &message, uint & /*response*/, QVariantMap & /*results*/)
{
    auto *request = new PortalRequest(handle, message, this);
    // The service has already asked, through AccessPortal or on an earlier occasion.
    if (options.value(u"permission_store_checked"_s).toBool() && !options.value(u"interactive"_s).toBool()) {
        deliver(request, std::nullopt);
        return;
    }
    const ChoiceKinds kinds = ChoiceKind::Monitor | ChoiceKind::Window;
    const ConsentQuestion question{
        .asker = application,
        .title = tr("%1 wants to take a picture of the screen").arg(m_choices.nameOf(application)),
        .body = tr("Choose what it will get. It is a single picture."),
        .acceptText = tr("Take the picture"),
        .rejectText = tr("Cancel"),
        .kinds = kinds,
    };
    const auto id = m_queue.ask(question, [this, request, kinds](const ConsentQueue::Reply &reply) {
        const auto choice = m_choices.find(reply.choice, kinds);
        if (reply.answer != ConsentAnswer::Accepted) {
            request->reply(PortalResponse::Cancelled);
        } else if (!choice) {
            request->reply(PortalResponse::Failed);
        } else {
            deliver(request, choice);
        }
    });
    connect(request, &PortalRequest::closed, this, [this, id] { m_queue.withdraw(id); });
}

void ScreenshotPortal::deliver(PortalRequest *request, const std::optional<Choice> &choice)
{
    // The next question must not be in the picture.
    m_queue.pause();
    m_grabber.grab(choice, [this, request](const QImage &image) {
        m_queue.resume();
        const QString file =
            image.isNull() ? QString()
                           : saveScreenshot(image, QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
                                            QDateTime::currentDateTime());
        if (file.isEmpty()) {
            request->reply(PortalResponse::Failed);
        } else {
            request->reply(PortalResponse::Success,
                           {{u"uri"_s, QUrl::fromLocalFile(file).toString(QUrl::FullyEncoded)}});
        }
    });
}
} // namespace Orla
