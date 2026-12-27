#include "appearance_settings.h"
#include "battery.h"
#include "fake_system.h"
#include "power_actions.h"
#include "power_mode.h"
#include "power_preferences.h"

#include <QtTest>

#include <memory>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0019, with an invented UPower, power-profiles-daemon and logind.
class PowerTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void readsTheBattery();
    void withoutABattery();
    void withoutTheService();
    void changesTheMode();
    void followsAnotherProgram();
    void refusedMode();
    void modeWithoutTheService();
    void actions();
    void impossibleActions();
    void refusedAction();
    void findsWhatBlocks();
    void neverInDevelopment();
    void allowed_data();
    void allowed();
    void preferences();
    void damagedPreferences();

private:
    [[nodiscard]] KSharedConfig::Ptr config() const
    {
        return KSharedConfig::openConfig(m_folder->filePath(u"orlarc"_s), KConfig::SimpleConfig);
    }

    std::unique_ptr<QTemporaryDir> m_folder;
    QDBusConnection m_bus = QDBusConnection::sessionBus(); // Private to this test.
};

void PowerTest::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
}

void PowerTest::readsTheBattery()
{
    FakeSystem system({u"power"_s});
    const Battery battery(m_bus);
    QTRY_VERIFY(battery.isPresent());
    QCOMPARE(battery.percent(), 86);
    QVERIFY(!battery.isCharging());
    QCOMPARE(battery.minutes(), 0);

    const QSignalSpy changed(&battery, &Battery::changed);
    system.tell({u"power"_s, u"battery"_s, u"discharging"_s, u"61.6"_s, u"150"_s});
    QTRY_COMPARE(battery.percent(), 62);
    QCOMPARE(battery.minutes(), 150);
    QCOMPARE(changed.count(), 1);
    system.tell({u"power"_s, u"battery"_s, u"charging"_s, u"62"_s, u"40"_s});
    QTRY_VERIFY(battery.isCharging());
    QCOMPARE(battery.minutes(), 40);
    QVERIFY(!battery.isFull());
    // The first guess of some batteries.
    system.tell({u"power"_s, u"battery"_s, u"charging"_s, u"62"_s, u"9000"_s});
    QTRY_COMPARE(battery.minutes(), 0);
    system.tell({u"power"_s, u"battery"_s, u"full"_s, u"100"_s});
    QTRY_VERIFY(battery.isFull());
    QVERIFY(battery.isCharging());
    // Plugged, and it waits below a limit that protects it.
    system.tell({u"power"_s, u"battery"_s, u"waiting"_s, u"80"_s});
    QTRY_VERIFY(!battery.isFull());
    QVERIFY(battery.isCharging());

    system.tell({u"power"_s, u"stop"_s});
    QTRY_VERIFY(!battery.isPresent());
    system.tell({u"power"_s, u"start"_s});
    QTRY_VERIFY(battery.isPresent());
}

void PowerTest::withoutABattery()
{
    FakeSystem system({u"plugged"_s});
    const Battery battery(m_bus);
    // The other service of the same program has answered by then.
    const PowerActions actions(m_bus, true);
    QTRY_VERIFY(actions.canTurnOff());
    QVERIFY(!battery.isPresent());
    QCOMPARE(battery.percent(), 0);
}

void PowerTest::withoutTheService()
{
    const Battery battery(m_bus);
    const PowerActions actions(m_bus, true);
    QTest::qWait(300);
    QVERIFY(!battery.isPresent());
    QVERIFY(!actions.canSuspend() && !actions.canRestart() && !actions.canTurnOff());
}

void PowerTest::changesTheMode()
{
    FakeSystem system({u"power"_s});
    AppearanceSettings appearance(config());
    PowerMode mode(m_bus, &appearance);
    QTRY_VERIFY(mode.isAvailable());
    QCOMPARE(mode.mode(), u"balanced"_s);
    QCOMPARE(mode.modes(), QStringList({u"balanced"_s, u"saver"_s, u"performance"_s}));
    mode.setMode(u"saver"_s);
    QCOMPARE(system.next(u"profile"_s).at(2), u"power-saver"_s);
    QTRY_COMPARE(mode.mode(), u"saver"_s);
    QVERIFY(appearance.powerSaving());
    mode.setMode(u"performance"_s);
    QTRY_COMPARE(mode.mode(), u"performance"_s);
    QVERIFY(!appearance.powerSaving());
    mode.setMode(u"fastest"_s);
    QCOMPARE(system.next(u"profile"_s).at(2), u"performance"_s);
    QVERIFY(system.read(200).isEmpty());
}

void PowerTest::followsAnotherProgram()
{
    FakeSystem system({u"power"_s});
    AppearanceSettings appearance(config());
    const PowerMode mode(m_bus, &appearance);
    QTRY_VERIFY(mode.isAvailable());
    system.tell({u"power"_s, u"profile"_s, u"power-saver"_s});
    QTRY_COMPARE(mode.mode(), u"saver"_s);
    QVERIFY(appearance.powerSaving());
    // One that Orla does not know.
    system.tell({u"power"_s, u"profile"_s, u"quiet"_s});
    QTRY_COMPARE(mode.mode(), u"balanced"_s);
    QVERIFY(!appearance.powerSaving());
}

void PowerTest::refusedMode()
{
    FakeSystem system({u"power"_s});
    AppearanceSettings appearance(config());
    PowerMode mode(m_bus, &appearance);
    QTRY_VERIFY(mode.isAvailable());
    system.tell({u"power"_s, u"refuse"_s});
    QSignalSpy refused(&mode, &PowerMode::refused);
    mode.setMode(u"saver"_s);
    QVERIFY(refused.wait());
    QCOMPARE(mode.mode(), u"balanced"_s);
    QVERIFY(!appearance.powerSaving());
}

void PowerTest::modeWithoutTheService()
{
    AppearanceSettings appearance(config());
    PowerMode mode(m_bus, &appearance);
    QCOMPARE(mode.modes(), QStringList({u"balanced"_s, u"saver"_s}));
    mode.setMode(u"saver"_s);
    QCOMPARE(mode.mode(), u"saver"_s);
    QVERIFY(appearance.powerSaving());
    mode.setMode(u"performance"_s);
    QCOMPARE(mode.mode(), u"saver"_s);
}

void PowerTest::actions()
{
    FakeSystem system({u"power"_s});
    PowerActions actions(m_bus, true);
    QTRY_VERIFY(actions.canSuspend() && actions.canRestart() && actions.canTurnOff());
    QSignalSpy accepted(&actions, &PowerActions::accepted);
    for (const auto &[action, order] :
         {std::pair(PowerActions::Suspend, u"suspend"_s), std::pair(PowerActions::Restart, u"restart"_s),
          std::pair(PowerActions::TurnOff, u"turn-off"_s)}) {
        actions.run(action);
        QCOMPARE(system.read().at(1), order);
        QTRY_COMPARE(accepted.count(), 1);
        QCOMPARE(accepted.takeFirst().first().value<PowerActions::Action>(), action);
    }
}

void PowerTest::impossibleActions()
{
    FakeSystem system({u"power"_s});
    system.tell({u"power"_s, u"can"_s, u"suspend"_s, u"na"_s});
    system.tell({u"power"_s, u"can"_s, u"restart"_s, u"no"_s});
    system.tell({u"power"_s, u"can"_s, u"turn-off"_s, u"challenge"_s});
    PowerActions actions(m_bus, true);
    QTRY_VERIFY(actions.canTurnOff());
    QVERIFY(!actions.canSuspend() && !actions.canRestart());
    const QSignalSpy refused(&actions, &PowerActions::refused);
    actions.run(PowerActions::Suspend);
    actions.look(PowerActions::Restart);
    QCOMPARE(refused.count(), 2);
    QVERIFY(system.read(200).isEmpty());
}

void PowerTest::refusedAction()
{
    FakeSystem system({u"power"_s});
    PowerActions actions(m_bus, true);
    QTRY_VERIFY(actions.canTurnOff());
    system.tell({u"power"_s, u"refuse"_s});
    QSignalSpy refused(&actions, &PowerActions::refused);
    QTest::ignoreMessage(QtWarningMsg, "The computer did not accept it: \"org.freedesktop.DBus.Error.AccessDenied\"");
    actions.run(PowerActions::TurnOff);
    QVERIFY(refused.wait());
}

void PowerTest::findsWhatBlocks()
{
    FakeSystem system({u"power"_s});
    PowerActions actions(m_bus, true);
    QTRY_VERIFY(actions.canTurnOff());
    QSignalSpy found(&actions, &PowerActions::blocksFound);
    const auto look = [&](PowerActions::Action action) {
        actions.look(action);
        return found.wait() ? found.takeFirst().at(1).value<QList<PowerBlock>>() : QList<PowerBlock>{{}, {}, {}};
    };
    // Those that only ask for a moment do not count.
    QCOMPARE(look(PowerActions::Suspend), QList<PowerBlock>());
    system.tell({u"power"_s, u"block"_s, u"shutdown:idle"_s, u"Pacman"_s, u"Updating   <b>packages</b> "_s});
    system.tell({u"power"_s, u"block"_s, u"sleep"_s, u"Backup"_s, QString(500, u'x')});
    const QList<PowerBlock> ofTurningOff{{.who = u"Pacman"_s, .why = u"Updating <b>packages</b>"_s}};
    const QList<PowerBlock> ofSuspending{{.who = u"Backup"_s, .why = QString(120, u'x')}};
    QTRY_COMPARE(look(PowerActions::TurnOff), ofTurningOff);
    QCOMPARE(look(PowerActions::Suspend), ofSuspending);
}

// The computer where someone works has the real services on its bus.
void PowerTest::neverInDevelopment()
{
    FakeSystem system({u"power"_s});
    PowerActions actions(m_bus, false);
    const PowerActions others(m_bus, true);
    QTRY_VERIFY(others.canTurnOff());
    QVERIFY(!actions.canSuspend() && !actions.canRestart() && !actions.canTurnOff());
    const QSignalSpy refused(&actions, &PowerActions::refused);
    for (const auto action : {PowerActions::Suspend, PowerActions::Restart, PowerActions::TurnOff}) {
        actions.look(action);
        actions.run(action);
    }
    QCOMPARE(refused.count(), 6);
    QVERIFY(system.read(300).isEmpty());
}

void PowerTest::allowed_data()
{
    QTest::addColumn<QByteArray>("mode");
    QTest::addColumn<QByteArray>("bus");
    QTest::addColumn<QByteArray>("desktop");
    QTest::addColumn<bool>("expected");
    QTest::newRow("installed") << QByteArray() << QByteArray() << QByteArray("Orla") << true;
    QTest::newRow("invented") << QByteArray("mock") << QByteArray("unix:path=/x") << QByteArray("OrlaDev") << true;
    QTest::newRow("invented without a bus") << QByteArray("mock") << QByteArray() << QByteArray("OrlaDev") << false;
    QTest::newRow("those of the computer") << QByteArray("host") << QByteArray() << QByteArray("OrlaDev") << false;
    QTest::newRow("another desktop") << QByteArray() << QByteArray() << QByteArray("GNOME") << false;
    QTest::newRow("nothing") << QByteArray() << QByteArray() << QByteArray() << false;
}

void PowerTest::allowed()
{
    const std::array names{"ORLA_SERVICE_MODE", "DBUS_SYSTEM_BUS_ADDRESS", "XDG_CURRENT_DESKTOP"};
    const std::array columns{"mode", "bus", "desktop"};
    const QProcessEnvironment before = QProcessEnvironment::systemEnvironment();
    for (std::size_t i = 0; i < names.size(); ++i) {
        const QByteArray value = *static_cast<QByteArray *>(QTest::qData(columns[i], qMetaTypeId<QByteArray>()));
        value.isEmpty() ? qunsetenv(names[i]) : qputenv(names[i], value);
    }
    const bool result = PowerActions::isAllowed();
    for (const char *name : names) {
        before.contains(QLatin1StringView(name)) ? qputenv(name, before.value(QLatin1StringView(name)).toUtf8())
                                                 : qunsetenv(name);
    }
    QFETCH(bool, expected);
    QCOMPARE(result, expected);
}

void PowerTest::preferences()
{
    PowerPreferences preferences(config());
    QCOMPARE(preferences.screenOff(), 10);
    QVERIFY(!preferences.showsPercent());
    const QSignalSpy changed(&preferences, &PowerPreferences::changed);
    preferences.setScreenOff(0);
    preferences.setShowPercent(true);
    preferences.setScreenOff(0);
    QCOMPARE(changed.count(), 2);
    const PowerPreferences again(config());
    QCOMPARE(again.screenOff(), 0);
    QVERIFY(again.showsPercent());
    preferences.setScreenOff(-5);
    QCOMPARE(preferences.screenOff(), 0);
}

void PowerTest::damagedPreferences()
{
    QFile file(m_folder->filePath(u"orlarc"_s));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("[Power]\nScreenOff=soon\nShowPercent=true\n");
    file.close();
    const PowerPreferences preferences(config());
    QCOMPARE(preferences.screenOff(), 10);
    QVERIFY(preferences.showsPercent());
}

QTEST_GUILESS_MAIN(PowerTest)

#include "tst_power.moc"
