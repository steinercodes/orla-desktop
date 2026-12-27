#include "media.h"

#include <QProcess>
#include <QtTest>

#include <memory>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
// tests/support/fake_player.py.
class Player
{
public:
    explicit Player(const QString &name, const QString &identity = u"Tocador simulado"_s, const QString &entry = {})
    {
        m_process.setProcessChannelMode(QProcess::ForwardedErrorChannel);
        m_process.start(u"python3"_s, {QStringLiteral(ORLA_FAKE_PLAYER), name, identity, entry});
        if (read() != "ready") {
            qFatal("No player");
        }
    }
    ~Player()
    {
        m_process.closeWriteChannel();
        m_process.waitForFinished();
    }
    Q_DISABLE_COPY_MOVE(Player)

    void tell(const QByteArray &line)
    {
        m_process.write(line + '\n');
        m_process.waitForBytesWritten();
    }
    // What another program asked.
    QByteArray read()
    {
        while (!m_process.canReadLine()) {
            if (!m_process.waitForReadyRead(5000)) {
                return "nothing";
            }
        }
        return m_process.readLine().trimmed();
    }

private:
    QProcess m_process;
};
} // namespace

class MediaTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void nothingPlays();
    void onePlayer();
    void commands();
    void pausesAllOfThem();
    void beginsTheOneThatWaits();
    void tellsItsApplication();
    void thePlayerInUse();
    void strangePlayers();
};

void MediaTest::nothingPlays()
{
    Media media;
    QTest::qWait(100);
    QVERIFY(!media.isAvailable());
    QVERIFY(media.title().isEmpty() && media.by().isEmpty() && !media.canPlay() && !media.canGoNext());
    // And the buttons do nothing.
    media.toggle();
    media.next();
    media.previous();
    media.raise();
}

void MediaTest::onePlayer()
{
    // One that was there before, and one that opens later.
    for (const bool before : {true, false}) {
        std::unique_ptr<Media> media = before ? nullptr : std::make_unique<Media>();
        Player player(u"first"_s);
        player.tell("title Maré");
        if (before) {
            media = std::make_unique<Media>();
        }
        QTest::qWait(100);
        QVERIFY(!media->isAvailable()); // It has a track, and it is stopped.
        player.tell("set PlaybackStatus \"Playing\"");
        QTRY_VERIFY(media->isAvailable());
        QVERIFY(media->isPlaying());
        QCOMPARE(media->title(), u"Maré"_s);
        QCOMPARE(media->by(), u"Tocador simulado"_s);
        player.tell("artist Orla");
        QTRY_COMPARE(media->by(), u"Orla"_s);
        player.tell("set CanGoNext false");
        QTRY_VERIFY(!media->canGoNext());
        QVERIFY(media->canGoPrevious() && media->canPlay() && media->canRaise());
        player.tell("set PlaybackStatus \"Stopped\"");
        QTRY_VERIFY(!media->isAvailable());
        player.tell("set PlaybackStatus \"Paused\"");
        QTRY_VERIFY(media->isAvailable());
        QVERIFY(!media->isPlaying());
        player.tell("leave");
        QTRY_VERIFY(!media->isAvailable());
    }
}

void MediaTest::commands()
{
    Media media;
    Player player(u"first"_s);
    player.tell("title Maré");
    player.tell("set PlaybackStatus \"Playing\"");
    QTRY_VERIFY(media.isPlaying());
    media.toggle();
    QTRY_VERIFY(!media.isPlaying());
    QCOMPARE(player.read(), "PlayPause"_ba);
    media.next();
    QCOMPARE(player.read(), "Next"_ba);
    media.previous();
    QCOMPARE(player.read(), "Previous"_ba);
    media.raise();
    QCOMPARE(player.read(), "Raise"_ba);
}

// When the phones leave, whatever plays stops, also behind the one that is shown.
void MediaTest::pausesAllOfThem()
{
    Media media;
    Player first(u"first"_s);
    Player second(u"second"_s);
    Player third(u"third"_s);
    for (Player *one : {&first, &second, &third}) {
        one->tell("title Maré");
    }
    third.tell("set PlaybackStatus \"Paused\"");
    QTRY_VERIFY(media.isAvailable());
    first.tell("set PlaybackStatus \"Playing\"");
    second.tell("set PlaybackStatus \"Playing\"");
    QTRY_VERIFY(media.isPlaying());
    QTest::qWait(200);
    media.pause();
    QCOMPARE(first.read(), "Pause"_ba);
    QCOMPARE(second.read(), "Pause"_ba);
    QTRY_VERIFY(!media.isPlaying());
    // Again, there is nothing to pause, and nobody begins to play.
    media.pause();
    media.stop();
    media.toggle();
    QTRY_VERIFY(media.isPlaying());
    media.stop();
    QTRY_VERIFY(!media.isPlaying());
}

// A key of the keyboard also reaches a player where nothing played yet, which nobody shows.
void MediaTest::beginsTheOneThatWaits()
{
    Media media;
    media.toggle();
    Player player(u"first"_s);
    player.tell("title Maré");
    QTest::qWait(200);
    QVERIFY(!media.isAvailable());
    media.toggle();
    QCOMPARE(player.read(), "PlayPause"_ba);
    QTRY_VERIFY(media.isPlaying());
}

void MediaTest::tellsItsApplication()
{
    Media media;
    QCOMPARE(media.application(), QString());
    Player player(u"first"_s, u"Mídia"_s, u"org.orla.Player"_s);
    player.tell("title Maré");
    player.tell("set PlaybackStatus \"Playing\"");
    QTRY_COMPARE(media.application(), u"org.orla.Player.desktop"_s);
    Player other(u"other"_s);
    other.tell("title Sol");
    other.tell("set PlaybackStatus \"Playing\"");
    QTRY_COMPARE(media.title(), u"Sol"_s);
    QCOMPARE(media.application(), QString());
}

void MediaTest::thePlayerInUse()
{
    Media media;
    Player first(u"first"_s);
    Player second(u"second"_s);
    first.tell("title Um");
    second.tell("title Dois");
    first.tell("set PlaybackStatus \"Playing\"");
    QTRY_COMPARE(media.title(), u"Um"_s);
    // The last one that began.
    second.tell("set PlaybackStatus \"Playing\"");
    QTRY_COMPARE(media.title(), u"Dois"_s);
    // One that plays goes before one that stopped, even later.
    second.tell("set PlaybackStatus \"Paused\"");
    QTRY_COMPARE(media.title(), u"Um"_s);
    first.tell("set PlaybackStatus \"Paused\"");
    QTRY_VERIFY(!media.isPlaying());
    QCOMPARE(media.title(), u"Um"_s);
    first.tell("leave");
    QTRY_COMPARE(media.title(), u"Dois"_s);
}

void MediaTest::strangePlayers()
{
    Media media;
    // It repeats what the others have.
    Player repeater(u"playerctld"_s);
    repeater.tell("title Repetido");
    repeater.tell("set PlaybackStatus \"Playing\"");
    Player player(u"first"_s);
    player.tell("set PlaybackStatus \"Playing\"");
    QTest::qWait(200);
    QVERIFY(!media.isAvailable()); // Without a title there is nothing to show.
    player.tell("title " + QByteArray(5000, 'a') + "  <b>x</b>");
    QTRY_VERIFY(media.isAvailable());
    QCOMPARE(media.title(), QString(300, u'a'));
    player.tell("set PlaybackStatus \"Dancing\"");
    QTRY_VERIFY(!media.isAvailable());
}

QTEST_GUILESS_MAIN(MediaTest)
#include "tst_media.moc"
