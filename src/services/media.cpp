#include "media.h"

#include "pending_call.h"

#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QQmlEngine>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto prefix = "org.mpris.MediaPlayer2."_L1;
constexpr auto path = "/org/mpris/MediaPlayer2"_L1;
constexpr auto applicationInterface = "org.mpris.MediaPlayer2"_L1;
constexpr auto playerInterface = "org.mpris.MediaPlayer2.Player"_L1;
constexpr auto propertiesInterface = "org.freedesktop.DBus.Properties"_L1;
constexpr int patience = 3000; // Milliseconds.
constexpr qsizetype longestText = 300;

// Any program can write here what it wants.
QString line(const QVariant &value)
{
    return value.toString().simplified().left(longestText);
}
} // namespace

Media::Media(const QDBusConnection &bus, QObject *parent)
    : QObject(parent), m_bus(bus), m_watcher(new QDBusServiceWatcher(QString(applicationInterface) + u'*', bus,
                                                                     QDBusServiceWatcher::WatchForOwnerChange, this))
{
    connect(m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &service, const QString &, const QString &owner) {
                remove(service);
                if (!owner.isEmpty()) {
                    add(service, owner);
                }
            });
    m_bus.connect(QString(), path, propertiesInterface, u"PropertiesChanged"_s, this,
                  SLOT(propertiesChanged(QString, QVariantMap, QStringList)));
    if (!m_bus.isConnected()) {
        return;
    }
    whenAnswered(m_bus.interface()->asyncCall(u"ListNames"_s), this, [this](const QDBusPendingCall &answer) {
        const QStringList all = QDBusPendingReply<QStringList>(answer).value();
        for (const QString &service : all) {
            if (!service.startsWith(prefix) || m_players.contains(service)) {
                continue;
            }
            whenAnswered(m_bus.interface()->asyncCall(u"GetNameOwner"_s, service), this,
                         [this, service](const QDBusPendingCall &found) {
                             if (const QDBusPendingReply<QString> name = found; !name.isError()) {
                                 add(service, name.value());
                             }
                         });
        }
    });
}

Media *Media::create(QQmlEngine *engine, QJSEngine *)
{
    return new Media(QDBusConnection::sessionBus(), engine);
}

void Media::add(const QString &service, const QString &owner)
{
    // It repeats what the others have.
    if (!service.startsWith(prefix) || service == prefix + "playerctld"_L1) {
        return;
    }
    m_players[service].owner = owner;
    ask(service, applicationInterface);
    ask(service, playerInterface);
}

void Media::remove(const QString &service)
{
    if (m_players.erase(service) > 0) {
        Q_EMIT changed();
    }
}

void Media::ask(const QString &service, const QString &interface)
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, propertiesInterface, u"GetAll"_s);
    message << interface;
    message.setAutoStartService(false);
    whenAnswered(m_bus.asyncCall(message, patience), this, [this, service, interface](const QDBusPendingCall &answer) {
        if (const QDBusPendingReply<QVariantMap> reply = answer; !reply.isError() && m_players.contains(service)) {
            take(service, interface, reply.value());
        }
    });
}

void Media::propertiesChanged(const QString &interface, const QVariantMap &properties, const QStringList &invalidated)
{
    const QString sender = message().service();
    const auto known =
        std::ranges::find_if(m_players, [&sender](const auto &one) { return one.second.owner == sender; });
    if (known == m_players.end() || (interface != applicationInterface && interface != playerInterface)) {
        return;
    }
    if (!invalidated.isEmpty()) {
        ask(known->first, interface);
    }
    take(known->first, interface, properties);
}

void Media::take(const QString &service, const QString &interface, const QVariantMap &properties)
{
    Player &player = m_players[service];
    if (interface == applicationInterface) {
        player.application.insert(properties);
    } else {
        const QString before = player.player.value(u"PlaybackStatus"_s).toString();
        player.player.insert(properties);
        if (player.player.value(u"PlaybackStatus"_s).toString() != before) {
            player.turn = ++m_turn;
        }
        if (const auto described = properties.constFind(u"Metadata"_s); described != properties.cend()) {
            const QVariantMap track = qdbus_cast<QVariantMap>(*described);
            player.title = line(track.value(u"xesam:title"_s));
            player.by = line(track.value(u"xesam:artist"_s).toStringList().join(u", "_s));
        }
    }
    Q_EMIT changed();
}

const std::pair<const QString, Media::Player> *Media::current() const
{
    const std::pair<const QString, Player> *best = nullptr;
    const auto rank = [](const Player &player) {
        return std::pair(player.player.value(u"PlaybackStatus"_s) == "Playing"_L1, player.turn);
    };
    for (const auto &one : m_players) {
        const QString status = one.second.player.value(u"PlaybackStatus"_s).toString();
        const bool shows = !one.second.title.isEmpty() && (status == "Playing"_L1 || status == "Paused"_L1);
        if (shows && (!best || rank(one.second) > rank(best->second))) {
            best = &one;
        }
    }
    return best;
}

bool Media::isPlaying() const
{
    const auto *one = current();
    return one && one->second.player.value(u"PlaybackStatus"_s) == "Playing"_L1;
}

QString Media::title() const
{
    const auto *one = current();
    return one ? one->second.title : QString();
}

QString Media::by() const
{
    const auto *one = current();
    if (!one) {
        return {};
    }
    return one->second.by.isEmpty() ? line(one->second.application.value(u"Identity"_s)) : one->second.by;
}

QString Media::application() const
{
    const auto *one = current();
    const QString name = one ? line(one->second.application.value(u"DesktopEntry"_s)) : QString();
    return name.isEmpty() ? name : name + ".desktop"_L1;
}

bool Media::can(const QString &property) const
{
    const auto *one = current();
    return one && one->second.player.value(property).toBool();
}

bool Media::canPlay() const
{
    return can(isPlaying() ? u"CanPause"_s : u"CanPlay"_s);
}

bool Media::canGoNext() const
{
    return can(u"CanGoNext"_s);
}

bool Media::canGoPrevious() const
{
    return can(u"CanGoPrevious"_s);
}

bool Media::canRaise() const
{
    const auto *one = current();
    return one && one->second.application.value(u"CanRaise"_s).toBool();
}

void Media::call(const QString &service, const QString &interface, const QString &method)
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, interface, method);
    message.setAutoStartService(false);
    m_bus.call(message, QDBus::NoBlock);
}

void Media::call(const QString &interface, const QString &method)
{
    if (const auto *one = current()) {
        call(one->first, interface, method);
    }
}

void Media::callPlaying(const QString &method)
{
    for (const auto &[service, player] : m_players) {
        if (player.player.value(u"PlaybackStatus"_s) == "Playing"_L1) {
            call(service, playerInterface, method);
        }
    }
}

void Media::toggle()
{
    if (current()) {
        call(playerInterface, u"PlayPause"_s);
        return;
    }
    // A player that is open, and where nothing played yet.
    const std::pair<const QString, Player> *last = nullptr;
    for (const auto &one : m_players) {
        if (one.second.player.value(u"CanPlay"_s).toBool() && (!last || one.second.turn > last->second.turn)) {
            last = &one;
        }
    }
    if (last) {
        call(last->first, playerInterface, u"PlayPause"_s);
    }
}

void Media::pause()
{
    callPlaying(u"Pause"_s);
}

void Media::stop()
{
    callPlaying(u"Stop"_s);
}

void Media::next()
{
    call(playerInterface, u"Next"_s);
}

void Media::previous()
{
    call(playerInterface, u"Previous"_s);
}

void Media::raise()
{
    call(applicationInterface, u"Raise"_s);
}
} // namespace Orla
