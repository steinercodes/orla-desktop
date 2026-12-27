#include "day_text.h"

#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

// What a person may write in the fields of the calendar.
class DayTextTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void days_data();
    void days();
    void times_data();
    void times();
    void writes();
    void moves();
};

void DayTextTest::days_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("day");
    const auto row = [](const QString &text, const QString &day) { QTest::newRow(qPrintable(text)) << text << day; };
    row(u"24/12/2026"_s, u"2026-12-24"_s);
    row(u" 4/1/2027 "_s, u"2027-01-04"_s);
    row(u"24-12-26"_s, u"2026-12-24"_s);
    row(u"24.12.2026"_s, u"2026-12-24"_s);
    row(u"24 12 2026"_s, u"2026-12-24"_s);
    row(u"24/12"_s, u"2025-12-24"_s);
    row(u"2412"_s, u"2025-12-24"_s);
    row(u"241226"_s, u"2026-12-24"_s);
    row(u"24122026"_s, u"2026-12-24"_s);
    row(u"2026-12-24"_s, u"2026-12-24"_s);
    row(u"29/02/2028"_s, u"2028-02-29"_s);
    for (const QString &text :
         {u""_s, u"24"_s, u"31/11/2026"_s, u"29/02/2027"_s, u"12/24/2026"_s, u"24/12/202"_s, u"24/12/1899"_s,
          u"24/12/2200"_s, u"0/1/2026"_s, u"amanhã"_s, u"24/12/2026 às 10"_s, u"24/12/2026/1"_s}) {
        row(text, {});
    }
}

void DayTextTest::days()
{
    QFETCH(QString, text);
    QFETCH(QString, day);
    QCOMPARE(DayText::readDay(text, u"2025-06-01"_s), day);
}

void DayTextTest::times_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("time");
    const auto row = [](const QString &text, const QString &time) { QTest::newRow(qPrintable(text)) << text << time; };
    for (const QString &text :
         {u"15:30"_s, u"1530"_s, u"15h30"_s, u"15H30"_s, u"15.30"_s, u"3:30 pm"_s, u"3:30PM"_s, u" 15 h 30 min "_s}) {
        row(text, u"15:30"_s);
    }
    row(u"9"_s, u"09:00"_s);
    row(u"9h"_s, u"09:00"_s);
    row(u"930"_s, u"09:30"_s);
    row(u"0:05"_s, u"00:05"_s);
    row(u"12 am"_s, u"00:00"_s);
    row(u"12 pm"_s, u"12:00"_s);
    row(u"11:59 pm"_s, u"23:59"_s);
    for (const QString &text : {u""_s, u"24:00"_s, u"15:60"_s, u"15:3"_s, u"15:"_s, u"0 am"_s, u"13 pm"_s,
                                u"meio-dia"_s, u"15:30:20"_s, u"12345"_s, u"-3"_s}) {
        row(text, {});
    }
}

void DayTextTest::times()
{
    QFETCH(QString, text);
    QFETCH(QString, time);
    QCOMPARE(DayText::readTime(text), time);
}

// What it writes, it reads.
void DayTextTest::writes()
{
    QCOMPARE(DayText::dayText(u"2026-12-04"_s), u"04/12/2026"_s);
    QCOMPARE(DayText::dayText({}), QString());
    QCOMPARE(DayText::timeText(u"15:05"_s, true), u"15:05"_s);
    QCOMPARE(DayText::timeText(u"15:05"_s, false), u"3:05 PM"_s);
    QCOMPARE(DayText::timeText({}, true), QString());
    for (int minute = 0; minute < 24 * 60; ++minute) {
        const QString time = QTime(0, 0).addSecs(minute * 60).toString(u"HH:mm"_s);
        QCOMPARE(DayText::readTime(DayText::timeText(time, true)), time);
        QCOMPARE(DayText::readTime(DayText::timeText(time, false)), time);
    }
}

void DayTextTest::moves()
{
    QCOMPARE(DayText::movedTime(u"15:55"_s, 5), u"16:00"_s);
    QCOMPARE(DayText::movedTime(u"00:00"_s, -5), u"23:55"_s);
    QCOMPARE(DayText::movedTime(u"23:30"_s, 60), u"00:30"_s);
    QCOMPARE(DayText::movedTime(u"tarde"_s, 60), u"tarde"_s);
}

QTEST_GUILESS_MAIN(DayTextTest)
#include "tst_day_text.moc"
