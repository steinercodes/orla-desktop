#include "events.h"

#include "event_file.h"

#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0032, R2, R4 and R5: what several programs see.
class EventsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();

    void addsAndTells();
    void folderIsNotThere();
    void onlyOfTheOwner();
    void refuses();
    void changesAndMoves();
    void keepsLongTitles();
    void undoes();
    void undoesWithOtherChanges();
    void anotherProgram();
    void keepsTheDamagedOne();
    void leavesWhatCannotBeRead();
    void fileTooLarge();
    void cannotStore();
    void withoutAFile();
    void many();

private:
    [[nodiscard]] QString file() const
    {
        return m_folder->filePath(u"orla/calendar.ics"_s);
    }
    void write(const QByteArray &text) const
    {
        QVERIFY(QDir().mkpath(m_folder->filePath(u"orla"_s)));
        QFile file(this->file());
        QVERIFY(file.open(QIODevice::WriteOnly) && file.write(text) == text.size());
    }
    [[nodiscard]] QByteArray read() const
    {
        QFile file(this->file());
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    std::unique_ptr<QTemporaryDir> m_folder;
    static constexpr auto day = "2026-12-22"_L1;
};

void EventsTest::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
}

void EventsTest::addsAndTells()
{
    write({});
    Events events(file());
    const QSignalSpy changed(&events, &Events::changed);
    QVERIFY(events.add(u"  Café \n com a equipe "_s, day, u"10:30"_s, u"coral"_s));
    QCOMPARE(changed.count(), 1);
    QVERIFY(events.add(u"Aniversário"_s, day, {}, u"mare"_s));
    const QList<AgendaItem> items = events.of(day);
    QCOMPARE(items.size(), 2);
    QCOMPARE(items[0].title, u"Aniversário"_s);
    QCOMPARE(items[1].title, u"Café com a equipe"_s);
    QCOMPARE(events.named(items[1].id), items[1]);
    QCOMPARE(events.named(u"nobody"_s), AgendaItem());
    // The next program finds them.
    QCOMPARE(Events(file()).of(day), items);
}

void EventsTest::folderIsNotThere()
{
    Events events(file());
    QCOMPARE(events.problem(), Events::Problem::None);
    QVERIFY(!QFile::exists(file()));
    QVERIFY(events.add(u"Um"_s, day, {}, u"mare"_s));
    QVERIFY(QFile::exists(file()));
}

void EventsTest::onlyOfTheOwner()
{
    Events events(file());
    QVERIFY(events.add(u"Um"_s, day, {}, u"mare"_s));
    const auto others = QFile::ReadGroup | QFile::WriteGroup | QFile::ReadOther | QFile::WriteOther;
    QVERIFY(!(QFile::permissions(file()) & others));
}

void EventsTest::refuses()
{
    Events events(file());
    QVERIFY(!events.add(u"  "_s, day, {}, u"mare"_s));
    QVERIFY(!events.add(u"Um"_s, u"2026-02-30"_s, {}, u"mare"_s));
    QVERIFY(!events.add(u"Um"_s, day, u"25:00"_s, u"mare"_s));
    QVERIFY(!QFile::exists(file()));
    QVERIFY(events.add(u"x"_s.repeated(5000), day, {}, u"mare"_s));
    QCOMPARE(events.of(day).first().title.size(), 500);
}

void EventsTest::changesAndMoves()
{
    Events events(file());
    QVERIFY(events.add(u"Um"_s, day, u"10:30"_s, u"coral"_s));
    const QString id = events.of(day).first().id;
    QVERIFY(events.move(id, u"2027-01-05"_s));
    QVERIFY(events.of(day).isEmpty());
    const AgendaItem moved{.id = id, .title = u"Um"_s, .day = u"2027-01-05"_s, .time = u"10:30"_s, .color = u"coral"_s};
    QCOMPARE(events.of(u"2027-01-05"_s), QList{moved});
    QVERIFY(events.change(id, u"Dois"_s, day, {}, u"sol"_s));
    QCOMPARE(events.named(id).title, u"Dois"_s);
    const QSignalSpy failed(&events, &Events::saveFailed);
    QVERIFY(!events.move(u"nobody"_s, day) && !events.remove(u"nobody"_s));
    QVERIFY(failed.count() > 0);
    QCOMPARE(events.of(day).size(), 1);
}

// Another program may write longer ones than the form of Orla. What was not changed stays as it was.
void EventsTest::keepsLongTitles()
{
    for (const int length : {300, 2000}) {
        const QByteArray title(length, 'x');
        write("BEGIN:VCALENDAR\r\nVERSION:2.0\r\nPRODID:other\r\nBEGIN:VEVENT\r\nUID:long\r\nDTSTART;VALUE=DATE:"
              "20261224\r\n"
              "SUMMARY:" +
              title + "\r\nEND:VEVENT\r\nEND:VCALENDAR\r\n");
        Events events(file());
        QVERIFY(events.move(u"long"_s, u"2027-01-05"_s));
        QFile stored(file());
        QVERIFY(stored.open(QIODevice::ReadOnly));
        QCOMPARE(stored.readAll().replace("\r\n ", "").count('x'), length);
    }
}

void EventsTest::undoes()
{
    Events events(file());
    QCOMPARE(events.undo(), QString());
    QVERIFY(events.add(u"Um"_s, day, u"10:30"_s, u"coral"_s));
    const AgendaItem one = events.of(day).first();
    QVERIFY(events.move(one.id, u"2027-01-05"_s));
    QVERIFY(events.remove(one.id));
    QVERIFY(events.days().isEmpty());
    // From the last one to the first one, each time to the day where it can be seen.
    QCOMPARE(events.undo(), u"2027-01-05"_s);
    QCOMPARE(events.of(u"2027-01-05"_s).size(), 1);
    QCOMPARE(events.undo(), QString(day));
    QCOMPARE(events.of(day), QList{one});
    QCOMPARE(events.undo(), QString(day));
    QVERIFY(events.days().isEmpty());
    QCOMPARE(events.undo(), QString());
}

// Only the event of the change goes back.
void EventsTest::undoesWithOtherChanges()
{
    Events events(file());
    QVERIFY(events.add(u"Um"_s, day, {}, u"mare"_s));
    QVERIFY(events.remove(events.of(day).first().id));
    Events other(file());
    QVERIFY(other.add(u"De outro"_s, day, {}, u"sol"_s));
    QCOMPARE(events.undo(), QString(day));
    QCOMPARE(events.of(day).size(), 2);
}

void EventsTest::anotherProgram()
{
    Events shell(file());
    Events calendar(file());
    QVERIFY(calendar.add(u"Um"_s, day, {}, u"mare"_s));
    QTRY_COMPARE(shell.of(day).size(), 1);
    QVERIFY(calendar.add(u"Dois"_s, day, {}, u"mare"_s));
    QTRY_COMPARE(shell.of(day).size(), 2);
    // Written in its place, as an editor would.
    write({});
    QTRY_VERIFY(shell.days().isEmpty() && calendar.days().isEmpty());
    QVERIFY(calendar.add(u"Três"_s, day, {}, u"mare"_s));
    QTRY_COMPARE(shell.of(day).size(), 1);
    QVERIFY(QFile::remove(file()));
    QTRY_VERIFY(shell.days().isEmpty());
}

void EventsTest::keepsTheDamagedOne()
{
    EventFile right;
    right.add({.title = u"Um"_s, .day = day, .color = u"mare"_s});
    const QByteArray text = right.text();
    const QByteArray cut = text.first(text.size() - 8);
    write(cut);
    Events events(file());
    QCOMPARE(events.problem(), Events::Problem::Damaged);
    QCOMPARE(events.of(day).size(), 1);
    // Reading it changes nothing.
    QCOMPARE(read(), cut);
    QVERIFY(events.add(u"Dois"_s, day, {}, u"mare"_s));
    QCOMPARE(events.problem(), Events::Problem::None);
    QCOMPARE(events.of(day).size(), 2);
    const QStringList aside = QFileInfo(file()).dir().entryList({u"calendar-damaged-*.ics"_s});
    QCOMPARE(aside.size(), 1);
    QFile copy(QFileInfo(file()).dir().filePath(aside.first()));
    QVERIFY(copy.open(QIODevice::ReadOnly));
    QCOMPARE(copy.readAll(), cut);
}

void EventsTest::leavesWhatCannotBeRead()
{
    write("BEGIN:VCALENDAR\r\nEND:VCALENDAR\r\n");
    QVERIFY(QFile::setPermissions(file(), {}));
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"cannot be read"_s));
    Events events(file());
    QCOMPARE(events.problem(), Events::Problem::Unreadable);
    const QSignalSpy failed(&events, &Events::saveFailed);
    QVERIFY(!events.add(u"Um"_s, day, {}, u"mare"_s));
    QCOMPARE(failed.count(), 1);
    QVERIFY(QFile::setPermissions(file(), QFile::ReadOwner | QFile::WriteOwner));
    QCOMPARE(read(), QByteArray("BEGIN:VCALENDAR\r\nEND:VCALENDAR\r\n"));
    QTRY_COMPARE(events.problem(), Events::Problem::None);
}

void EventsTest::fileTooLarge()
{
    write(QByteArray(9LL * 1024 * 1024, 'x'));
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"cannot be read"_s));
    Events events(file());
    QCOMPARE(events.problem(), Events::Problem::Unreadable);
    QVERIFY(!events.add(u"Um"_s, day, {}, u"mare"_s));
    QCOMPARE(QFileInfo(file()).size(), 9 * 1024 * 1024);
}

void EventsTest::cannotStore()
{
    Events events(file());
    QVERIFY(events.add(u"Um"_s, day, {}, u"mare"_s));
    const QByteArray before = read();
    const QString folder = m_folder->filePath(u"orla"_s);
    QVERIFY(QFile::setPermissions(folder, QFile::ReadOwner | QFile::ExeOwner));
    const QSignalSpy failed(&events, &Events::saveFailed);
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"was not stored"_s));
    const bool stored = events.add(u"Dois"_s, day, {}, u"mare"_s);
    QVERIFY(QFile::setPermissions(folder, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    QVERIFY(!stored);
    QCOMPARE(failed.count(), 1);
    QCOMPARE(read(), before);
    QCOMPARE(events.of(day).size(), 1);
}

// The safe mode.
void EventsTest::withoutAFile()
{
    Events events{QString()};
    QVERIFY(events.days().isEmpty() && events.problem() == Events::Problem::None);
    QVERIFY(!events.add(u"Um"_s, day, {}, u"mare"_s));
}

void EventsTest::many()
{
    EventFile file;
    for (int i = 0; i < 1000; ++i) {
        file.add({.title = u"Evento %1"_s.arg(i),
                  .day = QDate(2026, 1, 1).addDays(i).toString(Qt::ISODate),
                  .time = i % 3 == 0 ? QString() : u"10:30"_s,
                  .color = u"mare"_s});
    }
    write(file.text());
    QElapsedTimer time;
    time.start();
    Events events(this->file());
    const qint64 opened = time.restart();
    QVERIFY(events.add(u"Mais um"_s, day, {}, u"mare"_s));
    const qint64 stored = time.elapsed();
    qInfo() << "A thousand events are read in" << opened << "ms and a change takes" << stored << "ms";
    QCOMPARE(events.days().size(), 1000);
    // Far more than it needs, for a busy computer with sanitizers.
    QVERIFY(opened < 2000 && stored < 3000);
}

QTEST_GUILESS_MAIN(EventsTest)
#include "tst_events.moc"
