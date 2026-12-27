#include "notice_messenger.h"

#include "pending_call.h"

#include <QDBusMessage>
#include <QDBusPendingReply>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto service = "org.freedesktop.Notifications"_L1;
constexpr auto path = "/org/freedesktop/Notifications"_L1;

QDBusMessage callOf(const QString &method, const QVariantList &arguments)
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, service, method);
    message.setArguments(arguments);
    // Only the one of the session. Another desktop may have a program that starts with this name.
    message.setAutoStartService(false);
    return message;
}
} // namespace

NoticeMessenger::NoticeMessenger(const QDBusConnection &bus, QObject *parent) : QObject(parent), m_bus(bus)
{
    m_bus.connect(service, path, service, u"ActionInvoked"_s, this, SLOT(actionInvoked(uint, QString)));
    m_bus.connect(service, path, service, u"ActivationToken"_s, this, SLOT(tokenArrived(uint, QString)));
    m_bus.connect(service, path, service, u"NotificationClosed"_s, this, SLOT(closed(uint)));
}

void NoticeMessenger::send(const QString &key, const NoticeMessage &message)
{
    const auto known = m_entries.find(key);
    if (known == m_entries.end()) {
        if (m_entries.size() < most) {
            m_entries.insert(key, {});
            dispatch(key, message);
        }
    } else if (known->isWaiting) {
        known->isWithdrawn = false;
        known->next = message;
    } else {
        dispatch(key, message);
    }
}

void NoticeMessenger::withdraw(const QString &key)
{
    const auto known = m_entries.find(key);
    if (known == m_entries.end()) {
        return;
    }
    if (known->isWaiting) {
        known->isWithdrawn = true;
        known->next.reset();
        return;
    }
    const uint number = known->number;
    m_entries.erase(known);
    close(number);
    Q_EMIT gone(key);
}

void NoticeMessenger::dispatch(const QString &key, const NoticeMessage &message)
{
    Entry &entry = m_entries[key];
    entry.isWaiting = true;
    const QDBusMessage call = callOf(u"Notify"_s, {message.name, entry.number, message.icon, message.title,
                                                   message.body, message.actions, message.hints, -1});
    whenAnswered(m_bus.asyncCall(call), this, [this, key](const QDBusPendingCall &answer) {
        const QDBusPendingReply<uint> reply = answer;
        answered(key, reply.isError() ? 0 : reply.value());
    });
}

void NoticeMessenger::answered(const QString &key, uint number)
{
    const auto entry = m_entries.find(key);
    if (entry == m_entries.end()) {
        return;
    }
    entry->isWaiting = false;
    entry->number = number;
    if (number == 0 || entry->isWithdrawn) {
        m_entries.erase(entry);
        close(number);
        Q_EMIT gone(key);
    } else if (entry->next) {
        const NoticeMessage next = *entry->next;
        entry->next.reset();
        dispatch(key, next);
    }
}

void NoticeMessenger::close(uint number)
{
    if (number != 0) {
        m_bus.asyncCall(callOf(u"CloseNotification"_s, {number}));
    }
}

QString NoticeMessenger::keyOf(uint number) const
{
    const auto found =
        std::ranges::find_if(m_entries, [number](const Entry &entry) { return number != 0 && entry.number == number; });
    return found == m_entries.cend() ? QString() : found.key();
}

void NoticeMessenger::tokenArrived(uint number, const QString &token)
{
    if (!keyOf(number).isEmpty()) {
        m_tokens.insert(number, token);
    }
}

void NoticeMessenger::actionInvoked(uint number, const QString &action)
{
    const QString token = m_tokens.take(number);
    if (const QString key = keyOf(number); !key.isEmpty()) {
        Q_EMIT chosen(key, action, token);
    }
}

void NoticeMessenger::closed(uint number)
{
    m_tokens.remove(number);
    const QString key = keyOf(number);
    if (key.isEmpty()) {
        return;
    }
    if (Entry &entry = m_entries[key]; entry.isWaiting) {
        // A new one is already on its way.
        entry.number = 0;
        return;
    }
    m_entries.remove(key);
    Q_EMIT gone(key);
}
} // namespace Orla
