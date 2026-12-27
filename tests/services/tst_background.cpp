#include "background_programs.h"
#include "program_picture.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
// tests/support/background_program.py.
class Program
{
public:
    explicit Program(const QString &kind)
    {
        m_process.setProcessChannelMode(QProcess::ForwardedErrorChannel);
        m_process.start(u"python3"_s, {QStringLiteral(ORLA_BACKGROUND_PROGRAM), kind});
        m_number = next(u"ready"_s).at(1).toInt();
    }
    ~Program()
    {
        m_process.closeWriteChannel();
        if (!m_process.waitForFinished(2000)) {
            m_process.kill();
            m_process.waitForFinished();
        }
    }
    Q_DISABLE_COPY_MOVE(Program)

    void tell(const QString &line)
    {
        m_process.write(line.toUtf8() + '\n');
        m_process.waitForBytesWritten();
    }
    void end()
    {
        m_process.kill();
        m_process.waitForFinished();
    }
    // The next one that begins like this, leaving out those before it.
    QJsonArray next(const QString &what, int patience = 5000)
    {
        while (QTest::qWaitFor([this] { return m_process.canReadLine(); }, patience)) {
            const QJsonArray one = QJsonDocument::fromJson(m_process.readLine()).array();
            if (one.at(0).toString() == what) {
                return one;
            }
        }
        return {};
    }
    [[nodiscard]] int number() const
    {
        return m_number;
    }

private:
    QProcess m_process;
    int m_number = 0;
};

QStringList labels(const QVariantList &lines)
{
    QStringList found;
    for (const QVariant &line : lines) {
        const QVariantMap known = line.toMap();
        found.append(known.contains(u"separator"_s) ? u"-"_s : known.value(u"label"_s).toString());
    }
    return found;
}
} // namespace

// Spec 0020, with programs that are as the real ones.
class BackgroundTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void cleanup();
    void comesAndGoes();
    void whatItShows();
    void installedApplication();
    void changes();
    void click();
    void menuOfAProgram();
    void onlyWithAMenu();
    void hostile();
    void endlessFolder();
    void endless();
    void silent();
    void busy();
    void leavesWithoutItsProgram();
    void givesItsNameBack();
    void neverPushesAnotherAside();
    void groups_data();
    void groups();
    void names();

private:
    [[nodiscard]] BackgroundProgram only() const
    {
        return m_programs->all().value(0);
    }

    std::unique_ptr<BackgroundPrograms> m_programs;
};

void BackgroundTest::init()
{
    m_programs = std::make_unique<BackgroundPrograms>();
    QVERIFY(m_programs->isServing());
    QVERIFY(m_programs->all().isEmpty());
}

// Before the next one, because both would have the same name on the bus.
void BackgroundTest::cleanup()
{
    m_programs.reset();
}

void BackgroundTest::comesAndGoes()
{
    Program first(u"usual"_s);
    QCOMPARE(first.next(u"announced"_s).at(1), true);
    QTRY_COMPARE(m_programs->all().size(), 1);
    Program second(u"menu"_s);
    QTRY_COMPARE(m_programs->all().size(), 2);
    QCOMPARE(m_programs->names().size(), 2);
    // The same one again is not another one.
    first.tell(u"announce"_s);
    QCOMPARE(first.next(u"announced"_s).at(1), true);
    QTest::qWait(200);
    QCOMPARE(m_programs->all().size(), 2);
    first.end();
    QTRY_COMPARE(m_programs->all().size(), 1);
    QCOMPARE(m_programs->names().size(), 1);
}

void BackgroundTest::whatItShows()
{
    const Program program(u"usual"_s);
    QTRY_COMPARE(m_programs->all().size(), 1);
    QCOMPARE(only().name, u"Barco de teste"_s);
    QCOMPARE(only().note, u"Tudo em dia"_s);
    QVERIFY(only().hasMenu && !only().onlyMenu && !only().urgent);
    QVERIFY(only().application.isEmpty());
    // The one that is large enough, which is almost white.
    const QImage picture = m_programs->picture(only().id);
    QCOMPARE(picture.size(), QSize(64, 64));
    QCOMPARE(picture.pixelColor(3, 3), QColor(250, 250, 250));
    QVERIFY(only().bright);
    QVERIFY(only().picture.startsWith(only().id + u'/'));
}

void BackgroundTest::installedApplication()
{
    QList<Process> asked;
    m_programs->setRecognize([&asked](const Process &process) {
        asked.append(process);
        return KnownProgram{.application = u"org.orla.Boat.desktop"_s, .name = u"Barco"_s};
    });
    const Program program(u"usual"_s);
    QTRY_COMPARE(m_programs->all().size(), 1);
    // Python is not what the person knows.
    QCOMPARE(asked.constFirst().program, u"background_program.py"_s);
    QCOMPARE(only().application, u"org.orla.Boat.desktop"_s);
    QCOMPARE(only().name, u"Barco"_s);
}

void BackgroundTest::changes()
{
    Program program(u"usual"_s);
    QTRY_COMPARE(m_programs->all().size(), 1);
    const QString picture = only().picture;
    program.tell(u"Title Barco parado"_s);
    QTRY_COMPARE(only().name, u"Barco parado"_s);
    QCOMPARE(only().picture, picture); // The same one, so nothing is drawn again.
    program.tell(u"Status NeedsAttention"_s);
    QTRY_VERIFY(only().urgent);
}

void BackgroundTest::click()
{
    Program program(u"usual"_s);
    QTRY_COMPARE(m_programs->all().size(), 1);
    QSignalSpy used(m_programs.get(), &BackgroundPrograms::used);
    m_programs->use(only().id, u"token"_s, QPoint(10, 20));
    QCOMPARE(program.next(u"ProvideXdgActivationToken"_s).at(1), u"token"_s);
    QCOMPARE(program.next(u"Activate"_s), QJsonArray({u"Activate"_s, 10, 20}));
    QTRY_COMPARE(used.count(), 1);
    m_programs->use(u"nobody"_s, {}, {});
}

void BackgroundTest::menuOfAProgram()
{
    Program program(u"usual"_s);
    QTRY_COMPARE(m_programs->all().size(), 1);
    ProgramMenu &menu = *m_programs->menu();
    QSignalSpy shown(&menu, &ProgramMenu::shown);
    m_programs->openMenu(only().id, {});
    QVERIFY(shown.wait());
    QVERIFY(shown.at(0).at(0).toString().isEmpty());
    const QVariantList lines = shown.at(0).at(1).toList();
    QCOMPARE(labels(lines), QStringList({u"Abrir o barco"_s, u"-"_s, u"Sincronizar"_s, u"Velocidade"_s, u"Sair"_s}));
    QVERIFY(!lines[0].toMap().contains(u"checked"_s));
    QCOMPARE(lines[2].toMap().value(u"checked"_s), true);
    QCOMPARE(lines[3].toMap().value(u"inside"_s), true);
    QCOMPARE(lines[4].toMap().value(u"disabled"_s), true);
    QCOMPARE(program.next(u"event"_s), QJsonArray({u"event"_s, 0, u"opened"_s}));

    menu.enter(4, u"Velocidade"_s);
    QVERIFY(shown.wait());
    QCOMPARE(shown.at(1).at(0), u"Velocidade"_s);
    const QVariantList inside = shown.at(1).at(1).toList();
    QCOMPARE(labels(inside), QStringList({u"Devagar"_s, u"De_pressa"_s}));
    QCOMPARE(inside[0].toMap().value(u"checked"_s), false);
    menu.back();
    QVERIFY(shown.wait());
    QCOMPARE(shown.at(2).at(1).toList(), lines);

    menu.choose(1);
    menu.leave();
    QJsonArray event = program.next(u"event"_s);
    while (event.at(2) != u"clicked"_s && !event.isEmpty()) {
        event = program.next(u"event"_s);
    }
    QCOMPARE(event.at(1), 1);
    QCOMPARE(program.next(u"event"_s), QJsonArray({u"event"_s, 0, u"closed"_s}));
}

void BackgroundTest::onlyWithAMenu()
{
    const Program program(u"menu"_s);
    QTRY_COMPARE(m_programs->all().size(), 1);
    // Without a text of its own, at least the name of its file.
    QCOMPARE(only().name, u"background_program.py"_s);
    QSignalSpy shown(m_programs->menu(), &ProgramMenu::shown);
    const QSignalSpy used(m_programs.get(), &BackgroundPrograms::used);
    m_programs->use(only().id, u"token"_s, {});
    QVERIFY(shown.wait());
    QCOMPARE(used.count(), 0);
}

void BackgroundTest::hostile()
{
    const Program program(u"hostile"_s);
    QTRY_COMPARE(m_programs->all().size(), 1);
    QVERIFY(only().name.startsWith("Linha outra xxx"_L1));
    QVERIFY(only().name.size() <= 60);
    QVERIFY(only().picture.isEmpty());
    QSignalSpy shown(m_programs->menu(), &ProgramMenu::shown);
    m_programs->openMenu(only().id, {});
    QVERIFY(shown.wait());
    const QVariantList lines = shown.at(0).at(1).toList();
    QCOMPARE(lines.size(), ProgramMenu::most);
    QVERIFY(lines[0].toMap().value(u"label"_s).toString().size() <= 80);
    for (const auto &name : {"relative"_L1, "/../../x"_L1, ""_L1, ":1.1/bad path"_L1, "not a name"_L1}) {
        m_programs->add(name, u":1.1"_s);
    }
    QTest::qWait(100);
    QCOMPARE(m_programs->all().size(), 1);
}

// A folder of icons that is the whole computer. The shell cannot wait for it.
void BackgroundTest::endlessFolder()
{
    QElapsedTimer clock;
    clock.start();
    const QImage picture =
        Orla::programPicture({{u"IconName"_s, u"orla-nobody-has-this"_s}, {u"IconThemePath"_s, u"/"_s}}, false);
    QVERIFY(picture.isNull());
    QVERIFY2(clock.elapsed() < 1000, qPrintable(QString::number(clock.elapsed())));
}

void BackgroundTest::endless()
{
    const Program program(u"endless"_s);
    QTRY_COMPARE(m_programs->all().size(), 1);
    ProgramMenu &menu = *m_programs->menu();
    QSignalSpy shown(&menu, &ProgramMenu::shown);
    m_programs->openMenu(only().id, {});
    QVERIFY(shown.wait());
    for (int i = 0; i < 20; ++i) {
        menu.enter(7, u"Mais fundo"_s);
    }
    QVERIFY(shown.wait());
    QTest::qWait(300);
    // Only the last question had an answer.
    QCOMPARE(shown.count(), 2);

    // 2500 changes in each second lead to a few questions.
    const QSignalSpy changed(m_programs.get(), &BackgroundPrograms::changed);
    QTest::qWait(1000);
    QVERIFY2(changed.count() <= 5, qPrintable(QString::number(changed.count())));
}

void BackgroundTest::silent()
{
    const Program program(u"silent"_s);
    QTest::qWait(800);
    const Program other(u"usual"_s);
    // Nobody waits for the one that says nothing.
    QTRY_VERIFY(std::ranges::contains(m_programs->all(), u"Tudo em dia"_s, &BackgroundProgram::note));
}

void BackgroundTest::busy()
{
    const Program program(u"busy"_s);
    QTest::qWait(5500);
    QVERIFY(m_programs->all().isEmpty());
    QTRY_COMPARE_WITH_TIMEOUT(only().note, u"Tudo em dia"_s, 5000);
}

// The program goes on, and only what it showed is gone. Nobody tells that.
void BackgroundTest::leavesWithoutItsProgram()
{
    Program program(u"usual"_s);
    QTRY_COMPARE(m_programs->all().size(), 1);
    const QString first = only().id;
    program.tell(u"leave"_s);
    program.tell(u"again"_s);
    QTRY_VERIFY(m_programs->all().size() == 1 && only().id != first);
    QCOMPARE(m_programs->names().size(), 1);
    // A click is the other way to notice it.
    program.tell(u"leave"_s);
    m_programs->use(only().id, {}, {});
    QTRY_VERIFY(m_programs->all().isEmpty());
}

void BackgroundTest::givesItsNameBack()
{
    Program program(u"named"_s);
    program.tell(u"named"_s);
    QTRY_COMPARE(m_programs->all().size(), 1);
    program.tell(u"unnamed"_s);
    QTRY_COMPARE(m_programs->all().size(), 0);
    QVERIFY(m_programs->names().isEmpty());
}

void BackgroundTest::neverPushesAnotherAside()
{
    const QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"second"_s);
    {
        const BackgroundPrograms second(bus);
        QVERIFY(!second.isServing());
        QVERIFY(m_programs->isServing());
        const Program program(u"usual"_s);
        QTRY_COMPARE(m_programs->all().size(), 1);
        QVERIFY(second.all().isEmpty());
        // When the first one ends, it is there for the next programs.
        m_programs.reset();
        QTRY_VERIFY(second.isServing());
    }
    QDBusConnection::disconnectFromBus(u"second"_s);
}

void BackgroundTest::groups_data()
{
    QTest::addColumn<QByteArray>("group");
    QTest::addColumn<QString>("entry");
    const QByteArray start = "0::/user.slice/user-1000.slice/user@1000.service/app.slice/";
    QTest::newRow("scope") << start + "app-discord-157558.scope\n" << u"discord"_s;
    QTest::newRow("with who opened it") << start + "app-gnome-discord-157558.scope\n" << u"discord"_s;
    QTest::newRow("escaped") << start + R"(app-gnome-arch\x2dupdate\x2dtray-5321.scope)" << u"arch-update-tray"_s;
    QTest::newRow("points") << start + "app-orla-org.gnome.Nautilus@7.service" << u"org.gnome.Nautilus"_s;
    QTest::newRow("service") << start + "app-org.kde.kate.service" << u"org.kde.kate"_s;
    QTest::newRow("terminal") << start + "session.slice/dbus.service" << QString();
    QTest::newRow("nothing") << QByteArray() << QString();
}

void BackgroundTest::groups()
{
    QFETCH(const QByteArray, group);
    QTEST(entryOfGroup(group), "entry");
}

// In the words of the person when it is an application, wherever its file is.
void BackgroundTest::names()
{
    const QTemporaryDir data;
    qputenv("XDG_DATA_HOME", QFile::encodeName(data.path()));
    QVERIFY(QDir(data.path()).mkpath(u"applications"_s));
    QFile entry(data.filePath(u"applications/org.orla.Sample.desktop"_s));
    QVERIFY(entry.open(QIODevice::WriteOnly));
    entry.write("[Desktop Entry]\nType=Application\nName=Sample of Orla\nExec=/usr/bin/orla-sample\n");
    entry.close();
    QCOMPARE(nameOf({.entry = u"org.orla.Sample"_s, .program = u"orla-sample"_s}), u"Sample of Orla"_s);
    QCOMPARE(nameOf({.entry = u"org.orla.Gone"_s, .program = u"orla-gone"_s}), u"orla-gone"_s);
    QCOMPARE(nameOf({.entry = {}, .program = u"rsync"_s}), u"rsync"_s);
}

QTEST_MAIN(BackgroundTest)
#include "tst_background.moc"
