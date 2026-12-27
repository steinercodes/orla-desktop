#include "appearance_settings.h"
#include "desktop_settings.h"
#include "events.h"
#include "notices.h"
#include "reminders.h"

#include <QtTest>

#include <memory>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
// The reminders with everything around them, as in the shell.
struct Shell {
    Shell(const QString &file, const QString &state, const Reminders::Now &now)
        : preferences(AppearanceSettings::openConfig()),
          notices(QDBusConnection::sessionBus(), &preferences, QString()), desktop(AppearanceSettings::openConfig()),
          events(file),
          reminders(&events, &notices, &desktop, KSharedConfig::openConfig(state, KConfig::SimpleConfig), now)
    {
    }
    // The last one first.
    [[nodiscard]] QStringList told()
    {
        QStringList all;
        for (const Notice &notice : notices.all()->items()) {
            all.append(notice.title + u": "_s + notice.body);
        }
        return all;
    }

    NoticePreferences preferences;
    Notices notices;
    DesktopSettings desktop;
    Events events;
    Reminders reminders;
};
} // namespace

// Spec 0032, R6: with invented hours.
class RemindersTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();

    void tellsAtTheMoment();
    void onlyWithAnHour();
    void oncePerEvent();
    void anotherHourAnotherReminder();
    void sessionWasClosed();
    void anotherDay();
    void writtenDownLater();
    void sleptThroughIt();
    void clockGoesBack();
    void westAcrossMidnight();
    void nextDay();
    void silenced();
    void twelveHours();
    void dayOfTheNotice();

private:
    [[nodiscard]] std::unique_ptr<Shell> shell()
    {
        // An object of its own for the file, as in another program.
        return std::make_unique<Shell>(m_folder->filePath(u"calendar.ics"_s), m_folder->filePath(u"reminders"_s),
                                       [this] { return m_now; });
    }
    // The shell looks at the start, and when it wakes up. The test cannot wait for hours.
    QStringList toldAt(int hour, int minute, int second = 0)
    {
        m_now.setTime({hour, minute, second});
        const auto one = shell();
        QTest::qWait(30);
        return one->told();
    }
    bool add(const QString &title, const QString &time, int days = 0)
    {
        return Events(m_folder->filePath(u"calendar.ics"_s))
            .add(title, m_now.date().addDays(days).toString(Qt::ISODate), time, u"mare"_s);
    }

    std::unique_ptr<QTemporaryDir> m_folder;
    QDateTime m_now;
};

void RemindersTest::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_now = {QDate(2026, 12, 22), QTime(9, 0)};
}

// The only one that waits: the timer of the computer wakes it up.
void RemindersTest::tellsAtTheMoment()
{
    const QDateTime start = QDateTime::currentDateTime();
    const QDateTime invented{QDate(2026, 12, 22), QTime(10, 29, 59)};
    QVERIFY(add(u"Dentista"_s, u"10:30"_s));
    Shell shell(m_folder->filePath(u"calendar.ics"_s), m_folder->filePath(u"reminders"_s),
                [&] { return invented.addMSecs(start.msecsTo(QDateTime::currentDateTime())); });
    QTest::qWait(300);
    QVERIFY(shell.told().isEmpty());
    QTRY_COMPARE(shell.told(), QStringList{u"Dentista: It begins now, at 10:30"_s});
    QTest::qWait(300);
    QCOMPARE(shell.told().size(), 1);
}

void RemindersTest::onlyWithAnHour()
{
    QVERIFY(add(u"Aniversário"_s, {}));
    QVERIFY(toldAt(0, 0).isEmpty());
    QVERIFY(toldAt(12, 0).isEmpty());
}

// Two at the same time are two notices, and another start of the shell does not repeat them.
void RemindersTest::oncePerEvent()
{
    QVERIFY(add(u"Um"_s, u"10:30"_s) && add(u"Dois"_s, u"10:30"_s) && add(u"Três"_s, u"10:31"_s));
    QCOMPARE(toldAt(10, 30, 5).size(), 2);
    QVERIFY(toldAt(10, 30, 40).isEmpty());
    QCOMPARE(toldAt(10, 31), QStringList{u"Três: It begins now, at 10:31"_s});
}

void RemindersTest::anotherHourAnotherReminder()
{
    QVERIFY(add(u"Um"_s, u"10:30"_s));
    QCOMPARE(toldAt(10, 30).size(), 1);
    Events events(m_folder->filePath(u"calendar.ics"_s));
    const AgendaItem item = events.of(u"2026-12-22"_s).first();
    // Another name is not another reminder.
    QVERIFY(events.change(item.id, u"Outro"_s, item.day, item.time, item.color));
    QVERIFY(toldAt(10, 30, 30).isEmpty());
    QVERIFY(events.change(item.id, u"Outro"_s, item.day, u"11:00"_s, item.color));
    QCOMPARE(toldAt(11, 0), QStringList{u"Outro: It begins now, at 11:00"_s});
}

void RemindersTest::sessionWasClosed()
{
    QVERIFY(toldAt(9, 0).isEmpty());
    QVERIFY(add(u"Um"_s, u"10:30"_s));
    QCOMPARE(toldAt(14, 0), QStringList{u"Um: It began at 10:30"_s});
    QVERIFY(toldAt(14, 1).isEmpty());
}

void RemindersTest::anotherDay()
{
    QVERIFY(add(u"Ontem"_s, u"22:00"_s, -1) && add(u"Amanhã"_s, u"07:00"_s, 1));
    QVERIFY(toldAt(8, 0).isEmpty());
}

// While the session is there, an event in the past is one that the person only takes note of.
void RemindersTest::writtenDownLater()
{
    m_now.setTime({14, 0, 20});
    const auto open = shell();
    QTest::qWait(30);
    QVERIFY(add(u"Almoço"_s, u"12:00"_s));
    QTRY_COMPARE(open->events.of(u"2026-12-22"_s).size(), 1);
    QVERIFY(open->told().isEmpty());
    // But this very minute counts, as in the prototype.
    QVERIFY(add(u"Agora"_s, u"14:00"_s));
    QTRY_COMPARE(open->told(), QStringList{u"Agora: It begins now, at 14:00"_s});
    QVERIFY(toldAt(14, 5).isEmpty());
}

void RemindersTest::sleptThroughIt()
{
    QVERIFY(add(u"Um"_s, u"10:30"_s));
    const auto open = shell();
    QTest::qWait(30);
    m_now.setTime({10, 45});
    // As the timer does when the computer wakes up.
    QVERIFY(QMetaObject::invokeMethod(open->reminders.findChild<WallTimer *>(), &WallTimer::reached));
    QCOMPARE(open->told(), QStringList{u"Um: It began at 10:30"_s});
}

void RemindersTest::clockGoesBack()
{
    QVERIFY(add(u"Um"_s, u"10:30"_s));
    QCOMPARE(toldAt(10, 30).size(), 1);
    QVERIFY(toldAt(9, 30).isEmpty());
    QVERIFY(toldAt(10, 30).isEmpty());
}

void RemindersTest::westAcrossMidnight()
{
    QVERIFY(add(u"Um"_s, u"22:30"_s));
    QCOMPARE(toldAt(22, 30).size(), 1);
    m_now = m_now.addDays(1);
    QVERIFY(toldAt(0, 30).isEmpty());
    m_now = m_now.addDays(-1);
    QVERIFY(toldAt(23, 30).isEmpty());
}

void RemindersTest::nextDay()
{
    QVERIFY(add(u"Um"_s, u"10:30"_s) && add(u"Dois"_s, u"10:30"_s, 1) && add(u"Três"_s, u"10:30"_s, 2));
    for (const QString &title : {u"Um"_s, u"Dois"_s, u"Três"_s}) {
        QCOMPARE(toldAt(10, 30), QStringList{title + u": It begins now, at 10:30"_s});
        m_now = m_now.addDays(1);
    }
    // What was told long ago is forgotten.
    const auto state = KSharedConfig::openConfig(m_folder->filePath(u"reminders"_s), KConfig::SimpleConfig);
    state->reparseConfiguration();
    QCOMPARE(state->group(u"Reminders"_s).readEntry("Told", QStringList()).size(), 2);
}

// It stays in the list, as every other notice.
void RemindersTest::silenced()
{
    QVERIFY(add(u"Um"_s, u"10:30"_s));
    m_now.setTime({10, 30});
    NoticePreferences(AppearanceSettings::openConfig()).setQuiet(true);
    {
        const auto open = shell();
        QTRY_COMPARE(open->told().size(), 1);
        QCOMPARE(open->notices.cards()->rowCount(), 0);
    }
    NoticePreferences(AppearanceSettings::openConfig()).setQuiet(false);
}

void RemindersTest::twelveHours()
{
    DesktopSettings(AppearanceSettings::openConfig()).setHours24(false);
    QVERIFY(add(u"Um"_s, u"15:05"_s));
    const QStringList told = toldAt(15, 5);
    DesktopSettings(AppearanceSettings::openConfig()).setHours24(true);
    QCOMPARE(told, QStringList{u"Um: It begins now, at 3:05 PM"_s});
}

void RemindersTest::dayOfTheNotice()
{
    QVERIFY(add(u"Um"_s, u"10:30"_s));
    m_now.setTime({10, 30});
    const auto open = shell();
    QTRY_COMPARE(open->told().size(), 1);
    const QString id = open->notices.all()->items().first().id;
    QCOMPARE(open->reminders.dayOf(id), u"2026-12-22"_s);
    const QString event = open->events.of(u"2026-12-22"_s).first().id;
    QVERIFY(open->events.move(event, u"2027-01-05"_s));
    QCOMPARE(open->reminders.dayOf(id), u"2027-01-05"_s);
    // Without the event, today.
    QVERIFY(open->events.remove(event));
    QCOMPARE(open->reminders.dayOf(id), u"2026-12-22"_s);
    QCOMPARE(open->reminders.dayOf(u"orla-timer"_s), QString());
    QCOMPARE(open->reminders.dayOf(u"1766400000000-3"_s), QString());
}

int main(int argc, char *argv[])
{
    // Preferences that are only of this test.
    const QTemporaryDir folder;
    qputenv("XDG_CONFIG_HOME", folder.path().toUtf8());
    const QCoreApplication app(argc, argv);
    RemindersTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_reminders.moc"
