#pragma once

#include "choices.h"
#include "consent_queue.h"
#include "requests.h"
#include "screen_grabber.h"

#include <QDBusAbstractAdaptor>

namespace Orla
{
class ScreenshotPortal : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.Screenshot")
    Q_PROPERTY(uint version READ version CONSTANT)

public:
    // The queue and the choices have to live longer than the portal.
    ScreenshotPortal(ConsentQueue &queue, Choices &choices, QObject *parent);

    [[nodiscard]] uint version() const // NOLINT(readability-convert-member-functions-to-static)
    {
        return 2;
    }

public Q_SLOTS:
    void Screenshot(const QDBusObjectPath &handle, const QString &application, const QString &parentWindow,
                    const QVariantMap &options, const QDBusMessage &message, uint &response, QVariantMap &results);

private:
    void deliver(PortalRequest *request, const std::optional<Choice> &choice);

    ConsentQueue &m_queue;
    Choices &m_choices;
    ScreenGrabber m_grabber;
};
} // namespace Orla
