#pragma once

#include "consent_queue.h"

#include <QDBusAbstractAdaptor>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QVariantMap>

namespace Orla
{
// Plain questions about a permission. The portal service writes the text and remembers the answer.
class AccessPortal : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.Access")

public:
    // The queue has to live longer than the portal.
    AccessPortal(ConsentQueue &queue, QObject *parent);

public Q_SLOTS:
    void AccessDialog(const QDBusObjectPath &handle, const QString &application, const QString &parentWindow,
                      const QString &title, const QString &subtitle, const QString &body, const QVariantMap &options,
                      const QDBusMessage &message, uint &response, QVariantMap &results);

private:
    ConsentQueue &m_queue;
};
} // namespace Orla
