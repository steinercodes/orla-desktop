#include "mpris.h"

#include <QCoreApplication>
#include <QDBusMessage>
#include <QMetaProperty>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto path = "/org/mpris/MediaPlayer2"_L1;
constexpr auto playerInterface = "org.mpris.MediaPlayer2.Player"_L1;
constexpr qlonglong inMillisecond = 1000; // MPRIS counts in microseconds.
} // namespace

QString MprisApplication::identity()
{
    return QCoreApplication::translate("Orla::MprisApplication", "Media");
}

QString MprisApplication::desktopEntry()
{
    return u"org.orla.Player"_s;
}

QStringList MprisApplication::schemes()
{
    return {u"file"_s};
}

QStringList MprisApplication::types()
{
    return trackTypes();
}

void MprisApplication::Raise()
{
    m_actions.raise();
}

void MprisApplication::Quit()
{
    m_actions.quit();
}

MprisPlayer::MprisPlayer(Player &player, const WindowActions &actions, const QDBusConnection &bus, QObject *parent)
    : QDBusAbstractAdaptor(parent), m_player(player), m_actions(actions), m_bus(bus)
{
    connect(&player, &Player::trackChanged, this, [this] {
        if (const QUrl now = m_player.track().url; now != m_file) {
            m_file = now;
            ++m_number;
        }
        tell();
    });
    connect(&player, &Player::stateChanged, this, &MprisPlayer::tell);
    connect(&player, &Player::orderChanged, this, &MprisPlayer::tell);
    connect(&player, &Player::lengthChanged, this, &MprisPlayer::tell);
    connect(&player, &Player::volumeChanged, this, &MprisPlayer::tell);
    connect(&player, &Player::sought, this, [this] { Q_EMIT Seeked(position()); });
    tell();
}

QString MprisPlayer::status() const
{
    if (!hasTrack() || m_player.isStopped()) {
        return u"Stopped"_s;
    }
    return m_player.isPlaying() ? u"Playing"_s : u"Paused"_s;
}

QString MprisPlayer::loop() const
{
    return m_player.repeats() ? u"Track"_s : u"None"_s;
}

void MprisPlayer::setLoop(const QString &loop)
{
    // All of the list again is not something that the player has.
    m_player.setRepeats(loop == "Track"_L1);
}

QDBusObjectPath MprisPlayer::trackPath() const
{
    return QDBusObjectPath(hasTrack() ? u"/org/orla/Player/track/%1"_s.arg(m_number)
                                      : u"/org/mpris/MediaPlayer2/TrackList/NoTrack"_s);
}

QVariantMap MprisPlayer::metadata() const
{
    QVariantMap result{{u"mpris:trackid"_s, QVariant::fromValue(trackPath())}};
    if (!hasTrack()) {
        return result;
    }
    const Track &track = m_player.track();
    result.insert(u"xesam:title"_s, track.title);
    if (!track.by.isEmpty()) {
        result.insert(u"xesam:artist"_s, QStringList{track.by});
    }
    if (m_player.length() > 0) {
        result.insert(u"mpris:length"_s, m_player.length() * inMillisecond);
    }
    return result;
}

qlonglong MprisPlayer::position() const
{
    return m_player.position() * inMillisecond;
}

void MprisPlayer::Next()
{
    m_player.next();
}

void MprisPlayer::Previous()
{
    m_player.previous();
}

void MprisPlayer::Pause()
{
    m_player.pause();
}

void MprisPlayer::PlayPause()
{
    m_player.toggle();
}

void MprisPlayer::Stop()
{
    m_player.stop();
}

void MprisPlayer::Play()
{
    m_player.play();
}

void MprisPlayer::Seek(qlonglong offset)
{
    const qlonglong wanted = m_player.position() + offset / inMillisecond;
    // The specification has it so.
    if (m_player.length() > 0 && wanted > m_player.length()) {
        m_player.next();
    } else {
        m_player.seek(wanted);
    }
}

void MprisPlayer::SetPosition(const QDBusObjectPath &track, qlonglong position)
{
    // It may be for another one, which played when somebody asked.
    if (hasTrack() && track == trackPath() && position >= 0 && position <= m_player.length() * inMillisecond) {
        m_player.seek(position / inMillisecond);
    }
}

void MprisPlayer::OpenUri(const QString &address)
{
    if (QUrl(address).isLocalFile()) {
        m_actions.open(address);
    }
}

void MprisPlayer::tell()
{
    const QMetaObject *about = &staticMetaObject;
    QVariantMap others;
    for (int i = about->propertyOffset(); i < about->propertyCount(); ++i) {
        const QMetaProperty property = about->property(i);
        const QString name = QString::fromLatin1(property.name());
        // Nobody is told of each moment that goes by.
        if (property.isConstant() || name == "Position"_L1) {
            continue;
        }
        if (const QVariant value = property.read(this); m_told.value(name) != value) {
            others.insert(name, value);
        }
    }
    if (others.isEmpty()) {
        return;
    }
    m_told.insert(others);
    QDBusMessage message =
        QDBusMessage::createSignal(path, u"org.freedesktop.DBus.Properties"_s, u"PropertiesChanged"_s);
    message << QString(playerInterface) << others << QStringList();
    m_bus.send(message);
}

void offerPlayer(Player &player, const WindowActions &actions, const QDBusConnection &bus, QObject *parent)
{
    auto *object = new QObject(parent);
    new MprisApplication(actions, object);
    new MprisPlayer(player, actions, bus, object);
    QDBusConnection connection = bus;
    connection.registerObject(path, object, QDBusConnection::ExportAdaptors);
    connection.registerService(u"org.mpris.MediaPlayer2.org.orla.Player"_s);
}
} // namespace Orla
