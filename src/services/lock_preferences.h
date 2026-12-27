#pragma once

#include "stored_values.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// How the lock screen looks, what it tells to whoever is there, and when it comes by itself.
struct LockValues {
    QString clock = QStringLiteral("center"); // Or "stacked", "corner" or "hands".
    QString wallpaper{};                      // Empty for the one of the desktop.
    int blur = 0;                             // 0 to 30 pixels.
    QString notices = QStringLiteral("app");  // Only who sent them, or "all" or "none".
    bool agenda = false;
    bool media = false;
    int minutes = 15; // Without anybody, or 0 for never.

    bool operator==(const LockValues &) const = default;

    [[nodiscard]] static LockValues read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
};

class LockPreferences : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString clock READ clock WRITE setClock NOTIFY changed)
    Q_PROPERTY(QString wallpaper READ wallpaper WRITE setWallpaper NOTIFY changed)
    Q_PROPERTY(int blur READ blur WRITE setBlur NOTIFY changed)
    Q_PROPERTY(QString notices READ notices WRITE setNotices NOTIFY changed)
    Q_PROPERTY(bool agenda READ showsAgenda WRITE setAgenda NOTIFY changed)
    Q_PROPERTY(bool media READ showsMedia WRITE setMedia NOTIFY changed)
    Q_PROPERTY(int minutes READ minutes WRITE setMinutes NOTIFY changed)

public:
    explicit LockPreferences(const KSharedConfig::Ptr &config, QObject *parent = nullptr);
    static LockPreferences *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] QString clock() const
    {
        return m_stored.values().clock;
    }
    void setClock(const QString &clock);
    [[nodiscard]] QString wallpaper() const
    {
        return m_stored.values().wallpaper;
    }
    void setWallpaper(const QString &wallpaper);
    [[nodiscard]] int blur() const
    {
        return m_stored.values().blur;
    }
    void setBlur(int pixels);
    [[nodiscard]] QString notices() const
    {
        return m_stored.values().notices;
    }
    void setNotices(const QString &notices);
    [[nodiscard]] bool showsAgenda() const
    {
        return m_stored.values().agenda;
    }
    void setAgenda(bool shows);
    [[nodiscard]] bool showsMedia() const
    {
        return m_stored.values().media;
    }
    void setMedia(bool shows);
    [[nodiscard]] int minutes() const
    {
        return m_stored.values().minutes;
    }
    void setMinutes(int minutes);

Q_SIGNALS:
    void changed();

private:
    template <typename Value>
    void store(Value LockValues::*member, const Value &value);

    StoredValues<LockValues> m_stored;
    KConfigWatcher::Ptr m_watcher;
};
} // namespace Orla
