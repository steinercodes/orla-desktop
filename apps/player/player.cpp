#include "player.h"

#include "decoder.h"

#include <QAudioBuffer>
#include <QAudioBufferOutput>
#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioOutput>
#include <QMediaDevices>
#include <QMediaPlayer>
#include <QQmlEngine>
#include <QtConcurrentRun>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace Orla
{
namespace
{
constexpr auto slow = 300ms;
constexpr auto patience = 15min;
// A pause that takes longer than this gives the sound back: until then Qt sends silence, and the card stays awake.
constexpr auto silence = 5s;
// Whoever plays something that is this near of its end wants to hear it again.
constexpr qint64 nearTheEnd = 300;

QAudioFormat formatForWaves()
{
    QAudioFormat format;
    format.setSampleRate(Spectrum::rate);
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Float);
    return format;
}
} // namespace

// All that needs the library behind Qt.
struct Player::Engine {
    QMediaPlayer media{};
    QAudioOutput output{};
    QAudioBufferOutput listener{formatForWaves()};
    QMediaDevices devices{};
};

Player::Player(Library &library, QObject *parent) : QObject(parent), m_library(library)
{
    prepareDecoder();
    m_slow.setSingleShot(true);
    m_slow.setInterval(slow);
    connect(&m_slow, &QTimer::timeout, this, [this] { setLoading(true); });
    m_patience.setSingleShot(true);
    m_patience.setInterval(patience);
    connect(&m_patience, &QTimer::timeout, this, &Player::busyChanged);
    m_silence.setSingleShot(true);
    m_silence.setInterval(silence);
    connect(&m_silence, &QTimer::timeout, this, [this] { openSound(false); });
    connect(&m_library, &Library::changed, this, &Player::orderChanged);
    connect(&m_library, &Library::trackChanged, this, [this](const QUrl &file) {
        if (file == m_track.url) {
            m_track = m_library.find(file);
            Q_EMIT trackChanged();
            Q_EMIT lengthChanged();
        }
    });
}

Player::~Player()
{
    // It tells what happens to it while it goes away.
    if (m_engine) {
        m_engine->media.disconnect(this);
    }
}

Player *Player::create(QQmlEngine *engine, QJSEngine *)
{
    return new Player(*engine->singletonInstance<Library *>("Orla.PlayerApp", "Library"), engine);
}

bool Player::isFilm() const
{
    return m_isOpen ? m_engine->media.hasVideo() : m_track.video;
}

qint64 Player::position() const
{
    return m_isOpen ? m_engine->media.position() : m_wanted;
}

qint64 Player::length() const
{
    const qint64 known = m_isOpen ? m_engine->media.duration() : 0;
    return known > 0 ? known : m_track.length;
}

QList<QUrl> Player::queue() const
{
    return m_chosen.isEmpty() ? m_library.all() : m_chosen;
}

bool Player::canStep() const
{
    return (m_chosen.isEmpty() ? m_library.count() : m_chosen.size()) > 1;
}

void Player::setShuffled(bool shuffled)
{
    if (shuffled != isShuffled()) {
        m_order.setShuffled(shuffled);
        Q_EMIT orderChanged();
    }
}

void Player::setRepeats(bool repeats)
{
    if (repeats != m_repeats) {
        m_repeats = repeats;
        Q_EMIT orderChanged();
    }
}

void Player::setScreen(QVideoSink *screen)
{
    if (screen == m_screen) {
        return;
    }
    if (m_screen) {
        m_screen->disconnect(this);
    }
    m_screen = screen;
    if (screen) {
        connect(screen, &QObject::destroyed, this, [this] { setScreen(nullptr); });
    }
    if (m_engine) {
        m_engine->media.setVideoSink(screen);
    }
    Q_EMIT screenChanged();
}

void Player::setVolume(double volume)
{
    if (std::isnan(volume)) {
        return; // Another program may send anything.
    }
    const double wanted = std::clamp(volume, 0., 1.);
    if (qFuzzyCompare(1 + wanted, 1 + m_volume)) {
        return;
    }
    m_volume = wanted;
    if (m_engine) {
        m_engine->output.setVolume(static_cast<float>(wanted));
    }
    Q_EMIT volumeChanged();
}

void Player::prepare()
{
    if (m_engine) {
        return;
    }
    m_engine = std::make_unique<Engine>();
    silenceDecoder();
    QMediaPlayer &media = m_engine->media;
    m_engine->output.setVolume(static_cast<float>(m_volume));
    openSound(m_isPlaying);
    media.setVideoSink(m_screen);
    connect(&m_engine->devices, &QMediaDevices::audioOutputsChanged, this,
            [this] { m_engine->output.setDevice(QMediaDevices::defaultAudioOutput()); });
    connect(&m_engine->listener, &QAudioBufferOutput::audioBufferReceived, this, [this](const QAudioBuffer &sound) {
        m_spectrum.hear({sound.constData<float>(), static_cast<std::size_t>(sound.sampleCount())});
    });
    connect(&media, &QMediaPlayer::mediaStatusChanged, this, &Player::follow);
    connect(&media, &QMediaPlayer::errorOccurred, this, [this] { giveUp(); });
    connect(&media, &QMediaPlayer::positionChanged, this, [this] {
        if (m_isOpen) {
            Q_EMIT positionChanged();
        }
    });
    connect(&media, &QMediaPlayer::durationChanged, this, &Player::lengthChanged);
    connect(&media, &QMediaPlayer::hasVideoChanged, this, &Player::stateChanged);
}

void Player::show(const QUrl &file, bool plays)
{
    close();
    m_isStopped = false;
    m_track = m_library.find(file);
    m_order.play(file);
    setPlaying(plays);
    Q_EMIT trackChanged();
    Q_EMIT stateChanged();
    Q_EMIT lengthChanged();
    Q_EMIT positionChanged();
    // Of a video, its first picture is shown.
    if (plays || m_track.video) {
        begin();
    }
}

// What was there before does not count anymore, also when it is still being opened.
void Player::close()
{
    ++m_turn;
    m_isOpen = false;
    m_isOpening = false;
    m_wanted = 0;
    m_slow.stop();
    setLoading(false);
    m_spectrum.silence();
    if (m_engine) {
        m_engine->media.setSource({});
    }
}

void Player::begin()
{
    if (m_isOpening) {
        return;
    }
    prepare();
    m_isOpening = true;
    m_slow.start();
    QtConcurrent::run(isTrack, m_track.url.toLocalFile()).then(this, [this, turn = m_turn](bool isGood) {
        if (turn != m_turn) {
            return;
        }
        if (isGood) {
            m_engine->media.setSource(m_track.url);
        } else {
            giveUp();
        }
    });
}

void Player::follow()
{
    QMediaPlayer &media = m_engine->media;
    const QMediaPlayer::MediaStatus status = media.mediaStatus();
    if (status == QMediaPlayer::LoadedMedia && m_isOpening) {
        m_isOpening = false;
        m_isOpen = true;
        m_failures = 0;
        m_slow.stop();
        setLoading(false);
        if (m_wanted > 0) {
            media.setPosition(m_wanted);
        }
        if (m_track.length == 0 && media.duration() > 0) {
            m_library.learnLength(m_track.url, media.duration());
        }
        if (m_isPlaying) {
            media.play();
        } else if (media.hasVideo()) {
            media.pause();
        }
        Q_EMIT stateChanged();
        Q_EMIT lengthChanged();
        Q_EMIT positionChanged();
    } else if (status == QMediaPlayer::EndOfMedia && m_isOpen) {
        end();
    }
}

void Player::end()
{
    if (m_repeats) {
        m_engine->media.setPosition(0);
        m_engine->media.play();
        Q_EMIT sought();
        return;
    }
    if (const QUrl next = m_order.next(queue(), false); !next.isEmpty()) {
        m_isFollowing = true;
        show(next, true);
        return;
    }
    // It waits at its beginning.
    show(m_track.url, false);
}

void Player::giveUp()
{
    const Track track = m_track;
    close();
    ++m_failures;
    const QList<QUrl> all = queue();
    // One that cannot be played does not end the music, except when none of them can.
    const QUrl next = m_isFollowing && m_failures < all.size() ? m_order.next(all, false) : QUrl();
    if (next.isEmpty()) {
        setPlaying(false);
        Q_EMIT stateChanged();
        Q_EMIT positionChanged();
    } else {
        show(next, true);
    }
    Q_EMIT failed(track);
}

void Player::setPlaying(bool playing)
{
    if (playing == m_isPlaying) {
        return;
    }
    m_isPlaying = playing;
    if (playing) {
        m_isStopped = false;
        m_patience.stop();
        m_silence.stop();
        openSound(true);
    } else {
        m_patience.start();
        m_silence.start();
    }
    Q_EMIT stateChanged();
    Q_EMIT busyChanged();
}

void Player::openSound(bool open)
{
    if (m_engine) {
        m_engine->media.setAudioOutput(open ? &m_engine->output : nullptr);
        m_engine->media.setAudioBufferOutput(open ? &m_engine->listener : nullptr);
    }
}

void Player::setLoading(bool loading)
{
    if (loading != m_isLoading) {
        m_isLoading = loading;
        Q_EMIT stateChanged();
    }
}

void Player::load(const QUrl &file, bool plays)
{
    m_isFollowing = false;
    m_failures = 0;
    m_chosen.clear();
    show(file, plays);
    Q_EMIT orderChanged();
}

int Player::open(const QList<QUrl> &files)
{
    const QList<QUrl> good = Library::among(files);
    if (!good.isEmpty()) {
        m_library.welcome(good);
        load(good.constFirst(), true);
        if (good.size() > 1) {
            m_chosen = good;
            m_order.clear();
            m_order.play(good.constFirst());
            Q_EMIT orderChanged();
        }
    }
    return static_cast<int>(files.size() - good.size());
}

void Player::play()
{
    if (m_isPlaying) {
        return;
    }
    if (m_track.url.isEmpty()) {
        if (m_library.count() > 0) {
            load(m_library.track(0).url, true);
        }
        return;
    }
    m_isFollowing = false;
    setPlaying(true);
    if (!m_isOpen) {
        begin();
        return;
    }
    if (length() > 0 && position() >= length() - nearTheEnd) {
        seek(0);
    }
    m_engine->media.play();
}

void Player::pause()
{
    if (!m_isPlaying) {
        return;
    }
    setPlaying(false);
    if (m_isOpen) {
        m_engine->media.pause();
    }
}

void Player::toggle()
{
    if (m_isPlaying) {
        pause();
    } else {
        play();
    }
}

void Player::stop()
{
    pause();
    seek(0);
    if (!std::exchange(m_isStopped, true)) {
        Q_EMIT stateChanged();
    }
}

void Player::seek(qint64 position)
{
    if (m_track.url.isEmpty()) {
        return;
    }
    const qint64 wanted = std::clamp(position, qint64{0}, std::max(qint64{0}, length()));
    if (m_isOpen) {
        m_engine->media.setPosition(wanted);
    } else {
        m_wanted = wanted;
        Q_EMIT positionChanged();
    }
    Q_EMIT sought();
}

void Player::next()
{
    if (const QUrl file = m_order.next(queue(), true); !file.isEmpty()) {
        m_isFollowing = false;
        m_failures = 0;
        show(file, true);
    }
}

void Player::previous()
{
    const QUrl file = position() > startAgainAfter ? QUrl() : m_order.previous(queue());
    if (file.isEmpty()) {
        seek(0);
        return;
    }
    m_isFollowing = false;
    m_failures = 0;
    show(file, m_isPlaying);
}

void Player::windowClosed()
{
    if (isFilm()) {
        pause();
    }
    if (!m_isPlaying) {
        m_patience.stop();
        Q_EMIT busyChanged();
    }
}
} // namespace Orla
