#include "autostart.h"
#include "desktop_settings.h"
#include "fake_workspace.h"
#include "file_types.h"
#include "pointer_size.h"
#include "shell.h"
#include "shell_commands.h"

#include <QDBusConnection>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <memory>

using namespace Qt::StringLiterals;
using Orla::AppEntry;

// What the shell decides, with a compositor that only exists here and applications that main() invents.
class ShellTest : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        m_config = KSharedConfig::openConfig(QString(), KConfig::SimpleConfig); // Only in memory.
        m_settings = std::make_unique<Orla::DesktopSettings>(m_config);
        auto workspace = std::make_unique<FakeWorkspace>();
        m_workspace = workspace.get();
        m_shell =
            std::make_unique<Orla::Shell>(std::make_unique<Orla::AppCatalog>(), std::move(workspace), *m_settings);
    }
    void cleanup()
    {
        m_shell.reset();
        m_settings.reset();
        m_config.reset(); // KConfig gives the same one again while it is in use.
    }

    void dockHasThePinnedOnesFirst()
    {
        QCOMPARE(names(dock()), QStringList({u"Firefox"_s, u"Alacritty"_s}));
        QVERIFY(dock().at(0).pinned && dock().at(0).windows.isEmpty());
        QCOMPARE(dock().at(0).id, u"browser"_s);
        m_workspace->add(u"w1"_s, u"notes"_s);
        m_workspace->add(u"w2"_s, u"firefox"_s);
        m_workspace->add(u"w3"_s, u"notes"_s);
        m_workspace->add(u"w4"_s, u"something.unknown"_s);
        QCOMPARE(names(dock()), QStringList({u"Firefox"_s, u"Alacritty"_s, u"Notes"_s, u"something.unknown"_s}));
        QCOMPARE(m_shell->applicationCount(), 4);
        QCOMPARE(dock().at(2).windows, QStringList({u"w3"_s, u"w1"_s})); // The most recently used first.
        QVERIFY(dock().at(3).active);
        QVERIFY(dock().at(3).application.isEmpty() && dock().at(3).pin.isEmpty());
        m_settings->setPinned(u"notes.desktop"_s, true);
        QCOMPARE(names(dock()), QStringList({u"Firefox"_s, u"Alacritty"_s, u"Notes"_s, u"something.unknown"_s}));
        m_workspace->close(u"w1"_s);
        m_workspace->close(u"w3"_s);
        QCOMPARE(names(dock()), QStringList({u"Firefox"_s, u"Alacritty"_s, u"Notes"_s, u"something.unknown"_s}));
        m_settings->setPinned(u"browser"_s, false);
        QCOMPARE(names(dock()), QStringList({u"Alacritty"_s, u"Notes"_s, u"Firefox"_s, u"something.unknown"_s}));
    }

    void dockWithNamesHasTheWindowsOfThisDesktop()
    {
        m_settings->useStyle(u"cais"_s);
        m_workspace->add(u"w1"_s, u"notes"_s, {u"one"_s});
        m_workspace->add(u"w2"_s, u"notes"_s, {u"two"_s});
        m_workspace->add(u"w3"_s, u"firefox"_s, {u"one"_s});
        // The place of the browser is taken by its window.
        QCOMPARE(names(dock()), QStringList({u"Alacritty"_s, u"Title of w1"_s, u"Title of w3"_s}));
        QVERIFY(!dock().at(0).labelled && dock().at(1).labelled);
        QCOMPARE(dock().at(1).windows, QStringList{u"w1"_s});
        m_shell->activateDesktop(u"two"_s);
        QCOMPARE(names(dock()), QStringList({u"Firefox"_s, u"Alacritty"_s, u"Title of w2"_s}));
    }

    void clickOnTheDockBringsOrPutsAway()
    {
        m_workspace->add(u"w1"_s, u"notes"_s);
        m_workspace->add(u"w2"_s, u"firefox"_s);
        m_shell->use(entry(u"Notes"_s), nullptr);
        m_shell->use(entry(u"Notes"_s), nullptr);
        m_shell->use(entry(u"Notes"_s), nullptr);
        QCOMPARE(taken(), QStringList({u"activate w1"_s, u"minimize w1"_s, u"activate w1"_s}));
        // With several windows, from one to the next.
        m_workspace->add(u"w3"_s, u"notes"_s);
        m_workspace->add(u"w4"_s, u"notes"_s);
        for (int click = 0; click < 3; ++click) {
            m_shell->use(entry(u"Notes"_s), nullptr);
        }
        QCOMPARE(taken(), QStringList({u"activate w1"_s, u"activate w3"_s, u"activate w4"_s}));
    }

    void clickWithoutAWindowOpensTheApplication()
    {
        const QString output = qEnvironmentVariable("ORLA_TEST_OUTPUT");
        m_shell->use(entry(u"Alacritty"_s), nullptr);
        QTRY_VERIFY(QFile::exists(output));
        QVERIFY(taken().isEmpty());
        QSignalSpy message(m_shell.get(), &Orla::Shell::message);
        m_shell->open({.id = u"x"_s, .application = u"gone.desktop"_s, .name = u"Gone"_s}, nullptr);
        QCOMPARE(message.count(), 1);
        QVERIFY(message.at(0).at(0).toString().contains(u"Gone"_s));
        // A place of the design without an application explains itself.
        m_shell->open({.id = u"browser"_s, .pin = u"browser"_s, .name = u"Browser"_s, .available = false}, nullptr);
        QCOMPARE(message.count(), 2);
    }

    // Spec 0020, R3: a disc has the name that its owner gave it.
    void folderOfADisc()
    {
        const QString output = qEnvironmentVariable("ORLA_TEST_OUTPUT") + "-address"_L1;
        QFile::remove(output);
        m_shell->openFolder(QUrl::fromLocalFile(u"/run/media/me/A $(touch pwned) 'b' %U"_s), nullptr);
        QTRY_VERIFY(QFileInfo(output).size() > 0);
        QFile file(output);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(file.readAll()), u"/run/media/me/A $(touch pwned) 'b' %U\n"_s);
    }

    void largePointerGivesTheSizeOfBeforeBack()
    {
        const QString path = QString::fromLocal8Bit(qgetenv("XDG_CONFIG_HOME")) + "/kcminputrc"_L1;
        const auto stored = [&path] {
            return KConfig(path, KConfig::SimpleConfig).group(u"Mouse"_s).readEntry("cursorSize", u"none"_s);
        };
        for (const QString &before : {u"none"_s, u"32"_s}) {
            if (before != "none"_L1) {
                KConfig file(path, KConfig::SimpleConfig);
                file.group(u"Mouse"_s).writeEntry("cursorSize", before);
                file.group(u"Mouse"_s).writeEntry("cursorTheme", "other");
                QVERIFY(file.syncNow());
            }
            Orla::PointerSize().setBig(false);
            QCOMPARE(stored(), before);
            Orla::PointerSize().setBig(true);
            Orla::PointerSize().setBig(true);
            QCOMPARE(stored(), u"48"_s);
            QVERIFY(Orla::PointerSize().isBig()); // Also in the next session.
            Orla::PointerSize().setBig(false);
            QCOMPARE(stored(), before);
        }
        QCOMPARE(KConfig(path, KConfig::SimpleConfig).group(u"Mouse"_s).readEntry("cursorTheme"), u"other"_s);
    }

    void applicationStaysActiveWhileTheShellHasTheKeyboard()
    {
        auto bar = std::make_unique<QWindow>();
        bar->show();
        bar->requestActivate();
        QTRY_COMPARE(QGuiApplication::focusWindow(), bar.get());
        m_workspace->add(u"w1"_s, u"notes"_s);
        m_workspace->deactivate();
        QTest::qWait(250);
        QCOMPARE(m_shell->activeWindow().id, u"w1"_s);
        QCOMPARE(m_shell->activeApplication().name, u"Notes"_s);
        m_shell->returnKeyboard();
        QCOMPARE(taken(), QStringList{u"activate w1"_s});
        m_workspace->deactivate();
        bar.reset();
        QTRY_COMPARE(QGuiApplication::focusWindow(), nullptr);
        QTRY_VERIFY(m_shell->activeWindow().id.isEmpty());
        QVERIFY(m_shell->activeApplication().id.isEmpty());
        // Still the last one, but not one that nobody sees.
        m_shell->returnKeyboard();
        QCOMPARE(taken(), QStringList{u"activate w1"_s});
        m_shell->setMinimized(u"w1"_s, true);
        taken();
        m_shell->returnKeyboard();
        QVERIFY(taken().isEmpty());
    }
    void minimizedWindowIsNotActive()
    {
        m_workspace->add(u"w1"_s, u"notes"_s);
        m_shell->setMinimized(u"w1"_s, true);
        QVERIFY(m_shell->activeWindow().id.isEmpty());
    }

    void dockIsCoveredByWindowsOfThisDesktop()
    {
        m_workspace->add(u"w1"_s, u"notes"_s, {u"one"_s});
        m_workspace->open[0].geometry = QRect(100, 100, 500, 750);
        Q_EMIT m_workspace->changed();
        QVERIFY(m_shell->isCovered(QRect(0, 820, 1440, 80)));
        QVERIFY(!m_shell->isCovered(QRect(0, 850, 1440, 50)));
        m_shell->activateDesktop(u"two"_s);
        QVERIFY(!m_shell->isCovered(QRect(0, 820, 1440, 80)));
        m_shell->activateDesktop(u"one"_s);
        m_shell->setMinimized(u"w1"_s, true);
        QVERIFY(!m_shell->isCovered(QRect(0, 820, 1440, 80)));
    }

    void desktopsAreSteppedWithoutGoingAround()
    {
        m_shell->stepDesktop(-1);
        QVERIFY(taken().isEmpty());
        m_shell->stepDesktop(1);
        m_shell->stepDesktop(1);
        QCOMPARE(taken(), QStringList{u"desktop two"_s});
        m_shell->addDesktop();
        QCOMPARE(m_shell->desktopCount(), 3);
        QCOMPARE(taken(), QStringList{u"add Desktop 3"_s});
        // It comes to the front, as soon as the compositor has it.
        QCoreApplication::processEvents();
        QCOMPARE(taken(), QStringList{u"desktop Desktop 3"_s});
        Orla::WindowInfo window{.id = u"w"_s, .desktops = {u"one"_s}};
        QCOMPARE(m_shell->otherDesktops(window).size(), 2);
        window.desktops.clear(); // On all of them, so it can go to any.
        QCOMPARE(m_shell->otherDesktops(window).size(), 3);
    }

    void windowsThatOpenAreTold()
    {
        const QSignalSpy opened(m_shell.get(), &Orla::Shell::windowOpened);
        m_workspace->add(u"w1"_s, u"notes"_s);
        QCOMPARE(opened.count(), 1);
        m_workspace->add(u"w2"_s, u"notes"_s, {u"two"_s});
        QCOMPARE(opened.count(), 2);
        // Not what happens to one that is already there, nor when it closes.
        m_workspace->setMinimized(u"w1"_s, true);
        m_workspace->activate(u"w1"_s);
        m_shell->activateDesktop(u"two"_s);
        m_workspace->open.removeFirst();
        Q_EMIT m_workspace->changed();
        QCOMPARE(opened.count(), 2);
    }

    void desktopsAreToldToOtherPrograms()
    {
        m_workspace->add(u"w1"_s, u"notes"_s, {u"one"_s});
        m_workspace->add(u"w2"_s, u"notes"_s); // On all of them.
        QSignalSpy changed(m_shell.get(), &Orla::Shell::changed);
        const auto state = [](const char *id, const char *name, int windows, bool current) {
            return QVariantMap{{u"id"_s, id}, {u"name"_s, name}, {u"windows"_s, windows}, {u"current"_s, current}};
        };
        QCOMPARE(m_shell->desktopStates(),
                 QVariantList({state("one", "Desktop 1", 2, true), state("two", "Desktop 2", 1, false)}));
        m_shell->activateDesktop(u"two"_s);
        QVERIFY(!changed.isEmpty());
        QCOMPARE(m_shell->desktopStates(),
                 QVariantList({state("one", "Desktop 1", 2, false), state("two", "Desktop 2", 1, true)}));
    }

    void settingsChangeTheDesktops()
    {
        // Behind: the person is looking at the settings.
        m_shell->addDesktopBehind();
        QCoreApplication::processEvents();
        QCOMPARE(taken(), QStringList{u"add Desktop 3"_s});
        // A name is not given twice.
        m_workspace->places.removeFirst();
        Q_EMIT m_workspace->changed();
        m_shell->addDesktopBehind();
        QCOMPARE(taken(), QStringList{u"add Desktop 4"_s});
        m_shell->renameDesktop(u"two"_s, u"Work"_s);
        QCOMPARE(taken(), QStringList{u"rename two to Work"_s});
        m_settings->setDesktopWallpaper(u"two"_s, u"serra"_s);
        m_shell->removeDesktop(u"two"_s);
        QCOMPARE(taken(), QStringList{u"remove two"_s});
        QVERIFY(!m_settings->desktopWallpapers().contains(u"two"_s));
        m_workspace->places = {{.id = u"two"_s, .name = u"Last"_s}};
        Q_EMIT m_workspace->changed();
        m_shell->removeDesktop(u"two"_s);
        QVERIFY(taken().isEmpty());
    }

    void commandsAreChecked()
    {
        Orla::ShellCommands commands;
        QSignalSpy renamed(&commands, &Orla::ShellCommands::desktopNameRequested);
        QSignalSpy told(&commands, &Orla::ShellCommands::StateChanged);
        commands.RenameDesktop(u"one"_s, u"  \n\t "_s);
        QVERIFY(renamed.isEmpty());
        commands.RenameDesktop(u"one"_s, u" My \n work "_s);
        QCOMPARE(renamed.takeFirst(), QVariantList({u"one"_s, u"My work"_s}));
        commands.RenameDesktop(u"one"_s, QString(500, u'x'));
        QCOMPARE(renamed.takeFirst().at(1).toString().size(), Orla::ShellCommands::longestName);
        commands.setState(u"{}"_s);
        commands.setState(u"{}"_s);
        QCOMPARE(told.count(), 1);
        QCOMPARE(commands.State(), u"{}"_s);
    }

    void applicationsOpenOnlyWhenTheSessionStarts()
    {
        const QString output = qEnvironmentVariable("ORLA_TEST_OUTPUT");
        QVERIFY(!QFile::exists(output) || QFile::remove(output));
        QVERIFY(Orla::Autostart().add(Orla::AppCatalog(), u"Alacritty.desktop"_s));
        QTest::qWait(300);
        QVERIFY(!QFile::exists(output));
        m_shell->openAtStart();
        QTRY_VERIFY(QFile::exists(output));
        // One that is no longer installed does not stop the others.
        QVERIFY(QFile::remove(output));
        QFile gone(Orla::Autostart::defaultDirectory() + "/orla-Aaa.desktop"_L1);
        QVERIFY(gone.open(QIODevice::WriteOnly));
        gone.write("[Desktop Entry]\nType=Application\nX-Orla-Application=Aaa.desktop\n");
        gone.close();
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"did not open together with the session.*Aaa"_s));
        m_shell->openAtStart();
        QTRY_VERIFY(QFile::exists(output));
        QVERIFY(QDir(Orla::Autostart::defaultDirectory()).removeRecursively());
    }

    void windowGoesToANewDesktop()
    {
        m_shell->moveToNew(u"w1"_s);
        QCoreApplication::processEvents();
        QCOMPARE(taken(), QStringList({u"add Desktop 3"_s, u"move w1 to Desktop 3"_s, u"desktop Desktop 3"_s}));
        // Only that one: another program may add a desktop too.
        m_workspace->addDesktop(u"Other"_s);
        QCoreApplication::processEvents();
        QCOMPARE(taken(), QStringList{u"add Other"_s});
        // The compositor makes no more than 25, and the window does not go to one that comes later.
        while (m_workspace->desktops().size() < 25) {
            m_workspace->addDesktop(QString::number(m_workspace->desktops().size()));
        }
        QCoreApplication::processEvents();
        (void)taken();
        m_shell->moveToNew(u"w1"_s);
        QCoreApplication::processEvents();
        QCOMPARE(taken(), QStringList());
    }

    void positionInAWindowIsOnAMonitor()
    {
        m_shell->outputs()->setOutputs({{.name = u"DP-1"_s, .geometry = {0, 0, 1440, 900}},
                                        {.name = u"DP-2"_s, .geometry = {1440, 100, 1920, 1080}}});
        m_workspace->add(u"w1"_s, u"notes"_s);
        m_workspace->open[0].geometry = QRect(1300, 200, 600, 400);
        Q_EMIT m_workspace->changed();
        QCOMPARE(m_shell->locate(u"w1"_s, {40, 20}),
                 (Orla::ScreenPart{.output = u"DP-1"_s, .area = {1340, 220, 1, 1}}));
        QCOMPARE(m_shell->locate(u"w1"_s, {300.6, 20}),
                 (Orla::ScreenPart{.output = u"DP-2"_s, .area = {161, 120, 1, 1}}));
        QCOMPARE(m_shell->locate(u"w1"_s, {300, -150}), Orla::ScreenPart()); // Above the second monitor.
        QCOMPARE(m_shell->locate(u"gone"_s, {40, 20}), Orla::ScreenPart());
        QCOMPARE(m_shell->applicationOf(u"w1"_s).name, u"Notes"_s);
        QCOMPARE(m_shell->applicationOf(u"gone"_s).name, QString());
    }

    void menuFindsApplications()
    {
        // The first ones are applications of Orla, and none of them is here.
        QCOMPARE(names(m_shell->favorites()), QStringList());
        m_settings->setFavorite(u"browser"_s, true);
        QCOMPARE(names(m_shell->favorites()), QStringList{u"Firefox"_s});
        QCOMPARE(names(m_shell->applications({})),
                 QStringList({u"Alacritty"_s, u"Firefox"_s, u"Folders"_s, u"Notes"_s}));
        QCOMPARE(names(m_shell->applications(u"nótes"_s)), QStringList{u"Notes"_s});
        QSignalSpy changed(m_shell.get(), &Orla::Shell::applicationsChanged);
        m_settings->setFavorite(u"notes.desktop"_s, true);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(names(m_shell->favorites()), QStringList({u"Firefox"_s, u"Notes"_s}));
        // By itself too, from before it was the default one.
        m_settings->setFavorite(u"firefox.desktop"_s, true);
        QCOMPARE(names(m_shell->favorites()), QStringList({u"Firefox"_s, u"Notes"_s}));
        m_settings->setFavorite(u"browser"_s, false);
        QCOMPARE(names(m_shell->favorites()), QStringList({u"Notes"_s, u"Firefox"_s}));
        QVERIFY(m_shell->favorites().last().favorite);
        QCOMPARE(m_shell->nameOfPin(u"firefox.desktop"_s), u"browser"_s);
        QCOMPARE(m_shell->nameOfPin(u"browser"_s), u"browser"_s);
        QCOMPARE(m_shell->nameOfPin(u"notes.desktop"_s), u"notes.desktop"_s);
    }

    // Spec 0018, R2: who sent a notice, which only says it by a name.
    void senderIsAnApplication()
    {
        const auto named = [this](const QString &entry, const QString &name) {
            return m_shell->applicationNamed(entry, name).application;
        };
        QCOMPARE(named(u"firefox"_s, u"Whatever"_s), u"firefox.desktop"_s);
        QCOMPARE(named(u"firefox.desktop"_s, {}), u"firefox.desktop"_s);
        // Many programs only say their name, in any case.
        QCOMPARE(named({}, u"NOTES"_s), u"notes.desktop"_s);
        QCOMPARE(named(u"gone"_s, u"Notes"_s), u"notes.desktop"_s);
        for (const auto &[entry, name] : {std::pair(u""_s, u""_s), std::pair(u"gone"_s, u"Backup"_s),
                                          std::pair(u"../firefox"_s, u""_s), std::pair(u"/etc/passwd"_s, u"%1"_s)}) {
            QCOMPARE(named(entry, name), QString());
        }
        QCOMPARE(m_shell->application(u"notes.desktop"_s).name, u"Notes"_s);
        QVERIFY(m_shell->application(u"gone.desktop"_s).id.isEmpty() && m_shell->application({}).id.isEmpty());
    }

    void noticeLeadsToItsApplication()
    {
        m_workspace->add(u"w1"_s, u"notes"_s);
        m_workspace->add(u"w2"_s, u"notes"_s);
        m_workspace->add(u"w3"_s, u"firefox"_s);
        // Never puts a window away, not even the active one.
        m_shell->turnTo(u"notes.desktop"_s, {});
        m_shell->turnTo(u"notes.desktop"_s, {});
        m_shell->turnTo(u"gone.desktop"_s, {});
        m_shell->turnTo({}, {});
        QCOMPARE(taken(), QStringList({u"activate w2"_s, u"activate w2"_s}));
        const QString output = qEnvironmentVariable("ORLA_TEST_OUTPUT");
        QFile::remove(output);
        m_shell->turnTo(u"Alacritty.desktop"_s, {});
        QTRY_VERIFY(QFile::exists(output));
    }

    void addressOpensInTheBrowser()
    {
        const QString output = qEnvironmentVariable("ORLA_TEST_OUTPUT") + "-address"_L1;
        m_shell->openAddress(u"https://check.example/a?b=c&d=$HOME"_s, nullptr);
        const auto written = [&output] {
            QFile file(output);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        QTRY_COMPARE(written(), "https://check.example/a?b=c&d=$HOME\n");
    }

    void leavingClosesTheApplicationsFirst()
    {
        QCOMPARE(endOf([this] { m_shell->leave(); }), 0);
        m_workspace->add(u"w1"_s, u"notes"_s);
        m_workspace->add(u"w2"_s, u"firefox"_s);
        QCOMPARE(endOf([this] { m_shell->leave(); }), 0);
        QCOMPARE(taken(), QStringList({u"close w1"_s, u"close w2"_s}));
    }
    void leavingWaitsForAnUnsavedDocument()
    {
        m_workspace->add(u"w1"_s, u"notes"_s);
        m_workspace->stubborn = {u"w1"_s};
        QSignalSpy message(m_shell.get(), &Orla::Shell::message);
        QCOMPARE(endOf([this] { m_shell->leave(); }, 6000), stillOpen);
        QCOMPARE(message.count(), 1);
        QCOMPARE(endOf([this] { m_shell->leave(); }), 0);
    }
    // The end of the session would leave half of a file there.
    void leavingWaitsForTheFiles()
    {
        m_shell->setMovingFiles(true);
        QTimer::singleShot(300, m_shell.get(), [this] { m_shell->setMovingFiles(false); });
        QElapsedTimer time;
        time.start();
        QCOMPARE(endOf([this] { m_shell->leave(); }, 3000), 0);
        QVERIFY(time.elapsed() >= 250);

        // The application of the files goes on after its last window.
        const auto end = qScopeGuard([] { QDBusConnection::disconnectFromBus(u"files"_s); });
        QDBusConnection files = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"files"_s);
        QVERIFY(files.registerService(u"org.orla.Files"_s));
        m_workspace->add(u"w1"_s, u"org.orla.Files"_s);
        QSignalSpy message(m_shell.get(), &Orla::Shell::message);
        QCOMPARE(endOf([this] { m_shell->leave(); }, 6000), stillOpen);
        QCOMPARE(taken(), QStringList(u"close w1"_s));
        QCOMPARE(message.count(), 1);
        QVERIFY(message.first().first().toString().contains("Files are still"_L1));
        // Another shell, after the first one failed, also sees it.
        m_shell = std::make_unique<Orla::Shell>(std::make_unique<Orla::AppCatalog>(), std::make_unique<FakeWorkspace>(),
                                                *m_settings);
        QTest::qWait(100);
        QTimer::singleShot(300, m_shell.get(), [&files] { files.unregisterService(u"org.orla.Files"_s); });
        time.restart();
        QCOMPARE(endOf([this] { m_shell->leave(); }, 3000), 0);
        QVERIFY(time.elapsed() >= 250);
        // Asked again, it does not wait.
        m_shell->setMovingFiles(true);
        QCOMPARE(endOf([this] { m_shell->leave(); }, 6000), stillOpen);
        QCOMPARE(endOf([this] { m_shell->leave(); }), 0);
    }

private:
    static constexpr int stillOpen = 99;

    // The exit code of the program after this, or that it goes on.
    template <typename Action>
    static int endOf(Action action, int patience = 500)
    {
        QTimer::singleShot(0, qApp, action);
        QTimer limit;
        limit.setSingleShot(true);
        limit.callOnTimeout([] { QCoreApplication::exit(stillOpen); });
        limit.start(patience);
        return QCoreApplication::exec();
    }
    static QStringList names(const QList<AppEntry> &entries)
    {
        QStringList result;
        for (const AppEntry &entry : entries) {
            result.append(entry.name);
        }
        return result;
    }
    [[nodiscard]] QList<AppEntry> dock() const
    {
        QList<AppEntry> result;
        const QAbstractItemModel *model = m_shell->dock();
        for (int row = 0; row < model->rowCount(); ++row) {
            result.append(model->index(row, 0).data(Qt::UserRole).value<AppEntry>());
        }
        return result;
    }
    [[nodiscard]] AppEntry entry(const QString &name) const
    {
        for (const AppEntry &entry : dock()) {
            if (entry.name == name) {
                return entry;
            }
        }
        return {};
    }
    QStringList taken()
    {
        return std::exchange(m_workspace->asked, {});
    }

    KSharedConfig::Ptr m_config;
    std::unique_ptr<Orla::DesktopSettings> m_settings;
    std::unique_ptr<Orla::Shell> m_shell;
    FakeWorkspace *m_workspace = nullptr;
};

int main(int argc, char **argv)
{
    const QTemporaryDir directory;
    for (const char *name : {"DATA_HOME", "CONFIG_HOME", "CACHE_HOME", "DATA_DIRS", "CONFIG_DIRS"}) {
        qputenv(QByteArray("XDG_").append(name).constData(),
                QFile::encodeName(directory.filePath(QString::fromLatin1(name))));
    }
    const QString entries = directory.filePath(u"DATA_HOME/applications"_s);
    QDir().mkpath(entries);
    if (!writeFileTypes(directory.filePath(u"DATA_HOME"_s), {{"inode/directory", {}}})) {
        return 1;
    }
    qputenv("ORLA_TEST_OUTPUT", QFile::encodeName(directory.filePath(u"opened"_s)));
    // It writes what it gets.
    const QString browser = directory.filePath(u"browser"_s);
    if (QFile script(browser); !script.open(QIODevice::WriteOnly) ||
                               script.write("printf '%s\\n' \"$@\" > \"$ORLA_TEST_OUTPUT-address\"\n") < 0) {
        return 1;
    }
    const QString folders = u"\nMimeType=inode/directory;\nCategories=FileManager;"_s;
    for (const auto &[id, name, command] :
         {std::tuple(u"firefox"_s, u"Firefox"_s, "/bin/sh " + browser + " %u"_L1),
          std::tuple(u"notes"_s, u"Notes"_s, u"/bin/true"_s),
          std::tuple(u"folders"_s, u"Folders"_s, "/bin/sh " + browser + " %u"_L1 + folders),
          std::tuple(u"Alacritty"_s, u"Alacritty"_s, "/bin/touch " + directory.filePath(u"opened"_s))}) {
        QFile file(entries + u'/' + id + ".desktop"_L1);
        if (!file.open(QIODevice::WriteOnly)) {
            return 1;
        }
        file.write(u"[Desktop Entry]\nType=Application\nName=%1\nExec=%2\n"_s.arg(name, command).toUtf8());
    }
    const QGuiApplication application(argc, argv);
    QCoreApplication::setQuitLockEnabled(false);
    QGuiApplication::setQuitOnLastWindowClosed(false);
    ShellTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_shell.moc"
