#include "library.h"
#include "mpris.h"
#include "own_home.h"
#include "player.h"

#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QGuiApplication>
#include <QSignalSpy>
#include <QTcpServer>
#include <QVideoFrame>
#include <QVideoSink>

#include <limits>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
QString samples()
{
    return QStringLiteral(ORLA_MEDIA_SAMPLES);
}
constexpr auto mprisPath = "/org/mpris/MediaPlayer2"_L1;
constexpr auto mprisPlayer = "org.mpris.MediaPlayer2.Player"_L1;

QString sampleOf(const QString &type)
{
    const QDir folder(samples() + u"/types/"_s + type);
    return folder.filePath(folder.entryList(QDir::Files).value(0));
}

QVariantMap mapOf(const QVariant &value)
{
    QVariantMap result;
    qvariant_cast<QDBusArgument>(value) >> result;
    return result;
}
} // namespace

// Who follows a player through the bus, as the panel does.
class Follower : public QObject
{
    Q_OBJECT

public:
    QVariantMap known;
    QList<qlonglong> jumps;
    int times = 0;

public Q_SLOTS:
    void change(const QString &interface, const QVariantMap &others, const QStringList & /*lost*/)
    {
        if (interface == mprisPlayer) {
            ++times;
            known.insert(others);
        }
    }
    void jump(qlonglong position)
    {
        jumps.append(position);
    }
};

// Spec 0034: files that really play, one after the other, with no sound card, and what other programs see of them.
class MediaPlayerTest : public QObject
{
    Q_OBJECT

public:
    explicit MediaPlayerTest(const OwnHome &home) : m_home(home) {}

private Q_SLOTS:
    void init()
    {
        for (const QString &folder : {u"home/Música"_s, u"home/Vídeos"_s, u"home/Downloads"_s}) {
            QVERIFY(QDir(m_home.path(folder)).removeRecursively());
            QVERIFY(QDir().mkpath(m_home.path(folder)));
        }
    }
    void cleanup()
    {
        m_player.reset();
        m_library.reset();
    }

    // All that the desktop entry offers, to its end.
    void everyTypePlays_data()
    {
        QTest::addColumn<QString>("type");
        for (const QString &type : trackTypes()) {
            QTest::newRow(qPrintable(type)) << type;
        }
    }
    void everyTypePlays()
    {
        QFETCH(const QString, type);

        const QString path = m_home.path(u"home/Downloads/"_s + QFileInfo(sampleOf(type)).fileName());
        QVERIFY(QFile::copy(sampleOf(type), path));
        start();
        QVideoSink screen;
        int pictures = 0;
        // One that is on its way when this function ends has nobody to go to.
        connect(&screen, &QVideoSink::videoFrameChanged, &screen,
                [&pictures](const QVideoFrame &frame) { pictures += frame.isValid() ? 1 : 0; });
        m_player->setScreen(&screen);
        QSignalSpy failed(m_player.get(), &Player::failed);
        QCOMPARE(m_player->open({QUrl::fromLocalFile(path)}), 0);
        QVERIFY(m_player->isPlaying());
        // It ends, and waits at its beginning.
        QTRY_VERIFY_WITH_TIMEOUT(!m_player->isPlaying(), 15000);
        QCOMPARE(failed.count(), 0);
        QCOMPARE(m_player->track().url, QUrl::fromLocalFile(path));
        QVERIFY2(qAbs(m_player->length() - 1000) < 300, qPrintable(QString::number(m_player->length())));
        const bool isVideo = type.startsWith("video/"_L1);
        QCOMPARE(m_player->isFilm(), isVideo);
        QVERIFY2(isVideo ? pictures > 5 : pictures == 0, qPrintable(QString::number(pictures)));
        m_player->setScreen(nullptr);
    }

    void oneAfterTheOther()
    {
        fill({u"a"_s, u"b"_s, u"c"_s});
        start();
        QSignalSpy shown(m_player.get(), &Player::trackChanged);
        m_player->play();
        QCOMPARE(m_player->track().title, u"a"_s);
        QTRY_VERIFY_WITH_TIMEOUT(m_player->position() > 200, 5000);
        QVERIFY(m_player->spectrum());
        QTRY_COMPARE_WITH_TIMEOUT(m_player->track().title, u"b"_s, 5000);
        QVERIFY(m_player->isPlaying());
        QTRY_COMPARE_WITH_TIMEOUT(m_player->track().title, u"c"_s, 5000);
        // After the last one, nothing plays.
        QTRY_VERIFY_WITH_TIMEOUT(!m_player->isPlaying(), 5000);
        QCOMPARE(m_player->track().title, u"c"_s);
        QCOMPARE(m_player->position(), 0);
    }

    void theSameOneAgain()
    {
        fill({u"a"_s, u"b"_s});
        start();
        m_player->setRepeats(true);
        QSignalSpy again(m_player.get(), &Player::sought);
        m_player->play();
        QTRY_VERIFY_WITH_TIMEOUT(again.count() >= 2, 8000);
        QCOMPARE(m_player->track().title, u"a"_s);
        QVERIFY(m_player->isPlaying());
        // Whoever asks for another one gets it.
        m_player->next();
        QCOMPARE(m_player->track().title, u"b"_s);
    }

    void steps()
    {
        fill({u"a"_s, u"b"_s, u"c"_s});
        start();
        // Shown, and not playing.
        m_player->load(m_library->track(0).url, false);
        QVERIFY(!m_player->isPlaying());
        QVERIFY(m_player->canStep());
        m_player->previous();
        QCOMPARE(m_player->track().title, u"c"_s);
        QVERIFY(!m_player->isPlaying());
        m_player->next();
        QCOMPARE(m_player->track().title, u"a"_s);
        QVERIFY(m_player->isPlaying());
        m_player->previous();
        QVERIFY(m_player->isPlaying());
        QCOMPARE(m_player->track().title, u"c"_s);
    }

    void previousGoesToTheBeginningFirst()
    {
        // Longer than the time in which "previous" goes to another one.
        QVERIFY(join(u"audio/flac"_s, u"Música/longa.wav"_s, 8));
        fill({u"a"_s});
        start();
        m_player->load(m_home.url(u"home/Música/longa.wav"_s), true);
        QTRY_VERIFY_WITH_TIMEOUT(m_player->position() > 100, 5000);
        m_player->seek(6000);
        QTRY_VERIFY(m_player->position() >= 6000);
        m_player->previous();
        QCOMPARE(m_player->track().url, m_home.url(u"home/Música/longa.wav"_s));
        QTRY_VERIFY(m_player->position() < 1000);
        m_player->previous();
        QCOMPARE(m_player->track().title, u"a"_s);
    }

    void placeBeforeItIsOpen()
    {
        QVERIFY(join(u"audio/flac"_s, u"Música/longa.wav"_s, 8));
        start();
        m_player->load(m_home.url(u"home/Música/longa.wav"_s), false);
        QTRY_VERIFY(m_player->length() > 7000);
        m_player->seek(5000);
        QCOMPARE(m_player->position(), 5000);
        // Not beyond of its ends.
        m_player->seek(-3);
        QCOMPARE(m_player->position(), 0);
        m_player->seek(5000);
        m_player->play();
        QTRY_VERIFY_WITH_TIMEOUT(m_player->position() > 5100, 5000);
        m_player->pause();
        const qint64 place = m_player->position();
        QTest::qWait(300);
        QVERIFY(qAbs(m_player->position() - place) < 60);
        m_player->play();
        QTRY_VERIFY(m_player->position() > place + 100);
        m_player->stop();
        QVERIFY(!m_player->isPlaying());
        QTRY_COMPARE(m_player->position(), 0);
    }

    // Several files that somebody opened together are the ones that play.
    void onlyTheChosenOnes()
    {
        fill({u"a"_s, u"b"_s, u"c"_s, u"d"_s});
        start();
        const auto url = [this](const QString &name) { return m_home.url(u"home/Música/%1.aac"_s.arg(name)); };
        m_home.write(u"home/Downloads/texto.mp3"_s, "Um texto\n");
        QCOMPARE(m_player->open({url(u"d"_s), m_home.url(u"home/Downloads/texto.mp3"_s), url(u"b"_s)}), 1);
        QCOMPARE(m_player->track().title, u"d"_s);
        m_player->next();
        QCOMPARE(m_player->track().title, u"b"_s);
        m_player->next();
        QCOMPARE(m_player->track().title, u"d"_s);
        // Until somebody chooses one of the list.
        m_player->load(url(u"b"_s), true);
        m_player->next();
        QCOMPARE(m_player->track().title, u"c"_s);
        QCOMPARE(m_player->open({m_home.url(u"home/Downloads/texto.mp3"_s)}), 1);
        QCOMPARE(m_player->track().title, u"c"_s);
    }

    void damagedOnes_data()
    {
        QTest::addColumn<QString>("name");
        for (const QString &name : {u"empty.mp3"_s, u"noise.mp3"_s, u"text.mp3"_s}) {
            QTest::newRow(qPrintable(name)) << name;
        }
    }
    void damagedOnes()
    {
        QFETCH(const QString, name);

        fill({u"a"_s, u"c"_s});
        QVERIFY(QFile::copy(samples() + u"/damaged/"_s + name, m_home.path(u"home/Música/b.mp3"_s)));
        start();
        QSignalSpy failed(m_player.get(), &Player::failed);
        // Who asks for it is told, and nothing else begins to play.
        m_player->load(m_home.url(u"home/Música/b.mp3"_s), true);
        QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, 10000);
        QCOMPARE(failed.at(0).at(0).value<Track>().title, u"b"_s);
        QVERIFY(!m_player->isPlaying());
        QVERIFY(!m_player->isLoading());
        QCOMPARE(m_player->track().title, u"b"_s);
        // The music goes over it.
        m_player->load(m_home.url(u"home/Música/a.aac"_s), true);
        QTRY_COMPARE_WITH_TIMEOUT(m_player->track().title, u"c"_s, 10000);
        QVERIFY(m_player->isPlaying());
        QCOMPARE(failed.count(), 2);
    }

    // With nothing but damaged ones, it does not go around forever.
    void onlyDamagedOnes()
    {
        fill({u"a"_s});
        for (const QString &name : {u"b"_s, u"c"_s, u"d"_s}) {
            m_home.write(u"home/Música/"_s + name + u".mp3"_s, "Um texto\n");
        }
        start();
        QSignalSpy failed(m_player.get(), &Player::failed);
        m_player->play();
        QTRY_VERIFY_WITH_TIMEOUT(!m_player->isPlaying(), 10000);
        QTest::qWait(300);
        QCOMPARE(failed.count(), 3);
        QVERIFY(!m_player->isPlaying());
    }

    void cutAndChangedOnes()
    {
        for (const QString &name : {u"cut.ogg"_s, u"changed.ogg"_s}) {
            QVERIFY(QFile::copy(samples() + u"/damaged/"_s + name, m_home.path(u"home/Música/"_s + name)));
        }
        start();
        for (int row = 0; row < m_library->count(); ++row) {
            m_player->load(m_library->track(row).url, true);
            // It plays what there is, or says that it cannot.
            QTRY_VERIFY_WITH_TIMEOUT(!m_player->isPlaying() || m_player->track().url != m_library->track(row).url,
                                     10000);
        }
    }

    void coverIsNotAVideo()
    {
        QVERIFY(QFile::copy(samples() + u"/damaged/cover.mp3"_s, m_home.path(u"home/Música/a.mp3"_s)));
        start();
        m_player->play();
        QTRY_VERIFY_WITH_TIMEOUT(m_player->position() > 100, 5000);
        QVERIFY(!m_player->isFilm());
    }

    void fileThatWentAway()
    {
        fill({u"a"_s, u"b"_s});
        start();
        m_player->load(m_library->track(0).url, false);
        const QUrl file = m_player->track().url;
        QVERIFY(QFile::remove(file.toLocalFile()));
        QTRY_COMPARE(m_library->count(), 1);
        QCOMPARE(m_player->track().title, u"a"_s);
        QSignalSpy failed(m_player.get(), &Player::failed);
        m_player->play();
        QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, 5000);
        QCOMPARE(m_player->track().title, u"a"_s);
        QVERIFY(!m_player->isPlaying());
    }

    // Nothing of what is played asks anything of a network, however it is called.
    void nothingFromTheNetwork_data()
    {
        QTest::addColumn<QString>("name");
        for (const QString &name : {u"a.m3u8"_s, u"a.mp4"_s, u"a.ts"_s, u"a.mp3"_s}) {
            QTest::newRow(qPrintable(name)) << name;
        }
    }
    void nothingFromTheNetwork()
    {
        QFETCH(const QString, name);

        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        QSignalSpy asked(&server, &QTcpServer::newConnection);
        const QByteArray address = "http://127.0.0.1:" + QByteArray::number(server.serverPort()) + "/a.ts";
        m_home.write(u"home/Música/"_s + name,
                     "#EXTM3U\n#EXT-X-TARGETDURATION:4\n#EXTINF:4,\n" + address + "\n#EXT-X-ENDLIST\n");
        start();
        const QUrl file = m_home.url(u"home/Música/"_s + name);
        QCOMPARE(m_player->open({file, QUrl(QString::fromLatin1(address))}), 2);
        // Also for who goes around the first look.
        m_player->load(file, true);
        QTRY_VERIFY_WITH_TIMEOUT(!m_player->isPlaying(), 10000);
        QTest::qWait(300);
        QCOMPARE(asked.count(), 0);
    }

    void withoutAWindow()
    {
        QVERIFY(join(u"audio/flac"_s, u"Música/longa.wav"_s, 8));
        QVERIFY(QFile::copy(sampleOf(u"video/webm"_s), m_home.path(u"home/Vídeos/v.webm"_s)));
        start();
        QVERIFY(!m_player->isBusy());
        m_player->load(m_home.url(u"home/Música/longa.wav"_s), true);
        QTRY_VERIFY(m_player->position() > 0);
        m_player->windowClosed();
        QVERIFY(m_player->isPlaying());
        QVERIFY(m_player->isBusy());
        // Somebody may go on after a pause.
        m_player->pause();
        QVERIFY(m_player->isBusy());
        m_player->play();
        // With a window, a pause is one too, and the program ends with the window.
        m_player->pause();
        m_player->windowClosed();
        QVERIFY(!m_player->isBusy());
        // Nobody sees a video.
        m_player->load(m_home.url(u"home/Vídeos/v.webm"_s), true);
        m_player->windowClosed();
        QVERIFY(!m_player->isPlaying());
        QVERIFY(!m_player->isBusy());
    }

    void otherProgramsSeeIt()
    {
        QVERIFY(join(u"audio/flac"_s, u"Música/longa.wav"_s, 8));
        fill({u"a"_s});
        start();
        QStringList asked;
        QObject place;
        const QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"player"_s);
        offerPlayer(*m_player,
                    {.raise = [&asked] { asked.append(u"raise"_s); },
                     .open = [&asked](const QString &address) { asked.append(address); },
                     .quit = [&asked] { asked.append(u"quit"_s); }},
                    bus, &place);
        QDBusConnection other = QDBusConnection::sessionBus();
        Follower follower;
        QVERIFY(other.connect(service, mprisPath, u"org.freedesktop.DBus.Properties"_s, u"PropertiesChanged"_s,
                              &follower, SLOT(change(QString, QVariantMap, QStringList))));
        QVERIFY(other.connect(service, mprisPath, mprisPlayer, u"Seeked"_s, &follower, SLOT(jump(qlonglong))));

        QCOMPARE(read("PlaybackStatus").toString(), u"Stopped"_s);
        QCOMPARE(read("CanPlay").toBool(), false);
        QCOMPARE(read("Identity", "org.mpris.MediaPlayer2"_L1).toString(), u"Media"_s);
        QCOMPARE(read("DesktopEntry", "org.mpris.MediaPlayer2"_L1).toString(), u"org.orla.Player"_s);
        QCOMPARE(read("SupportedUriSchemes", "org.mpris.MediaPlayer2"_L1).toStringList(), QStringList{u"file"_s});

        // One that waits on the stage is there for the others too.
        m_player->load(m_home.url(u"home/Música/longa.wav"_s), false);
        QTRY_VERIFY(read("CanPlay").toBool());
        QCOMPARE(read("PlaybackStatus").toString(), u"Paused"_s);
        m_player->load(m_home.url(u"home/Música/longa.wav"_s), true);
        QTRY_COMPARE(follower.known.value(u"PlaybackStatus"_s).toString(), u"Playing"_s);
        QTRY_VERIFY(mapOf(follower.known.value(u"Metadata"_s)).value(u"mpris:length"_s).toLongLong() > 7'000'000);
        const QVariantMap about = mapOf(read("Metadata"));
        QCOMPARE(about.value(u"xesam:title"_s).toString(), u"longa"_s);
        // Where the file is, nobody is told.
        for (const QVariant &value : about) {
            QVERIFY(!value.toString().contains("/home"_L1));
        }
        QVERIFY(!about.contains(u"xesam:url"_s));

        // Time that goes by tells nothing.
        QTRY_VERIFY(m_player->position() > 300);
        const int times = follower.times;
        QTest::qWait(700);
        QCOMPARE(follower.times, times);
        QVERIFY(read("Position").toLongLong() > 900'000);

        call(u"PlayPause"_s);
        QTRY_COMPARE(follower.known.value(u"PlaybackStatus"_s).toString(), u"Paused"_s);
        const auto track = about.value(u"mpris:trackid"_s).value<QDBusObjectPath>();
        call(u"SetPosition"_s, {QVariant::fromValue(track), 5'000'000LL});
        QTRY_COMPARE(follower.jumps, QList<qlonglong>{5'000'000});
        // For another one, or out of it.
        call(u"SetPosition"_s, {QVariant::fromValue(QDBusObjectPath(u"/a"_s)), 1'000'000LL});
        call(u"SetPosition"_s, {QVariant::fromValue(track), 900'000'000LL});
        call(u"SetPosition"_s, {QVariant::fromValue(track), -1LL});
        QCOMPARE(follower.jumps.size(), 1);
        call(u"Seek"_s, {-2'000'000LL});
        QTRY_COMPARE(follower.jumps, QList<qlonglong>({5'000'000, 3'000'000}));

        QVERIFY(write("Shuffle", true));
        QTRY_VERIFY(m_player->isShuffled());
        QTRY_VERIFY(follower.known.value(u"Shuffle"_s).toBool());
        QVERIFY(write("LoopStatus", u"Track"_s));
        QTRY_VERIFY(m_player->repeats());
        const QSignalSpy volumes(m_player.get(), &Player::volumeChanged);
        QVERIFY(write("Volume", .25));
        QTRY_COMPARE(m_player->volume(), .25);
        QVERIFY(write("Volume", 9.));
        QTRY_COMPARE(m_player->volume(), 1.);
        QVERIFY(write("Volume", std::numeric_limits<double>::quiet_NaN()));
        QVERIFY(write("Volume", .5));
        QTRY_COMPARE(m_player->volume(), .5);
        QCOMPARE(volumes.count(), 3);

        call(u"Next"_s);
        QTRY_COMPARE(mapOf(follower.known.value(u"Metadata"_s)).value(u"xesam:title"_s).toString(), u"a"_s);
        QVERIFY(mapOf(read("Metadata")).value(u"mpris:trackid"_s).value<QDBusObjectPath>() != track);
        call(u"Stop"_s);
        QTRY_COMPARE(follower.known.value(u"PlaybackStatus"_s).toString(), u"Stopped"_s);

        call(u"OpenUri"_s, {u"http://127.0.0.1:9/a.mp3"_s});
        call(u"OpenUri"_s, {u"file:///tmp/a.mp3"_s});
        call(u"Raise"_s, {}, "org.mpris.MediaPlayer2"_L1);
        call(u"Quit"_s, {}, "org.mpris.MediaPlayer2"_L1);
        QTRY_COMPARE(asked, QStringList({u"file:///tmp/a.mp3"_s, u"raise"_s, u"quit"_s}));
    }

private:
    const QString service = u"org.mpris.MediaPlayer2.org.orla.Player"_s;

    // One second each, in alphabetical order.
    void fill(const QStringList &names) const
    {
        for (const QString &name : names) {
            QVERIFY(QFile::copy(sampleOf(u"audio/aac"_s), m_home.path(u"home/Música/"_s + name + u".aac"_s)));
        }
    }
    // A longer one, from the same second many times.
    bool join(const QString &type, const QString &name, int times) const
    {
        QProcess ffmpeg;
        ffmpeg.start(u"ffmpeg"_s,
                     {u"-v"_s, u"error"_s, u"-nostdin"_s, u"-stream_loop"_s, QString::number(times - 1), u"-i"_s,
                      sampleOf(type), u"-map_metadata"_s, u"-1"_s, m_home.path(u"home/"_s + name)});
        return ffmpeg.waitForFinished() && ffmpeg.exitCode() == 0;
    }
    void start()
    {
        m_library = std::make_unique<Library>();
        QTRY_VERIFY(!m_library->isLoading());
        m_player = std::make_unique<Player>(*m_library);
    }
    [[nodiscard]] QVariant read(const char *property, const QString &interface = mprisPlayer) const
    {
        QDBusMessage message =
            QDBusMessage::createMethodCall(service, mprisPath, u"org.freedesktop.DBus.Properties"_s, u"Get"_s);
        message << interface << QString::fromLatin1(property);
        return ask(message).arguments().value(0).value<QDBusVariant>().variant();
    }
    [[nodiscard]] bool write(const char *property, const QVariant &value) const
    {
        QDBusMessage message =
            QDBusMessage::createMethodCall(service, mprisPath, u"org.freedesktop.DBus.Properties"_s, u"Set"_s);
        message << QString(mprisPlayer) << QString::fromLatin1(property) << QVariant::fromValue(QDBusVariant(value));
        return ask(message).type() == QDBusMessage::ReplyMessage;
    }
    void call(const QString &method, const QVariantList &arguments = {}, const QString &interface = mprisPlayer) const
    {
        QDBusMessage message = QDBusMessage::createMethodCall(service, mprisPath, interface, method);
        message.setArguments(arguments);
        QCOMPARE(ask(message).type(), QDBusMessage::ReplyMessage);
    }
    // Both ends are in this program, so that the loop has to go on.
    [[nodiscard]] static QDBusMessage ask(const QDBusMessage &message)
    {
        return QDBusConnection::sessionBus().call(message, QDBus::BlockWithGui, 5000);
    }

    const OwnHome &m_home;
    std::unique_ptr<Library> m_library;
    std::unique_ptr<Player> m_player;
};

int main(int argc, char **argv)
{
    const OwnHome home;
    const QGuiApplication application(argc, argv);
    MediaPlayerTest test(home);
    return QTest::qExec(&test, argc, argv);
}

#include "tst_media_player.moc"
