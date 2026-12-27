#pragma once

#include <QDBusConnection>
#include <QHash>
#include <QObject>
#include <QStringList>
#include <QVariantMap>

#include <optional>

namespace Orla
{
// What goes to the notices of the session, as its standard has it.
struct NoticeMessage {
    QString name{}; // Of who tells it.
    QString icon{};
    QString title{};
    QString body{};
    QStringList actions{};
    QVariantMap hints{};
};

// Speaks with the notices of the session for somebody else, who only knows a notice by a key of its own.
class NoticeMessenger : public QObject
{
    Q_OBJECT

public:
    static constexpr qsizetype most = 200;

    explicit NoticeMessenger(const QDBusConnection &bus, QObject *parent = nullptr);

    // A new one with the same key takes the place of the one before.
    void send(const QString &key, const NoticeMessage &message);
    void withdraw(const QString &key);

Q_SIGNALS:
    void chosen(const QString &key, const QString &action, const QString &activationToken);
    // It is over, whoever ended it.
    void gone(const QString &key);

private Q_SLOTS:
    void actionInvoked(uint number, const QString &action);
    void tokenArrived(uint number, const QString &token);
    void closed(uint number);

private:
    struct Entry {
        uint number = 0;
        bool isWaiting = false; // For its number.
        bool isWithdrawn = false;
        std::optional<NoticeMessage> next{};
    };

    void dispatch(const QString &key, const NoticeMessage &message);
    void close(uint number);
    void answered(const QString &key, uint number);
    [[nodiscard]] QString keyOf(uint number) const;

    QDBusConnection m_bus;
    QHash<QString, Entry> m_entries;
    QHash<uint, QString> m_tokens;
};
} // namespace Orla
