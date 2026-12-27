#include "appearance_settings.h"
#include "city_names.h"
#include "world_clock.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QTimeZone>
#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
constexpr auto lisbon = "Europe/Lisbon"_L1;

QDateTime at(const QString &moment, const char *zone)
{
    return {QDate::fromString(moment.first(10), Qt::ISODate), QTime::fromString(moment.sliced(11), u"HH:mm"_s),
            QTimeZone(zone)};
}
} // namespace

// Spec 0031, R2, R3 and R10. The computer of these tests is in São Paulo.
class WorldClockTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();

    void names_data();
    void names();
    void allNames();
    void differences_data();
    void differences();

    void beginsAsTheDesign();
    void offers();
    void addsAndRemoves();
    void noneIsAChoice();
    void damaged();
    void otherWindow();
    void finds_data();
    void finds();
    void followsTheHours();
    void followsTheZone();

private:
    [[nodiscard]] static QStringList names(const QList<City> &cities)
    {
        QStringList names;
        for (const City &city : cities) {
            names.append(city.name);
        }
        return names;
    }
    void write(const QByteArray &text) const
    {
        {
            QFile file(m_folder.filePath(u"orlarc"_s));
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(text);
        }
        AppearanceSettings::openConfig()->reparseConfiguration();
    }

    QDir m_folder{qEnvironmentVariable("XDG_CONFIG_HOME")};
};

void WorldClockTest::init()
{
    qputenv("TZ", "America/Sao_Paulo");
    tzset();
    write({});
}

// As ALL in design/Relogio.dc.html.
void WorldClockTest::names_data()
{
    QTest::addColumn<QString>("city");
    QTest::addColumn<QString>("country");
    const auto row = [](const char *zone, const QString &city, const QString &country) {
        QTest::newRow(zone) << city << country;
    };
    row("America/Noronha", u"Fernando de Noronha"_s, u"Brasil"_s);
    row("America/Manaus", u"Manaus"_s, u"Brasil"_s);
    row("America/Rio_Branco", u"Rio Branco"_s, u"Brasil"_s);
    row("America/Sao_Paulo", u"São Paulo"_s, u"Brasil"_s);
    row("America/Argentina/Buenos_Aires", u"Buenos Aires"_s, u"Argentina"_s);
    row("America/New_York", u"Nova York"_s, u"Estados Unidos"_s);
    row("America/Los_Angeles", u"Los Angeles"_s, u"Estados Unidos"_s);
    row("Europe/Lisbon", u"Lisboa"_s, u"Portugal"_s);
    row("Europe/London", u"Londres"_s, u"Reino Unido"_s);
    row("Europe/Paris", u"Paris"_s, u"França"_s);
    row("Africa/Luanda", u"Luanda"_s, u"Angola"_s);
    row("Asia/Dubai", u"Dubai"_s, u"Emirados Árabes Unidos"_s);
    row("Asia/Tokyo", u"Tóquio"_s, u"Japão"_s);
    row("Australia/Sydney", u"Sydney"_s, u"Austrália"_s);
}

void WorldClockTest::names()
{
    QFETCH(const QString, city);
    QFETCH(const QString, country);
    const NamedZone zone = namedZone(QString::fromLatin1(QTest::currentDataTag()));
    QCOMPARE(zone.city, city);
    QCOMPARE(zone.country, country);
}

void WorldClockTest::allNames()
{
    const QList<NamedZone> &zones = namedZones();
    QVERIFY2(zones.size() > 350, qPrintable(QString::number(zones.size())));
    QSet<QString> ids;
    for (const NamedZone &zone : zones) {
        QVERIFY2(!zone.city.isEmpty() && !zone.country.isEmpty(), qPrintable(zone.id));
        QVERIFY2(QTimeZone(zone.id.toLatin1()).isValid(), qPrintable(zone.id));
        QVERIFY2(!ids.contains(zone.id), qPrintable(zone.id));
        ids.insert(zone.id);
    }
    QVERIFY(namedZone(u"Nowhere/Land"_s).id.isEmpty());
}

void WorldClockTest::differences_data()
{
    QTest::addColumn<QDateTime>("here");
    QTest::addColumn<QString>("zone");
    QTest::addColumn<QString>("text");
    constexpr auto saoPaulo = "America/Sao_Paulo";
    const QDateTime morning = at(u"2026-12-22 09:41"_s, saoPaulo);
    const QDateTime night = at(u"2026-12-22 22:00"_s, saoPaulo);
    QTest::newRow("same time") << morning << u"America/Argentina/Buenos_Aires"_s << u"Same time"_s;
    QTest::newRow("later") << morning << u"Europe/Lisbon"_s << u"+3 h"_s;
    QTest::newRow("later, in the summer there")
        << at(u"2026-07-01 09:41"_s, saoPaulo) << u"Europe/Lisbon"_s << u"+4 h"_s;
    QTest::newRow("earlier") << morning << u"America/Manaus"_s << u"−1 h"_s;
    QTest::newRow("tomorrow") << night << u"Asia/Tokyo"_s << u"+12 h, tomorrow"_s;
    QTest::newRow("yesterday") << at(u"2026-12-22 00:30"_s, saoPaulo) << u"America/Los_Angeles"_s
                               << u"−5 h, yesterday"_s;
    QTest::newRow("half an hour more") << morning << u"Asia/Kolkata"_s << u"+8 h 30"_s;
    QTest::newRow("three quarters") << morning << u"Asia/Kathmandu"_s << u"+8 h 45"_s;
    QTest::newRow("only half an hour") << at(u"2026-12-22 09:00"_s, "Australia/Darwin") << u"Australia/Brisbane"_s
                                       << u"+30 min"_s;
    // The night in which the summer time of Lisbon begins, at 1:00.
    QTest::newRow("before the change") << at(u"2026-03-28 21:59"_s, saoPaulo) << u"Europe/Lisbon"_s
                                       << u"+3 h, tomorrow"_s;
    QTest::newRow("after the change") << at(u"2026-03-28 22:00"_s, saoPaulo) << u"Europe/Lisbon"_s
                                      << u"+4 h, tomorrow"_s;
}

void WorldClockTest::differences()
{
    QFETCH(const QDateTime, here);
    QFETCH(const QString, zone);
    QFETCH(const QString, text);
    QCOMPARE(differenceText(here, here.toTimeZone(QTimeZone(zone.toLatin1()))), text);
}

void WorldClockTest::beginsAsTheDesign()
{
    WorldClock clock;
    clock.setNow(at(u"2026-12-22 09:41"_s, "America/Sao_Paulo"));
    QCOMPARE(names(clock.all()), QStringList({u"Fernando de Noronha"_s, u"Lisboa"_s, u"Tóquio"_s}));
    QCOMPARE(clock.all()[0].time, u"10:41"_s);
    QCOMPARE(clock.all()[1].time, u"12:41"_s);
    QCOMPARE(clock.all()[2].time, u"21:41"_s);
    QCOMPARE(clock.all()[0].difference, u"+1 h"_s);
}

void WorldClockTest::offers()
{
    WorldClock clock;
    QCOMPARE(names(clock.offered()),
             QStringList({u"Manaus"_s, u"Rio Branco"_s, u"São Paulo"_s, u"Buenos Aires"_s, u"Nova York"_s,
                          u"Los Angeles"_s, u"Londres"_s, u"Paris"_s, u"Luanda"_s, u"Dubai"_s, u"Sydney"_s}));
}

void WorldClockTest::addsAndRemoves()
{
    {
        WorldClock clock;
        QSignalSpy changed(&clock, &WorldClock::changed);
        clock.add(u"Asia/Kolkata"_s);
        clock.add(u"Asia/Kolkata"_s);
        QCOMPARE(changed.count(), 1);
        clock.remove(lisbon);
        QCOMPARE(names(clock.all()), QStringList({u"Fernando de Noronha"_s, u"Tóquio"_s, u"Calcutá"_s}));
        QVERIFY(names(clock.offered()).contains(u"Lisboa"_s));
        // Nobody can put something there that is no city.
        QSignalSpy failed(&clock, &WorldClock::saveFailed);
        clock.add(u"Nowhere/Land"_s);
        QCOMPARE(failed.count(), 1);
        QCOMPARE(clock.count(), 3);
    }
    QCOMPARE(names(WorldClock().all()), QStringList({u"Fernando de Noronha"_s, u"Tóquio"_s, u"Calcutá"_s}));
}

void WorldClockTest::noneIsAChoice()
{
    {
        WorldClock clock;
        while (clock.count() > 0) {
            clock.remove(clock.all()[0].id);
        }
    }
    AppearanceSettings::openConfig()->reparseConfiguration();
    QCOMPARE(WorldClock().count(), 0);
}

void WorldClockTest::damaged()
{
    write("[Clock]\nCities=Asia/Tokyo ../../etc/passwd Asia/Tokyo Nowhere/Land Europe/Paris\n");
    QCOMPARE(names(WorldClock().all()), QStringList({u"Tóquio"_s, u"Paris"_s}));
    QByteArray many = "[Clock]\nCities=";
    for (const NamedZone &zone : namedZones()) {
        many += zone.id.toLatin1() + ' ';
    }
    write(many + "\n");
    QCOMPARE(WorldClock().count(), 50);
}

void WorldClockTest::otherWindow()
{
    WorldClock first;
    WorldClock second;
    first.remove(lisbon);
    QTRY_COMPARE(second.count(), 2);
}

void WorldClockTest::finds_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QStringList>("first");
    QTest::newRow("without the accents") << u"sao p"_s << QStringList{u"São Paulo"_s};
    QTest::newRow("with spaces around") << u"  Paris "_s << QStringList{u"Paris"_s};
    QTest::newRow("those that begin with it first") << u"man"_s << QStringList{u"Manágua"_s, u"Manaus"_s, u"Manila"_s};
    QTest::newRow("of a country") << u"portugal"_s << QStringList{u"Açores"_s, u"Madeira"_s};
    QTest::newRow("not the ones that are there") << u"lisb"_s << QStringList{};
    QTest::newRow("nothing") << u"xyzw"_s << QStringList{};
}

void WorldClockTest::finds()
{
    QFETCH(const QString, text);
    QFETCH(const QStringList, first);
    const QStringList found = names(WorldClock().found(text));
    QVERIFY2(first.isEmpty() ? found.isEmpty() : found.first(std::min(first.size(), found.size())) == first,
             qPrintable(found.join(u", "_s)));
}

void WorldClockTest::followsTheHours()
{
    WorldClock clock;
    clock.setNow(at(u"2026-12-22 09:41"_s, "America/Sao_Paulo"));
    DesktopSettings desktop(AppearanceSettings::openConfig());
    desktop.setHours24(false);
    QTRY_COMPARE(clock.all()[2].time, u"9:41 PM"_s);
}

// Somebody travels: the clocks of the bar, of the desktop and of the lock screen are all this one.
void WorldClockTest::followsTheZone()
{
    Clock here;
    WorldClock world;
    const QString before = here.time();
    QSignalSpy changed(&here, &Clock::changed);
    qputenv("TZ", "Asia/Tokyo");
    QDBusMessage message = QDBusMessage::createSignal(u"/org/freedesktop/timedate1"_s,
                                                      u"org.freedesktop.DBus.Properties"_s, u"PropertiesChanged"_s);
    // Another service of the system is not the one of the time.
    message.setArguments({u"org.freedesktop.other"_s, QVariantMap{{u"Timezone"_s, u"Asia/Tokyo"_s}}, QStringList()});
    QVERIFY(QDBusConnection::systemBus().send(message));
    QTest::qWait(50);
    QCOMPARE(changed.count(), 0);
    message.setArguments(
        {u"org.freedesktop.timedate1"_s, QVariantMap{{u"Timezone"_s, u"Asia/Tokyo"_s}}, QStringList()});
    QVERIFY(QDBusConnection::systemBus().send(message));
    QTRY_VERIFY(changed.count() > 0);
    QVERIFY(here.time() != before);
    QCOMPARE(here.time(), QDateTime::currentDateTime().toTimeZone(QTimeZone("Asia/Tokyo")).toString(u"HH:mm"_s));
    QTRY_COMPARE(world.all()[2].difference, u"Same time"_s);
}

int main(int argc, char *argv[])
{
    const QTemporaryDir folder;
    qputenv("XDG_CONFIG_HOME", folder.path().toUtf8());
    // Never the one of this computer.
    qputenv("DBUS_SYSTEM_BUS_ADDRESS", qgetenv("DBUS_SESSION_BUS_ADDRESS"));
    const QCoreApplication app(argc, argv);
    WorldClockTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_world_clock.moc"
