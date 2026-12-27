#include "agenda.h"
#include "appearance_settings.h"
#include "desktop_settings.h"
#include "event_file.h"
#include "events.h"
#include "holidays.h"

#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
// An agenda with these events, in a folder of its own.
struct Session {
    explicit Session(const QList<AgendaItem> &items = {})
    {
        EventFile calendar;
        for (const AgendaItem &item : items) {
            calendar.add(item);
        }
        QFile file(folder.filePath(u"calendar.ics"_s));
        if (!file.open(QIODevice::WriteOnly) || file.write(calendar.text()) < 0) {
            qFatal("The file of the test was not written");
        }
    }

    QTemporaryDir folder;
    DesktopSettings desktop{AppearanceSettings::openConfig()};
};

struct Shell : Session {
    using Session::Session;

    Events events{folder.filePath(u"calendar.ics"_s)};
    Agenda agenda{&events, &desktop};
};

AgendaItem oneEvent(const QString &title, const QString &day, const QString &time = {},
                    const QString &color = u"mare"_s)
{
    return {.title = title, .day = day, .time = time, .color = color};
}

QStringList titles(const QList<AgendaItem> &items)
{
    QStringList all;
    for (const AgendaItem &item : items) {
        all.append(item.title);
    }
    return all;
}
} // namespace

class AgendaTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void easterDay_data();
    void easterDay();
    void ofTheYear();
    void twoOnTheSameDay();
    void monthOfTheDesign();
    void months_data();
    void months();
    void namesOfTheWeek();
    void moves();
    void next();
    void nextAcrossTheYear();
    void nothingForStrangeDays();
    void eventsOfADay();
    void leavesWhatBegan();
    void waitsForTheMinute();
    void twelveHours();
    void weeks();
};

// From the tables of the Astronomical Applications Department of the U.S. Naval Observatory.
void AgendaTest::easterDay_data()
{
    QTest::addColumn<QDate>("day");
    for (const QDate day :
         {QDate(1961, 4, 2),  QDate(2000, 4, 23), QDate(2008, 3, 23), QDate(2011, 4, 24), QDate(2019, 4, 21),
          QDate(2024, 3, 31), QDate(2025, 4, 20), QDate(2026, 4, 5),  QDate(2027, 3, 28), QDate(2028, 4, 16),
          QDate(2029, 4, 1),  QDate(2030, 4, 21), QDate(2031, 4, 13), QDate(2032, 3, 28), QDate(2033, 4, 17),
          QDate(2034, 4, 9),  QDate(2035, 3, 25), QDate(2036, 4, 13), QDate(2037, 4, 5),  QDate(2038, 4, 25),
          QDate(2039, 4, 10), QDate(2040, 4, 1)}) {
        QTest::newRow(qPrintable(day.toString(Qt::ISODate))) << day;
    }
}

void AgendaTest::easterDay()
{
    QFETCH(QDate, day);
    QCOMPARE(easter(day.year()), day);
    QCOMPARE(day.dayOfWeek(), 7);
}

void AgendaTest::ofTheYear()
{
    const QMap<QDate, QString> all = holidays(2026);
    QStringList days;
    for (const QDate day : all.keys()) {
        days.append(day.toString(u"dd/MM"_s));
    }
    QCOMPARE(days, QStringList({u"01/01"_s, u"17/02"_s, u"03/04"_s, u"05/04"_s, u"21/04"_s, u"01/05"_s, u"04/06"_s,
                                u"07/09"_s, u"12/10"_s, u"02/11"_s, u"15/11"_s, u"20/11"_s, u"25/12"_s}));
    QCOMPARE(all.value(QDate(2026, 12, 25)), u"Christmas"_s);
}

// Easter of 2019 and 2030 is on April 21. Nothing is lost.
void AgendaTest::twoOnTheSameDay()
{
    QCOMPARE(holidays(2030).size(), 12);
    QCOMPARE(holidays(2030).value(QDate(2030, 4, 21)), u"Easter, Tiradentes"_s);
}

// The one of the captures.
void AgendaTest::monthOfTheDesign()
{
    Shell session;
    Agenda &agenda = session.agenda;
    agenda.setToday(QDate(2026, 12, 22));
    QCOMPARE(agenda.monthName(0), u"Dezembro de 2026"_s);
    const QList<CalendarDay> days = agenda.month(0, 0);
    QCOMPARE(days.size(), 42);
    QCOMPARE(days.first().id, u"2026-11-29"_s);
    QCOMPARE(days.last().id, u"2027-01-09"_s);
    QCOMPARE(std::ranges::count(days, true, &CalendarDay::inMonth), 31);
    QCOMPARE(std::ranges::count(days, true, &CalendarDay::today), 1);
    const CalendarDay today = *std::ranges::find(days, true, &CalendarDay::today);
    QCOMPARE(today.number, 22);
    QCOMPARE(today.text, u"terça-feira, 22 de dezembro"_s);
    QVERIFY(today.color.isEmpty());
    const CalendarDay christmas = *std::ranges::find(days, u"2026-12-25"_s, &CalendarDay::id);
    QCOMPARE(christmas.color, u"sol"_s);
    QCOMPARE(christmas.text, u"sexta-feira, 25 de dezembro, Christmas"_s);
    // The week may begin on Monday.
    QCOMPARE(agenda.month(0, 1).first().id, u"2026-11-30"_s);
}

void AgendaTest::months_data()
{
    QTest::addColumn<int>("firstDay");
    QTest::newRow("Sunday") << 0;
    QTest::newRow("Monday") << 1;
}

void AgendaTest::months()
{
    QFETCH(int, firstDay);
    Shell session;
    Agenda &agenda = session.agenda;
    agenda.setToday(QDate(2024, 1, 31));
    for (int month = 0; month < 17 * 12; ++month) {
        const QList<CalendarDay> days = agenda.month(month, firstDay);
        const QDate first = QDate(2024, 1, 1).addMonths(month);
        QCOMPARE(days.size(), 42);
        QCOMPARE(QDate::fromString(days.first().id, Qt::ISODate).dayOfWeek(), firstDay == 0 ? 7 : 1);
        QCOMPARE(std::ranges::count(days, true, &CalendarDay::inMonth), first.daysInMonth());
        QVERIFY(QDate::fromString(days.first().id, Qt::ISODate) <= first);
        for (qsizetype i = 1; i < days.size(); ++i) {
            QCOMPARE(days[i].id, agenda.daysAfter(days[i - 1].id, 1));
        }
        QCOMPARE(agenda.monthsUntil(first.toString(Qt::ISODate)), month);
    }
}

void AgendaTest::namesOfTheWeek()
{
    const Shell session;
    const Agenda &agenda = session.agenda;
    QCOMPARE(agenda.weekLetters(0).join(QString()), u"DSTQQSS"_s);
    QCOMPARE(agenda.weekLetters(1).join(QString()), u"STQQSSD"_s);
    QCOMPARE(agenda.weekNames(0).first(), u"domingo"_s);
    QCOMPARE(agenda.weekNames(1).last(), u"domingo"_s);
}

void AgendaTest::moves()
{
    Shell session;
    Agenda &agenda = session.agenda;
    agenda.setToday(QDate(2026, 12, 22));
    QCOMPARE(agenda.monthName(1), u"Janeiro de 2027"_s);
    QCOMPARE(agenda.monthName(-12), u"Dezembro de 2025"_s);
    QCOMPARE(agenda.dayName(u"2026-12-22"_s), u"Today"_s);
    QCOMPARE(agenda.dayName(u"2026-12-25"_s), u"sexta-feira, 25 de dezembro"_s);
    QCOMPARE(agenda.daysAfter(u"2026-12-28"_s, 7), u"2027-01-04"_s);
    QCOMPARE(agenda.monthsUntil(u"2027-01-04"_s), 1);
    // The day changes while it is open.
    const QSignalSpy changed(&agenda, &Agenda::changed);
    agenda.setToday(QDate(2026, 12, 25));
    QCOMPARE(changed.count(), 1);
    QCOMPARE(agenda.dayName(u"2026-12-25"_s), u"Today"_s);
    QCOMPARE(agenda.items(agenda.today()).first().title, u"Christmas"_s);
}

void AgendaTest::next()
{
    Shell session;
    Agenda &agenda = session.agenda;
    agenda.setToday(QDate(2026, 12, 22));
    const QList<AgendaItem> items = agenda.upcoming(3);
    QStringList texts;
    for (const AgendaItem &item : items) {
        texts.append(item.title + u": "_s + agenda.when(item));
        QVERIFY(item.holiday && item.color == u"sol"_s);
    }
    // As in the captures.
    QCOMPARE(texts, QStringList({u"Christmas: sex., 25 de dez."_s, u"New Year's Day: sex., 1 de jan."_s,
                                 u"Carnival: ter., 9 de fev."_s}));
    agenda.setToday(QDate(2026, 12, 24));
    QCOMPARE(agenda.when(agenda.upcoming(1).first()), u"Tomorrow"_s);
    agenda.setToday(QDate(2026, 12, 25));
    QCOMPARE(agenda.when(agenda.upcoming(1).first()), u"Today"_s);
    QCOMPARE(agenda.when({.day = u"2026-12-25"_s, .time = u"14:30"_s}), u"Today, 14:30"_s);
}

void AgendaTest::nextAcrossTheYear()
{
    Shell session;
    Agenda &agenda = session.agenda;
    // From June on there is a time with nothing in the next three months but one day.
    agenda.setToday(QDate(2026, 6, 5));
    QVERIFY(agenda.upcoming(3).isEmpty());
    QVERIFY(agenda.upcoming(0).isEmpty());
}

void AgendaTest::nothingForStrangeDays()
{
    const Shell session;
    const Agenda &agenda = session.agenda;
    for (const auto &day : {u""_s, u"2026-02-30"_s, u"text"_s}) {
        QVERIFY(agenda.items(day).isEmpty());
        QCOMPARE(agenda.monthsUntil(day), 0);
        QVERIFY(agenda.daysAfter(day, 1).isEmpty());
        QVERIFY(agenda.dayName(day).isEmpty());
    }
}

// The holiday first, then what takes the whole day, and the others by their time.
void AgendaTest::eventsOfADay()
{
    Shell session({oneEvent(u"Tarde"_s, u"2026-12-25"_s, u"15:00"_s, u"ceu"_s), oneEvent(u"Dia"_s, u"2026-12-25"_s),
                   oneEvent(u"Cedo"_s, u"2026-12-25"_s, u"08:30"_s),
                   oneEvent(u"Outro"_s, u"2026-12-23"_s, {}, u"coral"_s)});
    session.agenda.setToday(QDate(2026, 12, 22));
    QCOMPARE(titles(session.agenda.items(u"2026-12-25"_s)),
             QStringList({u"Christmas"_s, u"Dia"_s, u"Cedo"_s, u"Tarde"_s}));
    const QList<CalendarDay> days = session.agenda.month(0, 0);
    const CalendarDay christmas = *std::ranges::find(days, u"2026-12-25"_s, &CalendarDay::id);
    QCOMPARE(christmas.color, u"sol"_s);
    QCOMPARE(christmas.text, u"sexta-feira, 25 de dezembro, Christmas, Dia, Cedo, Tarde"_s);
    QCOMPARE(std::ranges::find(days, u"2026-12-23"_s, &CalendarDay::id)->color, u"coral"_s);
    QCOMPARE(titles(session.agenda.upcoming(3)), QStringList({u"Outro"_s, u"Christmas"_s, u"Dia"_s}));
    QCOMPARE(session.agenda.dayHeading(u"2026-12-22"_s), u"Terça-feira, dezembro"_s);

    // A change comes without asking again.
    const QSignalSpy changed(&session.agenda, &Agenda::changed);
    QVERIFY(session.events.add(u"Novo"_s, u"2026-12-22"_s, {}, u"sol"_s));
    QCOMPARE(changed.count(), 1);
    QCOMPARE(titles(session.agenda.upcoming(1)), QStringList({u"Novo"_s}));
}

void AgendaTest::leavesWhatBegan()
{
    Shell session({oneEvent(u"Cedo"_s, u"2026-12-22"_s, u"09:41"_s), oneEvent(u"Dia"_s, u"2026-12-22"_s),
                   oneEvent(u"Tarde"_s, u"2026-12-22"_s, u"18:00"_s)});
    session.agenda.setNow({QDate(2026, 12, 22), QTime(9, 41, 59)});
    QCOMPARE(titles(session.agenda.upcoming(3)), QStringList({u"Dia"_s, u"Cedo"_s, u"Tarde"_s}));
    session.agenda.setNow({QDate(2026, 12, 22), QTime(9, 42)});
    QCOMPARE(titles(session.agenda.upcoming(2)), QStringList({u"Dia"_s, u"Tarde"_s}));
    // Only from there: the day still has it.
    QCOMPARE(session.agenda.items(u"2026-12-22"_s).size(), 3);
}

// It leaves by itself, which takes up to a minute to see. Near the end of the day there is no next minute of today.
void AgendaTest::waitsForTheMinute()
{
    const QDateTime now = QDateTime::currentDateTime();
    const QTime minute(now.time().hour(), now.time().minute());
    if (now.time().second() < 57 || minute == QTime(23, 59)) {
        QSKIP("Only in the last seconds of a minute, so that the test does not wait");
    }
    Shell session({oneEvent(u"Agora"_s, now.date().toString(Qt::ISODate), minute.toString(u"HH:mm"_s))});
    QVERIFY(titles(session.agenda.upcoming(1)).contains(u"Agora"_s));
    QTRY_VERIFY_WITH_TIMEOUT(!titles(session.agenda.upcoming(1)).contains(u"Agora"_s), 4500);
}

void AgendaTest::twelveHours()
{
    Shell session({oneEvent(u"Tarde"_s, u"2026-12-23"_s, u"15:05"_s)});
    session.agenda.setToday(QDate(2026, 12, 22));
    const QSignalSpy changed(&session.agenda, &Agenda::changed);
    QCOMPARE(session.agenda.when(session.agenda.upcoming(1).first()), u"Tomorrow, 15:05"_s);
    session.desktop.setHours24(false);
    QCOMPARE(changed.count(), 1);
    QCOMPARE(session.agenda.when(session.agenda.upcoming(1).first()), u"Tomorrow, 3:05 PM"_s);
    session.desktop.setHours24(true);
}

void AgendaTest::weeks()
{
    Shell session;
    session.agenda.setToday(QDate(2026, 2, 1));
    // February of 2026 begins on a Sunday.
    QCOMPARE(session.agenda.weeks(0, 0), 4);
    QCOMPARE(session.agenda.weeks(0, 1), 5);
    QCOMPARE(session.agenda.weeks(10, 0), 5);
    QCOMPARE(session.agenda.weeks(6, 0), 6);
    for (int month = 0; month < 200; ++month) {
        const QList<CalendarDay> days = session.agenda.month(month, 1);
        const qsizetype rows = session.agenda.weeks(month, 1);
        QVERIFY(std::ranges::none_of(days.sliced(rows * 7), &CalendarDay::inMonth));
        QVERIFY(std::ranges::any_of(days.sliced((rows - 1) * 7, 7), &CalendarDay::inMonth));
    }
}

int main(int argc, char *argv[])
{
    // Preferences that are only of this test.
    const QTemporaryDir folder;
    qputenv("XDG_CONFIG_HOME", folder.path().toUtf8());
    const QCoreApplication app(argc, argv);
    AgendaTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_agenda.moc"
