#include "night_light.h"
#include "time_zone.h"

#include <KSharedConfig>

#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
KSharedConfig::Ptr emptyConfig()
{
    return KSharedConfig::openConfig(QString(), KConfig::SimpleConfig);
}

QDateTime at(int hour, int minute = 0)
{
    return {QDate(2026, 12, 23), QTime(hour, minute)};
}
} // namespace

class NightLightTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void hours_data();
    void hours();
    void nextChange();
    void followsTheClock();
    void toggles();
    void refusesDamage();
    void reachesTheCompositor();
    void anotherZone();
    void ownPlaceOfTheCompositor();
};

void NightLightTest::hours_data()
{
    QTest::addColumn<QTime>("from");
    QTest::addColumn<QTime>("to");
    QTest::addColumn<QTime>("moment");
    QTest::addColumn<bool>("active");
    QTest::newRow("before the evening") << QTime(18, 0) << QTime(6, 0) << QTime(17, 59) << false;
    QTest::newRow("the evening") << QTime(18, 0) << QTime(6, 0) << QTime(18, 0) << true;
    QTest::newRow("midnight") << QTime(18, 0) << QTime(6, 0) << QTime(0, 0) << true;
    QTest::newRow("the morning") << QTime(18, 0) << QTime(6, 0) << QTime(6, 0) << false;
    QTest::newRow("inside of a day") << QTime(1, 30) << QTime(5, 0) << QTime(4, 59) << true;
    QTest::newRow("outside of a day") << QTime(1, 30) << QTime(5, 0) << QTime(23, 0) << false;
    QTest::newRow("no time at all") << QTime(9, 0) << QTime(9, 0) << QTime(9, 0) << false;
}

void NightLightTest::hours()
{
    QFETCH(const QTime, from);
    QFETCH(const QTime, to);
    QFETCH(const QTime, moment);
    QFETCH(const bool, active);
    NightPreferences preferences{.scheduled = true, .from = from, .to = to};
    QCOMPARE(preferences.isActive(moment), active);
    preferences.scheduled = false;
    QVERIFY(!preferences.isActive(moment));
    preferences.now = true;
    QVERIFY(preferences.isActive(moment));
}

void NightLightTest::nextChange()
{
    NightPreferences preferences{.scheduled = true};
    QCOMPARE(preferences.nextChange(at(12)), at(18));
    QCOMPARE(preferences.nextChange(at(18)), at(6).addDays(1));
    QCOMPARE(preferences.nextChange(at(23, 30)), at(6).addDays(1));
    QCOMPARE(preferences.nextChange(at(0, 10)), at(6));
    preferences.now = true;
    QVERIFY(!preferences.nextChange(at(12)).isValid());
    QVERIFY(!NightPreferences{}.nextChange(at(12)).isValid());
}

void NightLightTest::followsTheClock()
{
    QDateTime now = at(17, 59);
    NightLight light(emptyConfig(), nullptr, [&now] { return now; });
    QSignalSpy changes(&light, &NightLight::changed);
    light.setScheduled(true);
    QVERIFY(!light.isActive());
    changes.clear();
    now = at(18);
    light.look();
    QVERIFY(light.isActive());
    QCOMPARE(changes.count(), 1);
    light.look();
    QCOMPARE(changes.count(), 1);
    light.setFrom(u"20:30"_s);
    QVERIFY(!light.isActive());
    now = at(20, 30);
    light.look();
    QVERIFY(light.isActive());
}

void NightLightTest::toggles()
{
    NightLight light(emptyConfig(), nullptr, [] { return at(20); });
    light.toggle();
    QVERIFY(light.isActive() && light.isNow());
    light.toggle();
    QVERIFY(!light.isActive());
    light.setScheduled(true);
    QVERIFY(light.isActive() && !light.isNow());
    light.toggle();
    QVERIFY(!light.isActive() && !light.isScheduled() && !light.isNow());
    QCOMPARE(light.temperature(), 4475);
    light.setWarmth(100);
    QCOMPARE(light.temperature(), 2000);
}

void NightLightTest::refusesDamage()
{
    const KSharedConfig::Ptr config = emptyConfig();
    KConfigGroup group = config->group(u"NightLight"_s);
    group.writeEntry("From", u"25:00"_s);
    group.writeEntry("To", u"six"_s);
    group.writeEntry("Warmth", u"5"_s);
    group.writeEntry("Now", u"yes"_s);
    QCOMPARE(NightPreferences::read(group), NightPreferences{});
    NightLight light(config);
    light.setFrom(u"25:00"_s);
    light.setTo(u""_s);
    QCOMPARE(light.from(), u"18:00"_s);
    QCOMPARE(light.to(), u"06:00"_s);
    // As a person writes it.
    light.setFrom(u"7:30"_s);
    light.setTo(u"8h"_s);
    QCOMPARE(light.from(), u"07:30"_s);
    QCOMPARE(light.to(), u"08:00"_s);
    QSignalSpy failures(&light, &NightLight::saveFailed);
    light.setWarmth(101);
    QCOMPARE(light.warmth(), 45);
    QCOMPARE(failures.count(), 1);
}

void NightLightTest::reachesTheCompositor()
{
    QTemporaryDir directory;
    qputenv("XDG_CONFIG_HOME", directory.path().toUtf8());
    const auto stored = [&directory](const char *key) {
        const KConfig config(directory.path() + u"/kwinrc"_s, KConfig::SimpleConfig);
        return config.group(u"NightColor"_s).readEntry(key, QString());
    };
    NightLightKeeper keeper;
    keeper.setProperty("active", true);
    QCOMPARE(stored("Active"), u"true"_s);
    QCOMPARE(stored("Mode"), u"Constant"_s);
    QCOMPARE(stored("NightTemperature"), u"4475"_s);
    keeper.setProperty("temperature", 3000);
    QCOMPARE(stored("NightTemperature"), u"3000"_s);
    keeper.setProperty("active", false);
    QCOMPARE(stored("Active"), u"false"_s);
    // The session before ended at night. Now nothing is different from what a new one begins with.
    keeper.setProperty("active", true);
    keeper.setProperty("temperature", 4475);
    QCOMPARE(stored("Active"), u"true"_s);
    const NightLightKeeper next;
    QTRY_COMPARE(stored("Active"), u"false"_s);
}

// Somebody travels with the session open.
void NightLightTest::anotherZone()
{
    QDateTime now(QDate(2026, 12, 27), QTime(16, 0));
    NightLight light(emptyConfig(), nullptr, [&now] { return now; });
    light.setScheduled(true);
    QVERIFY(!light.isActive());
    now = QDateTime(QDate(2026, 12, 28), QTime(4, 0));
    Q_EMIT TimeZone::ofThisComputer().changed();
    QVERIFY(light.isActive());
}

void NightLightTest::ownPlaceOfTheCompositor()
{
    const QTemporaryDir person;
    const QTemporaryDir compositor;
    qputenv("XDG_CONFIG_HOME", person.path().toUtf8());
    qputenv("ORLA_COMPOSITOR_CONFIG", compositor.path().toUtf8());
    {
        NightLightKeeper keeper;
        keeper.setProperty("active", true);
    }
    qunsetenv("ORLA_COMPOSITOR_CONFIG");
    const KConfig config(compositor.path() + u"/kwinrc"_s, KConfig::SimpleConfig);
    QCOMPARE(config.group(u"NightColor"_s).readEntry("Active"), u"true"_s);
    // The one of the person may belong to Plasma.
    QVERIFY(!QFile::exists(person.path() + u"/kwinrc"_s));
}

QTEST_GUILESS_MAIN(NightLightTest)
#include "tst_night_light.moc"
