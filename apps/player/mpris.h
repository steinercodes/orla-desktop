#pragma once

#include "player.h"

#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDBusObjectPath>
#include <QVariantMap>

#include <functional>

namespace Orla
{
// What the player does with its window, which is not its own matter.
struct WindowActions {
    std::function<void()> raise;
    std::function<void(const QString &address)> open;
    std::function<void()> quit;
};

// The two interfaces of MPRIS, through which the quick panel, the lock screen, the keys and other programs see what
// plays. Every program of the session can read it: nobody is told where the file is.
class MprisApplication : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2")
    Q_PROPERTY(bool CanQuit READ yes CONSTANT)
    Q_PROPERTY(bool CanRaise READ yes CONSTANT)
    Q_PROPERTY(bool HasTrackList READ no CONSTANT)
    Q_PROPERTY(QString Identity READ identity CONSTANT)
    Q_PROPERTY(QString DesktopEntry READ desktopEntry CONSTANT)
    Q_PROPERTY(QStringList SupportedUriSchemes READ schemes CONSTANT)
    Q_PROPERTY(QStringList SupportedMimeTypes READ types CONSTANT)

public:
    MprisApplication(const WindowActions &actions, QObject *parent) : QDBusAbstractAdaptor(parent), m_actions(actions)
    {
    }

    [[nodiscard]] static bool yes()
    {
        return true;
    }
    [[nodiscard]] static bool no()
    {
        return false;
    }
    [[nodiscard]] static QString identity();
    [[nodiscard]] static QString desktopEntry();
    [[nodiscard]] static QStringList schemes();
    [[nodiscard]] static QStringList types();

public Q_SLOTS: // NOLINT(readability-redundant-access-specifiers)
    void Raise();
    void Quit();

private:
    WindowActions m_actions;
};

class MprisPlayer : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus READ status)
    Q_PROPERTY(QString LoopStatus READ loop WRITE setLoop)
    Q_PROPERTY(double Rate READ rate WRITE setRate)
    Q_PROPERTY(double MinimumRate READ rate CONSTANT)
    Q_PROPERTY(double MaximumRate READ rate CONSTANT)
    Q_PROPERTY(bool Shuffle READ isShuffled WRITE setShuffled)
    Q_PROPERTY(QVariantMap Metadata READ metadata)
    Q_PROPERTY(double Volume READ volume WRITE setVolume)
    Q_PROPERTY(qlonglong Position READ position)
    Q_PROPERTY(bool CanGoNext READ canStep)
    Q_PROPERTY(bool CanGoPrevious READ canStep)
    Q_PROPERTY(bool CanPlay READ hasTrack)
    Q_PROPERTY(bool CanPause READ hasTrack)
    Q_PROPERTY(bool CanSeek READ hasTrack)
    Q_PROPERTY(bool CanControl READ canControl CONSTANT)

public:
    MprisPlayer(Player &player, const WindowActions &actions, const QDBusConnection &bus, QObject *parent);

    [[nodiscard]] QString status() const;
    [[nodiscard]] QString loop() const;
    void setLoop(const QString &loop);
    [[nodiscard]] static double rate()
    {
        return 1;
    }
    // Only this one is there.
    static void setRate(double /*rate*/) {}
    [[nodiscard]] bool isShuffled() const
    {
        return m_player.isShuffled();
    }
    void setShuffled(bool shuffled)
    {
        m_player.setShuffled(shuffled);
    }
    [[nodiscard]] QVariantMap metadata() const;
    [[nodiscard]] double volume() const
    {
        return m_player.volume();
    }
    void setVolume(double volume)
    {
        m_player.setVolume(volume);
    }
    [[nodiscard]] qlonglong position() const;
    [[nodiscard]] bool canStep() const
    {
        return m_player.canStep();
    }
    [[nodiscard]] bool hasTrack() const
    {
        return !m_player.track().url.isEmpty();
    }
    [[nodiscard]] static bool canControl()
    {
        return true;
    }

public Q_SLOTS: // NOLINT(readability-redundant-access-specifiers)
    void Next();
    void Previous();
    void Pause();
    void PlayPause();
    void Stop();
    void Play();
    void Seek(qlonglong offset);
    void SetPosition(const QDBusObjectPath &track, qlonglong position);
    void OpenUri(const QString &address);

Q_SIGNALS:
    void Seeked(qlonglong position);

private:
    [[nodiscard]] QDBusObjectPath trackPath() const;
    // Only what is another thing since the last time.
    void tell();

    Player &m_player;
    WindowActions m_actions;
    QDBusConnection m_bus;
    QVariantMap m_told;
    QUrl m_file;
    int m_number = 0; // Of the track, which has another one each time that it is shown.
};

// Puts the player in the bus, until "parent" goes away.
void offerPlayer(Player &player, const WindowActions &actions, const QDBusConnection &bus, QObject *parent);
} // namespace Orla
