#pragma once

#include "choices.h"
#include "notice_messenger.h"

#include <QDBusAbstractAdaptor>

namespace Orla
{
// What an application wants to happen when the person answers.
struct PortalAction {
    QString name{};
    QVariant target{}; // Not valid without one.

    bool operator==(const PortalAction &) const = default;
};

struct PortalNotice {
    NoticeMessage message{};
    QHash<QString, PortalAction> actions{}; // By the names that the message gives to them.
};

// A notice of org.freedesktop.portal.Notification as the notices of the session take it. "name" is the one of the
// application, whose id may be empty.
[[nodiscard]] PortalNotice noticeOfPortal(const QString &application, const QString &name,
                                          const QVariantMap &notification);

// The notices of the applications that only know the portals. The session has a single list of them.
class NotificationPortal : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.Notification")
    Q_PROPERTY(uint version READ version CONSTANT)
    Q_PROPERTY(QVariantMap SupportedOptions READ supportedOptions CONSTANT)

public:
    // They have to live longer than the portal.
    NotificationPortal(NoticeMessenger &messenger, const Choices &choices, QObject *parent);

    [[nodiscard]] uint version() const // NOLINT(readability-convert-member-functions-to-static)
    {
        return 2;
    }
    // Orla treats no kind of notice in a way of its own.
    [[nodiscard]] QVariantMap supportedOptions() const // NOLINT(readability-convert-member-functions-to-static)
    {
        return {};
    }

public Q_SLOTS:
    void AddNotification(const QString &application, const QString &id, const QVariantMap &notification);
    void RemoveNotification(const QString &application, const QString &id);

Q_SIGNALS:
    void ActionInvoked(const QString &application, const QString &id, const QString &action,
                       const QVariantList &parameter);

private:
    struct Sent {
        QString application{};
        QString id{};
        QHash<QString, PortalAction> actions{};
    };

    void answer(const Sent &sent, const PortalAction &action, const QString &activationToken);

    NoticeMessenger &m_messenger;
    const Choices &m_choices;
    QHash<QString, Sent> m_sent;
};
} // namespace Orla
