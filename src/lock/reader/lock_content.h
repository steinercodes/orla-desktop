#pragma once

#include <QDBusConnection>
#include <QHash>
#include <QImage>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// What the session tells the lock screen, read by the program that guards the password. The shell only has the rights
// of the account, so nothing of it is believed: what is too long, too big or of another kind stays out, and the lock
// screen goes on without it. Nothing about the password ever goes to the shell, only that an answer was refused, which
// has a sound.
class LockContent : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Each one with "id", "title", "body" and "moment", and "own", an icon of Orla, or "picture", for the image
    // provider.
    Q_PROPERTY(QVariantList notices READ notices NOTIFY changed)
    Q_PROPERTY(int unread READ unread NOTIFY changed)
    // "title" and "when", or empty.
    Q_PROPERTY(QVariantMap next READ next NOTIFY changed)
    // "title", "by", "playing", "next" and "previous", or empty.
    Q_PROPERTY(QVariantMap media READ media NOTIFY changed)
    // "symbol" or "text", and "name".
    Q_PROPERTY(QVariantList indicators READ indicators NOTIFY changed)
    // "suspend", "restart" and "turnOff": those that this computer can do.
    Q_PROPERTY(QStringList actions READ actions NOTIFY changed)
    Q_PROPERTY(bool hasWindows READ hasWindows NOTIFY changed)
    // Why the computer did not do what the person asked: "title", "text" and "number", which is another one each time,
    // or empty.
    Q_PROPERTY(QVariantMap trouble READ trouble NOTIFY changed)

public:
    static constexpr qsizetype longestAnswer = 512LL * 1024; // Characters.
    static constexpr qsizetype longestText = 200;
    static constexpr qsizetype longestPicture = 64LL * 1024; // Bytes.
    static constexpr int biggestPicture = 256;               // Pixels.
    static constexpr qsizetype mostNotices = 4;
    static constexpr qsizetype mostIndicators = 4;
    static constexpr int patience = 3'000; // Milliseconds.

    explicit LockContent(const QDBusConnection &bus, QObject *parent = nullptr);
    static LockContent *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] QVariantList notices() const
    {
        return m_notices;
    }
    [[nodiscard]] int unread() const
    {
        return m_unread;
    }
    [[nodiscard]] QVariantMap next() const
    {
        return m_next;
    }
    [[nodiscard]] QVariantMap media() const
    {
        return m_media;
    }
    [[nodiscard]] QVariantList indicators() const
    {
        return m_indicators;
    }
    [[nodiscard]] QStringList actions() const
    {
        return m_actions;
    }
    [[nodiscard]] bool hasWindows() const
    {
        return m_hasWindows;
    }
    [[nodiscard]] QVariantMap trouble() const
    {
        return m_trouble;
    }
    [[nodiscard]] QImage picture(const QString &id) const
    {
        return m_pictures.value(id);
    }

    // One of "actions", or "media:toggle", "media:next" and "media:previous", or "notice:ID" for a notice to open when
    // the session does. "notice:" gives up on it. Or "refused", after a wrong password.
    Q_INVOKABLE void act(const QString &action);

    // Takes what the shell answered. Anything else leaves nothing.
    void read(const QString &answer);

Q_SIGNALS:
    void changed();

private Q_SLOTS:
    void ask();

private:
    QDBusConnection m_bus;
    QVariantList m_notices;
    int m_unread = 0;
    QVariantMap m_next;
    QVariantMap m_media;
    QVariantList m_indicators;
    QStringList m_actions;
    bool m_hasWindows = false;
    QVariantMap m_trouble;
    QHash<QString, QImage> m_pictures;
    int m_question = 0;
};
} // namespace Orla
