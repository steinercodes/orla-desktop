#include "fake_system.h"
#include "lock_preferences.h"
#include "screen_lock.h"
#include "sleep_guard.h"

#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0022, with an invented lock of the compositor and an invented logind.
class LockTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void followsTheLock();
    void withoutALock();
    void refusedLock();
    void readsItsConfigurationAgain();
    void computerWaitsForTheLock();
    void computerDoesNotWaitForever();
    void computerDoesNotWaitWithoutALock();
    void holdsAgainAfterLogindRestarts();
    void refusedByLogind();
    void neverInDevelopment();
    void preferences();
    void damagedPreferences();

private:
    [[nodiscard]] KSharedConfig::Ptr config() const
    {
        return KSharedConfig::openConfig(m_folder->filePath(u"orlarc"_s), KConfig::SimpleConfig);
    }
    // What the computer is asked to wait for, in any order.
    static QStringList held(FakeSystem &system)
    {
        QStringList result;
        for (int i = 0; i < 2; ++i) {
            const QJsonArray one = system.next(u"inhibit"_s);
            result.append(one.at(2).toString() + u' ' + one.at(3).toString());
        }
        result.sort();
        return result;
    }

    std::unique_ptr<QTemporaryDir> m_folder;
    QDBusConnection m_bus = QDBusConnection::sessionBus(); // Private to this test.
};

void LockTest::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
}

void LockTest::followsTheLock()
{
    FakeSystem system({u"lock"_s});
    ScreenLock lock(m_bus);
    QTRY_VERIFY(lock.isAvailable());
    QVERIFY(!lock.isLocked());
    const QSignalSpy changed(&lock, &ScreenLock::changed);
    lock.lock();
    QTRY_VERIFY(lock.isLocked());
    QCOMPARE(changed.count(), 1);
    // A shell that starts now, because the one of before crashed.
    const ScreenLock second(m_bus);
    QTRY_VERIFY(second.isLocked());
    system.tell({u"lock"_s, u"unlock"_s});
    QTRY_VERIFY(!lock.isLocked());
    // The compositor ends.
    system.tell({u"lock"_s, u"stop"_s});
    QTRY_VERIFY(!lock.isAvailable());
    system.tell({u"lock"_s, u"start"_s});
    QTRY_VERIFY(lock.isAvailable());
}

void LockTest::withoutALock()
{
    ScreenLock lock(m_bus);
    const QSignalSpy failed(&lock, &ScreenLock::failed);
    QTest::qWait(300);
    QVERIFY(!lock.isAvailable() && !lock.isLocked());
    lock.lock();
    lock.configure();
    QCOMPARE(failed.count(), 1);
}

void LockTest::refusedLock()
{
    FakeSystem system({u"lock"_s});
    system.tell({u"lock"_s, u"refuse"_s});
    ScreenLock lock(m_bus);
    QTRY_VERIFY(lock.isAvailable());
    QSignalSpy failed(&lock, &ScreenLock::failed);
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"The session was not locked"_s));
    lock.lock();
    QVERIFY(failed.wait());
    QVERIFY(!lock.isLocked());
}

void LockTest::readsItsConfigurationAgain()
{
    FakeSystem system({u"lock"_s});
    ScreenLock lock(m_bus);
    QTRY_VERIFY(lock.isAvailable());
    lock.configure();
    QCOMPARE(system.next(u"configure"_s).at(0).toString(), u"lock"_s);
}

void LockTest::computerWaitsForTheLock()
{
    FakeSystem system({u"lock"_s, u"power"_s});
    system.tell({u"lock"_s, u"slow"_s, u"400"_s});
    ScreenLock lock(m_bus);
    const SleepGuard guard(m_bus, true, lock);
    QCOMPARE(held(system), QStringList({u"handle-power-key block"_s, u"sleep delay"_s}));
    QTRY_VERIFY(guard.holdsButton() && lock.isAvailable());

    QElapsedTimer elapsed;
    elapsed.start();
    system.tell({u"power"_s, u"sleep"_s});
    QVERIFY(!system.next(u"lock"_s).isEmpty());
    QCOMPARE(system.next(u"released"_s).at(2).toString(), u"sleep"_s);
    QVERIFY(lock.isLocked());
    QVERIFY2(elapsed.elapsed() >= (400 + SleepGuard::lastPicture) * 9 / 10,
             qPrintable(QString::number(elapsed.elapsed())));
    QVERIFY(elapsed.elapsed() < SleepGuard::longestWait);
    QVERIFY(guard.holdsButton());

    // It holds the next time too, and only what it let go.
    system.tell({u"power"_s, u"wake"_s});
    QCOMPARE(system.next(u"inhibit"_s).at(2).toString(), u"sleep"_s);
    QVERIFY(system.read(300).isEmpty());
    // Already locked, there is nothing to wait for but the picture.
    elapsed.restart();
    system.tell({u"power"_s, u"sleep"_s});
    QCOMPARE(system.next(u"released"_s).at(2).toString(), u"sleep"_s);
    QVERIFY(elapsed.elapsed() < 2'000);
}

void LockTest::computerDoesNotWaitForever()
{
    FakeSystem system({u"lock"_s, u"power"_s});
    system.tell({u"lock"_s, u"deaf"_s});
    ScreenLock lock(m_bus);
    const SleepGuard guard(m_bus, true, lock);
    held(system);
    QTRY_VERIFY(guard.holdsButton() && lock.isAvailable());
    QElapsedTimer elapsed;
    elapsed.start();
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"sleeps before the session"_s));
    system.tell({u"power"_s, u"sleep"_s});
    QCOMPARE(system.next(u"released"_s).at(2).toString(), u"sleep"_s);
    QVERIFY(elapsed.elapsed() >= SleepGuard::longestWait * 9 / 10); // Qt may round a timer by a twentieth.
    QVERIFY(elapsed.elapsed() < 5'000);                             // logind would go on anyway.
}

void LockTest::computerDoesNotWaitWithoutALock()
{
    FakeSystem system({u"power"_s});
    ScreenLock lock(m_bus);
    const SleepGuard guard(m_bus, true, lock);
    held(system);
    QTRY_VERIFY(guard.holdsButton());
    QElapsedTimer elapsed;
    elapsed.start();
    system.tell({u"power"_s, u"sleep"_s});
    QCOMPARE(system.next(u"released"_s).at(2).toString(), u"sleep"_s);
    QVERIFY(elapsed.elapsed() < 1'000);
}

void LockTest::holdsAgainAfterLogindRestarts()
{
    FakeSystem system({u"power"_s});
    ScreenLock lock(m_bus);
    const SleepGuard guard(m_bus, true, lock);
    held(system);
    QTRY_VERIFY(guard.holdsButton());
    system.tell({u"power"_s, u"stop"_s});
    system.tell({u"power"_s, u"start"_s});
    QCOMPARE(held(system), QStringList({u"handle-power-key block"_s, u"sleep delay"_s}));
}

void LockTest::refusedByLogind()
{
    FakeSystem system({u"power"_s});
    system.tell({u"power"_s, u"refuse"_s});
    ScreenLock lock(m_bus);
    for (int i = 0; i < 2; ++i) {
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"Not allowed to hold"_s));
    }
    const SleepGuard guard(m_bus, true, lock);
    QTest::qWait(500);
    QVERIFY(!guard.holdsButton());
}

// Where someone works on the computer, it goes on as it was.
void LockTest::neverInDevelopment()
{
    FakeSystem system({u"lock"_s, u"power"_s});
    ScreenLock lock(m_bus);
    const SleepGuard guard(m_bus, false, lock);
    QTRY_VERIFY(lock.isAvailable());
    system.tell({u"power"_s, u"sleep"_s});
    QVERIFY(system.read(500).isEmpty());
    QVERIFY(!guard.holdsButton());
}

void LockTest::preferences()
{
    {
        LockPreferences preferences(config());
        QCOMPARE(preferences.clock(), u"center"_s);
        QCOMPARE(preferences.notices(), u"app"_s);
        QVERIFY(!preferences.showsAgenda() && !preferences.showsMedia());
        QCOMPARE(preferences.minutes(), 15);
        const QSignalSpy changed(&preferences, &LockPreferences::changed);
        preferences.setClock(u"hands"_s);
        preferences.setWallpaper(u"dunas"_s);
        preferences.setBlur(12);
        preferences.setNotices(u"none"_s);
        preferences.setAgenda(true);
        preferences.setMedia(true);
        preferences.setMinutes(0);
        QCOMPARE(changed.count(), 7);
        // Nothing that the page would never ask for.
        preferences.setClock(u"sundial"_s);
        preferences.setNotices(u"some"_s);
        QCOMPARE(preferences.clock(), u"hands"_s);
        QCOMPARE(preferences.notices(), u"none"_s);
    }
    const LockPreferences again(config());
    QCOMPARE(again.clock(), u"hands"_s);
    QCOMPARE(again.wallpaper(), u"dunas"_s);
    QCOMPARE(again.blur(), 12);
    QCOMPARE(again.notices(), u"none"_s);
    QVERIFY(again.showsAgenda() && again.showsMedia());
    QCOMPARE(again.minutes(), 0);
}

void LockTest::damagedPreferences()
{
    QFile file(m_folder->filePath(u"orlarc"_s));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("[Lock]\nClock=sundial\nBlur=900\nNotices=everything\nAgenda=perhaps\nMinutes=-4\n");
    file.close();
    const LockPreferences preferences(config());
    QCOMPARE(preferences.clock(), u"center"_s);
    QCOMPARE(preferences.blur(), 0);
    // Never more than what the person could have chosen.
    QCOMPARE(preferences.notices(), u"app"_s);
    QVERIFY(!preferences.showsAgenda());
    QCOMPARE(preferences.minutes(), 15);
}

QTEST_GUILESS_MAIN(LockTest)

#include "tst_lock.moc"
