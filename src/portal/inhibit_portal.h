#pragma once

#include "choices.h"
#include "requests.h"

#include <QDBusAbstractAdaptor>
#include <QHash>

namespace Orla
{
// Lets an application keep the screen on and the session open, for example while it plays a video. Nothing in Orla
// suspends the computer on its own, and to leave the session already waits for each window: there is nothing to do for
// the other requests.
class InhibitPortal : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.Inhibit")

public:
    // The choices have to live longer than the portal.
    InhibitPortal(const Choices &choices, QObject *parent);

public Q_SLOTS:
    void Inhibit(const QDBusObjectPath &handle, const QString &application, const QString &window, uint flags,
                 const QVariantMap &options);
    [[nodiscard]] uint CreateMonitor(const QDBusObjectPath &handle, const QDBusObjectPath &sessionHandle,
                                     const QString &application, const QString &window);
    // Orla never asks before the end of the session, because closing the windows is that question.
    void QueryEndResponse(const QDBusObjectPath &sessionHandle);

Q_SIGNALS:
    void StateChanged(const QDBusObjectPath &sessionHandle, const QVariantMap &state);

private Q_SLOTS:
    void setLocked(bool locked);

private:
    void tell(const QString &path);

    const Choices &m_choices;
    QHash<QString, PortalSession *> m_monitors;
    bool m_isLocked = false;
};
} // namespace Orla
