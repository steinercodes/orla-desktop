#include "event_file.h"

#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0032, R3 and R4: the text of the file.
class EventFileTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();

    void beginsEmpty();
    void keepsAnEvent();
    void strangeTitles_data();
    void strangeTitles();
    void changes();
    void removes();
    void putsBack();
    void unknownEvent();

    void timesOfOthers_data();
    void timesOfOthers();
    void zoneOfTheFile();
    void othersStay();
    void lengthStays();
    void colorsOfOthers();

    void damaged_data();
    void damaged();
    void keepsWhatIsRight();
};

namespace
{
QByteArray calendar(const QByteArray &events)
{
    return "BEGIN:VCALENDAR\r\nVERSION:2.0\r\nPRODID:-//Other//EN\r\n" + events + "END:VCALENDAR\r\n";
}

QByteArray oneEvent(const QByteArray &lines, const QByteArray &id = "one")
{
    return "BEGIN:VEVENT\r\nUID:" + id + "\r\nDTSTAMP:20261201T000000Z\r\nSUMMARY:Reunião\r\n" + lines +
           "\r\nEND:VEVENT\r\n";
}

EventFile again(const EventFile &file)
{
    return EventFile(file.text());
}
} // namespace

void EventFileTest::initTestCase()
{
    // The zone of the tests: always three hours behind.
    qputenv("TZ", "America/Sao_Paulo");
    tzset();
}

void EventFileTest::beginsEmpty()
{
    const EventFile file;
    QVERIFY(!file.isDamaged() && file.events().isEmpty());
    QVERIFY(file.text().startsWith("BEGIN:VCALENDAR\r\n") && file.text().endsWith("END:VCALENDAR\r\n"));
    QVERIFY(file.text().contains("VERSION:2.0\r\n") && file.text().contains("PRODID:-//Orla//"));
    QVERIFY(!again(file).isDamaged());
    QVERIFY(!EventFile(" \n").isDamaged());
}

void EventFileTest::keepsAnEvent()
{
    EventFile file;
    const QString timed =
        file.add({.title = u"Café com a equipe"_s, .day = u"2026-12-22"_s, .time = u"10:30"_s, .color = u"coral"_s});
    const QString whole = file.add({.title = u"Aniversário"_s, .day = u"2027-02-28"_s, .color = u"mare"_s});
    QVERIFY(!timed.isEmpty() && timed != whole);
    const EventFile read = again(file);
    QVERIFY(!read.isDamaged());
    const QList<AgendaItem> expected{
        {.id = timed, .title = u"Café com a equipe"_s, .day = u"2026-12-22"_s, .time = u"10:30"_s, .color = u"coral"_s},
        {.id = whole, .title = u"Aniversário"_s, .day = u"2027-02-28"_s, .color = u"mare"_s}};
    QCOMPARE(read.events(), expected);
    // What the standard asks of an event.
    const QByteArray text = file.event(timed);
    QVERIFY(text.contains("DTSTART:20261222T103000\r\n") && text.contains("DTSTAMP:") && text.contains("UID:"));
    QVERIFY(file.event(whole).contains("DTSTART;VALUE=DATE:20270228\r\n"));
}

void EventFileTest::strangeTitles_data()
{
    QTest::addColumn<QString>("title");
    QTest::newRow("signs") << u"a, b; c\\ d: \"e\" = 1"_s;
    QTest::newRow("a line of the format") << u"END:VEVENT BEGIN:VEVENT"_s;
    QTest::newRow("long") << u"Reunião às três ação "_s.repeated(9).trimmed();
    QTest::newRow("another alphabet") << u"会議 🎂 اجتماع"_s;
    QTest::newRow("backslash n") << u"\\n"_s;
}

void EventFileTest::strangeTitles()
{
    QFETCH(QString, title);
    EventFile file;
    file.add({.title = title, .day = u"2026-12-22"_s, .color = u"mare"_s});
    const EventFile read = again(file);
    QVERIFY(!read.isDamaged());
    QCOMPARE(read.events().size(), 1);
    QCOMPARE(read.events().first().title, title);
}

void EventFileTest::changes()
{
    EventFile file;
    AgendaItem item{.title = u"Um"_s, .day = u"2026-12-22"_s, .time = u"10:30"_s, .color = u"mare"_s};
    item.id = file.add(item);
    for (const AgendaItem &next : {AgendaItem{item.id, u"Dois"_s, u"2026-12-22"_s, u"10:30"_s, u"mare"_s},
                                   AgendaItem{item.id, u"Dois"_s, u"2027-01-05"_s, {}, u"mare"_s},
                                   AgendaItem{item.id, u"Dois"_s, u"2027-01-05"_s, u"00:00"_s, u"ameixa"_s}}) {
        QVERIFY(file.change(next));
        QCOMPARE(again(file).events(), QList{next});
    }
    QCOMPARE(file.text().count("BEGIN:VEVENT"), 1);
    for (const char *once : {"SUMMARY", "DTSTART", "X-ORLA-COLOR", "DTSTAMP", "LAST-MODIFIED"}) {
        QCOMPARE(file.text().count(once), 1);
    }
}

void EventFileTest::removes()
{
    EventFile file;
    const QString one = file.add({.title = u"Um"_s, .day = u"2026-12-22"_s, .color = u"mare"_s});
    const QString two = file.add({.title = u"Dois"_s, .day = u"2026-12-22"_s, .color = u"mare"_s});
    QVERIFY(file.remove(one));
    QVERIFY(!file.remove(one));
    QCOMPARE(again(file).events().size(), 1);
    QCOMPARE(again(file).events().first().id, two);
}

void EventFileTest::putsBack()
{
    EventFile file(calendar(oneEvent("DTSTART:20261222T100000\r\nLOCATION:Sala 2")));
    const QByteArray before = file.event(u"one"_s);
    QVERIFY(before.contains("Sala 2"));
    QVERIFY(file.remove(u"one"_s) && file.put(u"one"_s, before));
    QCOMPARE(file.event(u"one"_s), before);
    // In the place of what is there now, and nothing for nothing.
    QVERIFY(file.put(u"one"_s, before));
    QCOMPARE(file.events().size(), 1);
    QVERIFY(file.put(u"one"_s, {}));
    QVERIFY(file.events().isEmpty());
}

void EventFileTest::unknownEvent()
{
    EventFile file;
    QVERIFY(!file.change({.id = u"nobody"_s, .title = u"Um"_s, .day = u"2026-12-22"_s, .color = u"mare"_s}));
    QVERIFY(file.event(u"nobody"_s).isEmpty());
}

void EventFileTest::timesOfOthers_data()
{
    QTest::addColumn<QByteArray>("line");
    QTest::addColumn<QString>("day");
    QTest::addColumn<QString>("time");
    QTest::newRow("floating") << QByteArray("DTSTART:20261222T100000") << u"2026-12-22"_s << u"10:00"_s;
    QTest::newRow("whole day") << QByteArray("DTSTART;VALUE=DATE:20261222") << u"2026-12-22"_s << QString();
    QTest::newRow("UTC, the day before") << QByteArray("DTSTART:20261222T013000Z") << u"2026-12-21"_s << u"22:30"_s;
    QTest::newRow("with a zone") << QByteArray("DTSTART;TZID=Europe/Lisbon:20261222T100000") << u"2026-12-22"_s
                                 << u"07:00"_s;
    QTest::newRow("in summer") << QByteArray("DTSTART;TZID=Europe/Lisbon:20260722T100000") << u"2026-07-22"_s
                               << u"06:00"_s;
    QTest::newRow("a zone that nobody knows")
        << QByteArray("DTSTART;TZID=Nowhere:20261222T100000") << u"2026-12-22"_s << u"10:00"_s;
}

void EventFileTest::timesOfOthers()
{
    QFETCH(QByteArray, line);
    QFETCH(QString, day);
    QFETCH(QString, time);
    EventFile file(calendar(oneEvent(line)));
    QVERIFY(!file.isDamaged());
    QCOMPARE(file.events().size(), 1);
    AgendaItem item = file.events().first();
    QCOMPARE(item.day, day);
    QCOMPARE(item.time, time);
    QCOMPARE(item.title, u"Reunião"_s);
    // Another name does not touch its time.
    item.title = u"Outra"_s;
    QVERIFY(file.change(item));
    QVERIFY2(file.text().contains(line + "\r\n"), file.text().constData());
}

void EventFileTest::zoneOfTheFile()
{
    const QByteArray zone =
        "BEGIN:VTIMEZONE\r\nTZID:Casa\r\nBEGIN:STANDARD\r\nDTSTART:19700101T000000\r\nTZOFFSETFROM:+0200\r\n"
        "TZOFFSETTO:+0200\r\nEND:STANDARD\r\nEND:VTIMEZONE\r\n";
    const EventFile file(calendar(zone + oneEvent("DTSTART;TZID=Casa:20261222T100000")));
    QCOMPARE(file.events().size(), 1);
    QCOMPARE(file.events().first().time, u"05:00"_s);
}

// What Orla does not show is still there after a change.
void EventFileTest::othersStay()
{
    const QByteArray repeated = oneEvent("DTSTART:20261222T100000\r\nRRULE:FREQ=WEEKLY;COUNT=5", "weekly");
    const QByteArray task =
        "BEGIN:VTODO\r\nUID:task\r\nDTSTAMP:20261201T000000Z\r\nSUMMARY:Comprar pão\r\nEND:VTODO\r\n";
    EventFile file(calendar(repeated + task + oneEvent("DTSTART:20261223T100000\r\nX-OTHER:sim\r\nLOCATION:Sala 2")));
    QVERIFY(!file.isDamaged());
    QCOMPARE(file.events().size(), 1);
    QVERIFY(!file.remove(u"weekly"_s));
    AgendaItem item = file.events().first();
    item.title = u"Outra"_s;
    item.day = u"2026-12-24"_s;
    QVERIFY(file.change(item));
    const QByteArray text = file.text();
    for (const char *kept : {"RRULE:FREQ=WEEKLY;COUNT=5", "BEGIN:VTODO", "Comprar pão", "X-OTHER:sim",
                             "LOCATION:Sala 2", "PRODID:-//Other//EN"}) {
        QVERIFY2(text.contains(kept), kept);
    }
    QVERIFY(text.contains("DTSTART:20261224T100000"));
}

void EventFileTest::lengthStays()
{
    EventFile file(calendar(oneEvent("DTSTART:20261222T100000\r\nDTEND:20261222T113000")));
    AgendaItem item = file.events().first();
    item.day = u"2026-12-24"_s;
    QVERIFY(file.change(item));
    QVERIFY2(file.text().contains("DURATION:PT5400S"), file.text().constData());
    QVERIFY(!file.text().contains("DTEND"));
}

void EventFileTest::colorsOfOthers()
{
    QCOMPARE(EventFile(calendar(oneEvent("DTSTART:20261222T100000"))).events().first().color, u"mare"_s);
    QCOMPARE(
        EventFile(calendar(oneEvent("DTSTART:20261222T100000\r\nX-ORLA-COLOR:url(http://x)"))).events().first().color,
        u"mare"_s);
    QCOMPARE(EventFile(calendar(oneEvent("DTSTART:20261222T100000\r\nX-ORLA-COLOR:sol"))).events().first().color,
             u"sol"_s);
}

void EventFileTest::damaged_data()
{
    QTest::addColumn<QByteArray>("text");
    const QByteArray whole = calendar(oneEvent("DTSTART:20261222T100000"));
    QTest::newRow("another format") << QByteArray("{\"events\": []}");
    QTest::newRow("bytes") << QByteArray("\x00\xff\x01\x02 BEGIN", 10);
    QTest::newRow("cut") << whole.first(whole.size() - 30);
    QTest::newRow("cut inside an event") << whole.first(whole.indexOf("SUMMARY"));
    QTest::newRow("only an event") << oneEvent("DTSTART:20261222T100000");
    QTest::newRow("a line that means nothing") << calendar(oneEvent("DTSTART:20261222T100000\r\nisto não é uma linha"));
    QTest::newRow("a wrong day") << calendar(oneEvent("DTSTART:ontem"));
    QTest::newRow("a zero in the middle")
        << calendar(oneEvent(QByteArray("DTSTART:20261222T100000\r\nLOCATION:a\0b", 37)));
}

void EventFileTest::damaged()
{
    QFETCH(QByteArray, text);
    EventFile file(text);
    QVERIFY(file.isDamaged());
    // What comes next is a right file again.
    file.add({.title = u"Um"_s, .day = u"2026-12-22"_s, .color = u"mare"_s});
    QVERIFY2(!again(file).isDamaged(), file.text().constData());
}

void EventFileTest::keepsWhatIsRight()
{
    const EventFile file(calendar(oneEvent("DTSTART:ontem", "wrong") + oneEvent("DTSTART:20261222T100000", "right")));
    QVERIFY(file.isDamaged());
    QCOMPARE(file.events().size(), 1);
    QCOMPARE(file.events().first().id, u"right"_s);
}

QTEST_GUILESS_MAIN(EventFileTest)
#include "tst_event_file.moc"
