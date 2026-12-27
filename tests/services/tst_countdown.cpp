#include "appearance_settings.h"
#include "clock.h"
#include "countdown.h"
#include "countdown_bell.h"
#include "duration_text.h"
#include "stopwatch.h"

#include <QtTest>

#include <memory>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0031, R4, R5, R6 and R8: with invented clocks.
class CountdownTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();

    void moments_data();
    void moments();
    void momentOfThisComputer();
    void damagedMoments_data();
    void damagedMoments();

    void beginsAsTheDesign();
    void countsDown();
    void pausesAndGoesOn();
    void limits();
    void startsAgainAtTheEnd();
    void otherProgram();
    void anotherTime();
    void damagedCountdown_data();
    void damagedCountdown();

    void stopwatch();
    void laps();
    void lapsOfTheSameLength();
    void tooManyLaps();
    void damagedStopwatch_data();
    void damagedStopwatch();

    void rings();
    void ringsOnce();
    void ringsInDoNotDisturb();
    void clockWasSet();
    void sleptThroughTheEnd();
    void endedWithoutASession();
    void endedOnAnotherDay();

    void texts_data();
    void texts();

private:
    // As if this time had passed, asleep or not.
    void pass(qint64 milliseconds)
    {
        m_time.running += milliseconds;
        m_time.calendar += milliseconds;
    }
    void restart()
    {
        m_time.start = u"second"_s;
        m_time.running = 20'000;
    }
    [[nodiscard]] KSharedConfig::Ptr open() const
    {
        const auto config = AppearanceSettings::openConfig();
        config->reparseConfiguration();
        return config;
    }
    // Other flags give another object for the same file, as in another program.
    [[nodiscard]] KSharedConfig::Ptr openAnother() const
    {
        return KSharedConfig::openConfig(u"orlarc"_s, KConfig::FullConfig);
    }
    void write(const QByteArray &text) const
    {
        QFile file(m_folder.filePath(u"orlarc"_s));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(text);
    }
    [[nodiscard]] MomentSource source()
    {
        return [this] { return m_time; };
    }

    QDir m_folder{qEnvironmentVariable("XDG_CONFIG_HOME")};
    Moment m_time;
};

// The bell with everything around it, as in the shell.
struct Bell {
    explicit Bell(const KSharedConfig::Ptr &config, const MomentSource &now)
        : preferences(config), notices(QDBusConnection::sessionBus(), &preferences, QString()), desktop(config),
          countdown(config, now), bell(&countdown, &notices, &desktop), rang(&bell, &CountdownBell::rang)
    {
    }
    [[nodiscard]] QList<Notice> told()
    {
        return notices.all()->items();
    }

    NoticePreferences preferences;
    Notices notices;
    DesktopSettings desktop;
    Countdown countdown;
    CountdownBell bell;
    QSignalSpy rang;
};

void CountdownTest::init()
{
    QVERIFY(!m_folder.exists(u"orlarc"_s) || m_folder.remove(u"orlarc"_s));
    // The calendar is the one of the computer, because the bell waits by it.
    m_time = {.start = u"first"_s, .running = 5'000'000, .calendar = QDateTime::currentMSecsSinceEpoch()};
}

void CountdownTest::moments_data()
{
    QTest::addColumn<Moment>("from");
    QTest::addColumn<Moment>("to");
    QTest::addColumn<qint64>("passed");
    const Moment from{.start = u"a"_s, .running = 1000, .calendar = 900'000};
    QTest::newRow("same start") << from << Moment{.start = u"a"_s, .running = 4000, .calendar = 903'000}
                                << qint64(3000);
    QTest::newRow("clock set forward") << from << Moment{.start = u"a"_s, .running = 4000, .calendar = 9'903'000}
                                       << qint64(3000);
    QTest::newRow("clock set back") << from << Moment{.start = u"a"_s, .running = 4000, .calendar = 5} << qint64(3000);
    QTest::newRow("another start") << from << Moment{.start = u"b"_s, .running = 10, .calendar = 960'000}
                                   << qint64(60'000);
    QTest::newRow("another start, clock set back")
        << from << Moment{.start = u"b"_s, .running = 10, .calendar = 800'000} << qint64(0);
    QTest::newRow("nobody knows the start")
        << Moment{.running = 1000, .calendar = 900'000} << Moment{.running = 9000, .calendar = 901'000} << qint64(1000);
}

void CountdownTest::moments()
{
    QFETCH(const Moment, from);
    QFETCH(const Moment, to);
    QFETCH(const qint64, passed);
    QCOMPARE(from.until(to), passed);
    QCOMPARE(from.until(from), 0);
    if (!from.start.isEmpty()) {
        QCOMPARE(Moment::parse(from.text()), std::optional(from));
    }
}

void CountdownTest::momentOfThisComputer()
{
    const Moment before = Moment::now();
    QVERIFY(!before.start.isEmpty());
    QVERIFY(before.running > 0);
    QVERIFY(std::abs(before.calendar - QDateTime::currentMSecsSinceEpoch()) < 1000);
    QTest::qWait(60);
    const qint64 passed = before.until(Moment::now());
    QVERIFY2(passed >= 55 && passed < 1000, qPrintable(QString::number(passed)));
    QCOMPARE(Moment::parse(before.text()), std::optional(before));
}

void CountdownTest::damagedMoments_data()
{
    QTest::addColumn<QString>("text");
    QTest::newRow("nothing") << QString();
    QTest::newRow("one word") << u"tarde"_s;
    QTest::newRow("no numbers") << u"a b c"_s;
    QTest::newRow("below zero") << u"a -1 900"_s;
    QTest::newRow("no calendar") << u"a 1 0"_s;
    QTest::newRow("four parts") << u"a 1 900 7"_s;
    QTest::newRow("a long start") << QString(65, u'a') + u" 1 900"_s;
    QTest::newRow("a number too big") << u"a 1 99999999999999999999"_s;
}

void CountdownTest::damagedMoments()
{
    QFETCH(const QString, text);
    QVERIFY(!Moment::parse(text));
}

void CountdownTest::beginsAsTheDesign()
{
    const Countdown countdown(open(), source());
    QCOMPARE(countdown.total(), 300);
    QCOMPARE(countdown.left(), 300'000);
    QVERIFY(!countdown.isRunning());
    QCOMPARE(countdown.late(), 0);
}

void CountdownTest::countsDown()
{
    {
        Countdown countdown(open(), source());
        QSignalSpy changed(&countdown, &Countdown::changed);
        countdown.set(60);
        countdown.toggle();
        QVERIFY(countdown.isRunning());
        QCOMPARE(changed.count(), 2);
        pass(20'000);
        QCOMPARE(countdown.left(), 40'000);
        QCOMPARE(countdown.end().toMSecsSinceEpoch(), m_time.calendar + 40'000);
    }
    // Its program ends, the clock is set and the computer starts again: what is left is the same.
    pass(5000);
    QCOMPARE(Countdown(open(), source()).left(), 35'000);
    m_time.calendar -= 7'200'000;
    QCOMPARE(Countdown(open(), source()).left(), 35'000);
    m_time.calendar += 7'200'000;
    pass(10'000);
    restart();
    QCOMPARE(Countdown(open(), source()).left(), 25'000);
    QVERIFY(Countdown(open(), source()).isRunning());
    pass(30'000);
    QCOMPARE(Countdown(open(), source()).left(), 0);
    QCOMPARE(Countdown(open(), source()).late(), 5000);
    QCOMPARE(Countdown(open(), source()).end().toMSecsSinceEpoch(), m_time.calendar - 5000);
}

void CountdownTest::pausesAndGoesOn()
{
    Countdown countdown(open(), source());
    countdown.toggle();
    pass(1500);
    countdown.toggle();
    QVERIFY(!countdown.isRunning());
    pass(100'000);
    QCOMPARE(countdown.left(), 298'500);
    QCOMPARE(Countdown(open(), source()).left(), 298'500);
    countdown.toggle();
    pass(500);
    QCOMPARE(countdown.left(), 298'000);
    countdown.reset();
    QVERIFY(!countdown.isRunning());
    QCOMPARE(countdown.left(), 300'000);
    // Another time stops it too.
    countdown.toggle();
    countdown.set(600);
    QVERIFY(!countdown.isRunning());
    QCOMPARE(countdown.left(), 600'000);
}

void CountdownTest::limits()
{
    Countdown countdown(open(), source());
    countdown.set(0);
    QCOMPARE(countdown.total(), 60);
    countdown.set(-5);
    QCOMPARE(countdown.total(), 60);
    countdown.set(1'000'000);
    QCOMPARE(countdown.total(), 86'340);
}

void CountdownTest::startsAgainAtTheEnd()
{
    Countdown countdown(open(), source());
    countdown.set(60);
    QVERIFY(!countdown.finish());
    countdown.toggle();
    QVERIFY(!countdown.finish());
    pass(60'000);
    QVERIFY(countdown.finish());
    QVERIFY(!countdown.finish());
    QCOMPARE(countdown.left(), 0);
    QVERIFY(!countdown.isRunning());
    countdown.toggle();
    QVERIFY(countdown.isRunning());
    QCOMPARE(countdown.left(), 60'000);
}

void CountdownTest::otherProgram()
{
    Countdown window(open(), source());
    Countdown shell(openAnother(), source());
    window.set(120);
    window.toggle();
    QTRY_VERIFY(shell.isRunning());
    QCOMPARE(shell.total(), 120);
    pass(120'000);
    QVERIFY(shell.finish());
    // Before the news arrive: it was over already.
    QVERIFY(!window.finish());
    QVERIFY(!window.isRunning());
    QCOMPARE(window.left(), 0);
}

// A window that did not hear yet of what another one did does not undo it.
void CountdownTest::anotherTime()
{
    Countdown first(open(), source());
    Countdown second(openAnother(), source());
    first.set(120);
    second.toggle();
    QCOMPARE(second.total(), 120);
    QVERIFY(second.isRunning());
}

void CountdownTest::damagedCountdown_data()
{
    QTest::addColumn<QByteArray>("text");
    QTest::addColumn<int>("total");
    QTest::addColumn<qint64>("left");
    QTest::newRow("no number") << QByteArray("Total=muito\nLeft=10") << 300 << qint64(10);
    QTest::newRow("too short") << QByteArray("Total=1\nLeft=10") << 300 << qint64(10);
    QTest::newRow("too long") << QByteArray("Total=9999999\nLeft=10000000") << 300 << qint64(300'000);
    QTest::newRow("more than all") << QByteArray("Total=60\nLeft=60001") << 60 << qint64(60'000);
    QTest::newRow("below zero") << QByteArray("Total=60\nLeft=-1") << 60 << qint64(60'000);
    QTest::newRow("no moment") << QByteArray("Total=60\nLeft=500\nStarted=agora") << 60 << qint64(500);
}

void CountdownTest::damagedCountdown()
{
    QFETCH(const QByteArray, text);
    QFETCH(const int, total);
    QFETCH(const qint64, left);
    write("[Timer]\n" + text + "\n");
    const Countdown countdown(open(), source());
    QCOMPARE(countdown.total(), total);
    QCOMPARE(countdown.left(), left);
    QVERIFY(!countdown.isRunning());
}

void CountdownTest::stopwatch()
{
    {
        Stopwatch watch(open(), source());
        QVERIFY(!watch.isBegun());
        QCOMPARE(watch.time(), 0);
        watch.lap(); // Nothing runs.
        QCOMPARE(watch.laps()->rowCount(), 0);
        watch.toggle();
        QVERIFY(watch.isBegun());
        pass(1230);
        QCOMPARE(watch.time(), 1230);
    }
    pass(1000);
    m_time.calendar -= 7'200'000;
    QCOMPARE(Stopwatch(open(), source()).time(), 2230);
    m_time.calendar += 7'200'000;
    restart();
    pass(770);
    Stopwatch watch(open(), source());
    QCOMPARE(watch.time(), 3000);
    watch.toggle();
    pass(9000);
    QCOMPARE(watch.time(), 3000);
    QVERIFY(watch.isBegun());
    QVERIFY(!watch.isRunning());
    watch.toggle();
    pass(1);
    QCOMPARE(watch.time(), 3001);
    watch.toggle();
    watch.reset();
    QCOMPARE(watch.time(), 0);
    QVERIFY(!watch.isBegun());
    QCOMPARE(Stopwatch(open(), source()).time(), 0);
}

namespace
{
QList<Lap> lapsOf(Stopwatch &watch)
{
    QList<Lap> laps;
    for (int i = 0; i < watch.laps()->rowCount(); ++i) {
        const QModelIndex index = watch.laps()->index(i, 0);
        laps.append(index.data(watch.laps()->roleNames().key("entry")).value<Lap>());
    }
    return laps;
}
} // namespace

void CountdownTest::laps()
{
    Stopwatch watch(open(), source());
    watch.toggle();
    for (const int length : {3000, 2000}) {
        pass(length);
        watch.lap();
    }
    // Two of them are not enough to compare.
    QCOMPARE(lapsOf(watch), QList<Lap>({{.id = 2, .own = 2000, .total = 5000}, {.id = 1, .own = 3000, .total = 3000}}));
    pass(2500);
    watch.lap();
    const QList<Lap> expected{{.id = 3, .own = 2500, .total = 7500},
                              {.id = 2, .own = 2000, .total = 5000, .fastest = true},
                              {.id = 1, .own = 3000, .total = 3000, .slowest = true}};
    QCOMPARE(lapsOf(watch), expected);
    Stopwatch another(openAnother(), source());
    QCOMPARE(lapsOf(another), expected);
    another.reset();
    QTRY_COMPARE(watch.laps()->rowCount(), 0);
}

void CountdownTest::lapsOfTheSameLength()
{
    Stopwatch watch(open(), source());
    watch.toggle();
    for (int i = 0; i < 3; ++i) {
        pass(1000);
        watch.lap();
    }
    const QList<Lap> laps = lapsOf(watch);
    QVERIFY(std::ranges::none_of(laps, &Lap::slowest));
}

void CountdownTest::tooManyLaps()
{
    QStringList laps;
    for (qsizetype i = StopwatchValues::mostLaps; i > 0; --i) {
        laps.append(QString::number(i));
    }
    write("[Stopwatch]\nKept=1000\nLaps=" + laps.join(u' ').toLatin1() + "\n");
    Stopwatch watch(open(), source());
    QCOMPARE(watch.laps()->rowCount(), 500);
    watch.toggle();
    watch.lap();
    QCOMPARE(watch.laps()->rowCount(), 500);
}

void CountdownTest::damagedStopwatch_data()
{
    QTest::addColumn<QByteArray>("text");
    QTest::newRow("below zero") << QByteArray("Kept=-1");
    QTest::newRow("laps in the wrong order") << QByteArray("Kept=900\nLaps=100 200");
    QTest::newRow("a lap below zero") << QByteArray("Kept=900\nLaps=100 -200");
}

void CountdownTest::damagedStopwatch()
{
    QFETCH(const QByteArray, text);
    write("[Stopwatch]\n" + text + "\n");
    Stopwatch watch(open(), source());
    QCOMPARE(watch.time(), 0);
    QCOMPARE(watch.laps()->rowCount(), 0);
}

void CountdownTest::rings()
{
    Bell shell(open(), source());
    Countdown window(openAnother(), source());
    window.set(60);
    window.toggle();
    QTRY_VERIFY(shell.countdown.isRunning());
    QCOMPARE(shell.rang.count(), 0);
    QVERIFY(shell.told().isEmpty());
    // What is left is really waited for.
    pass(59'800);
    m_time.calendar = QDateTime::currentMSecsSinceEpoch();
    shell.countdown.changed();
    QCOMPARE(shell.rang.count(), 0);
    const Moment almost = m_time;
    QElapsedTimer real;
    real.start();
    QTimer follow;
    connect(&follow, &QTimer::timeout, this, [&] {
        m_time.running = almost.running + real.elapsed();
        m_time.calendar = almost.calendar + real.elapsed();
    });
    follow.start(1);
    QTRY_COMPARE(shell.rang.count(), 1);
    QVERIFY2(real.elapsed() >= 190, qPrintable(QString::number(real.elapsed())));
    const QList<Notice> told = shell.told();
    QCOMPARE(told.size(), 1);
    QVERIFY(CountdownBell::isOwn(told[0].id));
    QCOMPARE(told[0].title, u"Time is up"_s);
    QCOMPARE(told[0].body, u"The timer of 01:00 ended."_s);
    QCOMPARE(told[0].application, u"org.orla.Clock.desktop"_s);
    QTRY_VERIFY(!window.isRunning());
    QCOMPARE(window.left(), 0);
    // The next one takes its place.
    window.toggle();
    QTRY_VERIFY(shell.countdown.isRunning());
    follow.stop();
    pass(60'000);
    shell.countdown.changed();
    QCOMPARE(shell.rang.count(), 2);
    QCOMPARE(shell.told().size(), 1);
}

// The shell may end at any time and come back.
void CountdownTest::ringsOnce()
{
    Countdown(open(), source()).toggle();
    pass(300'500);
    {
        Bell shell(open(), source());
        QTRY_COMPARE(shell.told().size(), 1);
        QCOMPARE(shell.rang.count(), 1);
    }
    Bell shell(open(), source());
    QTest::qWait(50);
    QVERIFY(shell.told().isEmpty());
    QCOMPARE(shell.rang.count(), 0);
}

void CountdownTest::ringsInDoNotDisturb()
{
    Bell shell(open(), source());
    shell.preferences.setQuiet(true);
    shell.countdown.toggle();
    pass(300'000);
    shell.countdown.changed();
    QCOMPARE(shell.rang.count(), 1);
    QCOMPARE(shell.notices.cards()->rowCount(), 1);
    QVERIFY(shell.told()[0].urgent);
}

void CountdownTest::clockWasSet()
{
    Bell shell(open(), source());
    shell.countdown.toggle();
    pass(1000);
    m_time.calendar += 7'200'000;
    shell.countdown.changed();
    QCOMPARE(shell.rang.count(), 0);
    QCOMPARE(shell.countdown.left(), 299'000);
}

void CountdownTest::sleptThroughTheEnd()
{
    Bell shell(open(), source());
    shell.countdown.toggle();
    pass(330'000);
    shell.countdown.changed();
    QCOMPARE(shell.rang.count(), 1);
    // Much later, the sound would only frighten.
    shell.countdown.toggle();
    pass(3'900'000);
    shell.countdown.changed();
    QCOMPARE(shell.rang.count(), 1);
    QVERIFY2(shell.told()[0].body.startsWith(u"The timer of 05:00 ended at "_s), qPrintable(shell.told()[0].body));
}

void CountdownTest::endedWithoutASession()
{
    Countdown(open(), source()).toggle();
    const QDateTime end = QDateTime::fromMSecsSinceEpoch(m_time.calendar + 300'000);
    pass(400'000);
    restart();
    Bell shell(open(), source());
    QTRY_COMPARE(shell.told().size(), 1);
    QCOMPARE(shell.rang.count(), 0);
    const QString day = end.date() == QDate::currentDate() ? QString() : end.date().toString(u"dd/MM, "_s);
    QCOMPARE(shell.told()[0].body, u"The timer of 05:00 ended at %1."_s.arg(day + clockText(end.time(), true)));
    QVERIFY(!shell.countdown.isRunning());
}

void CountdownTest::endedOnAnotherDay()
{
    m_time.calendar = QDateTime::currentDateTime().addDays(-3).toMSecsSinceEpoch();
    Countdown(open(), source()).toggle();
    const QDateTime end = QDateTime::fromMSecsSinceEpoch(m_time.calendar + 300'000);
    pass(qint64(3) * 86'400'000);
    Bell shell(open(), source());
    QTRY_COMPARE(shell.told().size(), 1);
    QVERIFY2(shell.told()[0].body.contains(end.toString(u"dd/MM, HH:mm"_s)), qPrintable(shell.told()[0].body));
}

void CountdownTest::texts_data()
{
    QTest::addColumn<qint64>("duration");
    QTest::addColumn<QString>("seconds");
    QTest::addColumn<QString>("hundredths");
    QTest::addColumn<QString>("spoken");
    QTest::newRow("nothing") << qint64(0) << u"00:00"_s << u"00:00.00"_s << u"0 second(s)"_s;
    QTest::newRow("less than nothing") << qint64(-10) << u"00:00"_s << u"00:00.00"_s << u"0 second(s)"_s;
    QTest::newRow("the last one") << qint64(1) << u"00:01"_s << u"00:00.00"_s << u"1 second(s)"_s;
    QTest::newRow("twelve") << qint64(12'349) << u"00:13"_s << u"00:12.34"_s << u"13 second(s)"_s;
    QTest::newRow("five minutes") << qint64(300'000) << u"05:00"_s << u"05:00.00"_s << u"5 minute(s)"_s;
    QTest::newRow("an hour") << qint64(3'723'050) << u"1:02:04"_s << u"1:02:03.05"_s
                             << u"1 hour(s), 2 minute(s) and 4 second(s)"_s;
    QTest::newRow("a day") << qint64(86'340'000) << u"23:59:00"_s << u"23:59:00.00"_s
                           << u"23 hour(s) and 59 minute(s)"_s;
}

void CountdownTest::texts()
{
    QFETCH(const qint64, duration);
    QFETCH(const QString, seconds);
    QFETCH(const QString, hundredths);
    QFETCH(const QString, spoken);
    QLocale::setDefault(QLocale::c());
    QCOMPARE(secondsText(duration), seconds);
    QCOMPARE(hundredthsText(duration), hundredths);
    QCOMPARE(spokenDuration(duration), spoken);
    QLocale::setDefault(QLocale(QLocale::Portuguese, QLocale::Brazil));
    QCOMPARE(hundredthsText(duration), QString(hundredths).replace(u'.', u','));
    QLocale::setDefault(QLocale::c());
}

int main(int argc, char *argv[])
{
    const QTemporaryDir folder;
    qputenv("XDG_CONFIG_HOME", folder.path().toUtf8());
    const QCoreApplication app(argc, argv);
    CountdownTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_countdown.moc"
