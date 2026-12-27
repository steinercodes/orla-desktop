#include "app_catalog.h"
#include "autostart.h"
#include "desktop_list.h"
#include "desktop_settings.h"
#include "fake_registry.h"
#include "other_shell.h"
#include "program_list.h"
#include "shortcut_list.h"
#include "system_facts.h"

#include <KSharedConfig>

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QScreen>
#include <QSignalSpy>
#include <QSysInfo>
#include <QTemporaryDir>
#include <QTest>
#include <QVersionNumber>

#include <memory>

using namespace Qt::StringLiterals;
using Orla::ShortcutList;

// What is behind the pages of the settings.
class SettingsServicesTest : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        auto registry = std::make_unique<FakeRegistry>();
        m_registry = registry.get();
        for (const Orla::Shortcut &shortcut : Orla::shortcutTable(Orla::digitRow({}))) {
            m_registry->setKeys(shortcut.action, shortcut.keys);
        }
        m_registry->owned[u"Overview"_s] = {QKeySequence(u"Meta+O"_s)}; // Of KWin, and not of the table.
        m_keys = std::make_unique<ShortcutList>(std::move(registry), Orla::digitRow({}));
        m_keys->setProperty("names", QVariantMap{{u"terminal"_s, u"Open Terminal"_s}});
    }

    void keysAreTheOnesOfTheRegistry()
    {
        QVERIFY(m_keys->isAvailable());
        QCOMPARE(m_keys->keys(u"terminal"_s), QStringList({u"Meta"_s, u"T"_s}));
        QCOMPARE(m_keys->keys(u"launch"_s), QStringList({u"Meta"_s, u"K"_s}));
        QVERIFY(m_keys->keys(u"unknown"_s).isEmpty());
        QVERIFY(m_keys->keys(QString()).isEmpty());
        QVERIFY(m_keys->customized().isEmpty());
        // Another program changes one.
        const int before = m_keys->revision();
        QSignalSpy updated(m_keys.get(), &ShortcutList::updated);
        m_registry->setKeys({.component = u"orla-shell"_s, .name = u"terminal"_s}, {});
        QCOMPARE(updated.count(), 1);
        QVERIFY(m_keys->revision() > before);
        QVERIFY(m_keys->keys(u"terminal"_s).isEmpty());
        QCOMPARE(m_keys->customized(), QStringList{u"terminal"_s});
    }

    // The one that is shown. The menu of applications also has Meta alone, and closing a window also has Alt+F4.
    void newKeyTakesThePlaceOfTheOneThatIsShown()
    {
        QVERIFY(m_keys->choose(u"close"_s, QKeySequence(u"Meta+Backspace"_s)));
        QVERIFY(Orla::haveSameKeys(m_registry->owned[u"Window Close"_s],
                                   {QKeySequence(u"Meta+Backspace"_s), QKeySequence(u"Alt+F4"_s)}));
        QCOMPARE(m_keys->customized(), QStringList{u"close"_s});
        QVERIFY(m_keys->choose(u"launch"_s, QKeySequence(u"Meta+J"_s)));
        QVERIFY(m_registry->owned[u"launch"_s].contains(QKeySequence(Qt::Key_Meta)));
        // The key of before is free now.
        QVERIFY(m_keys->choose(u"terminal"_s, QKeySequence(u"Meta+K"_s)));
        QCOMPARE(m_keys->keys(u"terminal"_s), QStringList({u"Meta"_s, u"K"_s}));
        // Its own key changes nothing.
        const int changes = m_registry->changes;
        QVERIFY(m_keys->choose(u"terminal"_s, QKeySequence(u"Meta+K"_s)));
        QCOMPARE(m_registry->changes, changes);
    }

    void keyInUseIsRefused_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QString>("reason");
        QTest::newRow("known to the page") << u"Meta+T"_s << u"“Open Terminal”"_s;
        QTest::newRow("of the compositor") << u"Meta+O"_s << u"“Title of Overview”"_s;
        QTest::newRow("a digit") << u"Meta+1"_s << u"“Title of Switch to Desktop 1”"_s;
        QTest::newRow("second key of another") << u"Alt+F4"_s << u"“Title of Window Close”"_s;
        QTest::newRow("of the applications") << u"Ctrl+C"_s << u"Meta or Alt"_s;
        QTest::newRow("a letter") << u"B"_s << u"Meta or Alt"_s;
    }
    void keyInUseIsRefused()
    {
        QFETCH(const QString, key);
        QFETCH(const QString, reason);
        QSignalSpy refused(m_keys.get(), &ShortcutList::refused);
        const QHash before = m_registry->owned;
        QVERIFY(!m_keys->choose(u"deskNew"_s, QKeySequence(key)));
        QCOMPARE(m_registry->owned, before);
        QCOMPARE(refused.count(), 1);
        QVERIFY2(refused[0][0].toString().contains(reason), qPrintable(refused[0][0].toString()));
    }

    void compositorThatDoesNotTakeAKeyIsNoticed()
    {
        m_registry->absent = u"terminal"_s;
        QSignalSpy refused(m_keys.get(), &ShortcutList::refused);
        QVERIFY(!m_keys->choose(u"terminal"_s, QKeySequence(u"Meta+J"_s)));
        QVERIFY(!m_keys->restore());
        QCOMPARE(refused.count(), 2);
    }

    void allKeysAreRestored()
    {
        QVERIFY(m_keys->choose(u"terminal"_s, QKeySequence(u"Meta+J"_s)));
        QVERIFY(m_keys->choose(u"deskNew"_s, QKeySequence(u"Meta+T"_s)));
        QVERIFY(m_keys->restore());
        QVERIFY(m_keys->customized().isEmpty());
        QCOMPARE(m_keys->keys(u"terminal"_s), QStringList({u"Meta"_s, u"T"_s}));
        QCOMPARE(m_registry->owned[u"Overview"_s], QList{QKeySequence(u"Meta+O"_s)});
    }

    // As in the window for development, which has no lock.
    void keysOfAProgramThatIsNotThereStay()
    {
        m_registry->away = {u"ksmserver"_s};
        m_registry->owned.remove(u"Lock Session"_s);
        QVERIFY(m_keys->customized().isEmpty());
        QVERIFY(m_keys->restore());
        QVERIFY(!m_registry->owned.contains(u"Lock Session"_s));
        m_registry->away.clear();
        QCOMPARE(m_keys->customized(), QStringList{u"lock"_s});
        QVERIFY(m_keys->restore());
        QVERIFY(m_keys->customized().isEmpty());
    }

    void nothingIsRecordedWithoutARegistry()
    {
        QQuickWindow window;
        m_keys->record(u"terminal"_s, nullptr);
        QVERIFY(m_keys->recording().isEmpty());
        m_keys->record(u"unknown"_s, &window);
        QVERIFY(m_keys->recording().isEmpty());
        m_registry->available = false;
        m_keys->record(u"terminal"_s, &window);
        QVERIFY(m_keys->recording().isEmpty());
        QVERIFY(m_keys->customized().isEmpty());
        m_registry->available = true;
        m_keys->record(u"terminal"_s, &window);
        QCOMPARE(m_keys->recording(), u"terminal"_s);
        m_keys->cancel();
        QVERIFY(m_keys->recording().isEmpty());
    }

    void programsStartWithTheOnesOfTheDock()
    {
        QStringList ids;
        for (const Orla::Program &program : m_programs->list()) {
            ids.append(program.id);
        }
        QCOMPARE(ids, QStringList({u"browser"_s, u"terminal"_s, u"other.desktop"_s, u"second.desktop"_s}));
        // They do not jump away from under the pointer when one is taken out of the dock.
        m_settings->setPinned(u"browser"_s, false);
        QCOMPARE(m_programs->list().at(0).id, u"browser"_s);
        QCOMPARE(m_programs->list().at(0).application, u"firefox.desktop"_s);
    }

    void placesOfTheDesignAreChosen()
    {
        QVERIFY(m_programs->isInOrla());
        QCOMPARE(names(m_programs->browsers()), QStringList({u"Firefox"_s, u"Second"_s}));
        QCOMPARE(names(m_programs->terminals()), QStringList{u"Alacritty"_s});
        QSignalSpy changed(m_programs.get(), &Orla::ProgramList::changed);
        QSignalSpy failed(m_programs.get(), &Orla::ProgramList::failed);
        m_programs->setBrowser(u"second.desktop"_s);
        QVERIFY(!changed.isEmpty());
        QCOMPARE(m_programs->browser(), u"second.desktop"_s);
        m_programs->setBrowser(u"not-installed.desktop"_s);
        QCOMPARE(failed.count(), 1);
        QCOMPARE(m_programs->browser(), u"second.desktop"_s);
        m_programs->setBrowser(u"firefox.desktop"_s);
        QCOMPARE(m_programs->browser(), u"firefox.desktop"_s);
        m_programs->setTerminal(u"other.desktop"_s);
        QCOMPARE(m_settings->terminal(), u"other.desktop"_s);
        QCOMPARE(m_programs->terminal(), u"other.desktop"_s);
        QCOMPARE(names(m_programs->terminals()), QStringList({u"Other"_s, u"Alacritty"_s}));
    }

    void programsOpenWithTheSession()
    {
        QSignalSpy changed(m_programs.get(), &Orla::ProgramList::atStartChanged);
        QSignalSpy failed(m_programs.get(), &Orla::ProgramList::failed);
        m_programs->setAtStart(u"firefox.desktop"_s, true);
        QCOMPARE(m_programs->atStart(), QStringList{u"firefox.desktop"_s});
        QCOMPARE(Orla::Autostart(m_directory.path()).applications(), QStringList{u"firefox.desktop"_s});
        m_programs->setAtStart(u"firefox.desktop"_s, false);
        QVERIFY(m_programs->atStart().isEmpty());
        QCOMPARE(changed.count(), 2);
        m_programs->setAtStart(u"not-installed.desktop"_s, true);
        QCOMPARE(failed.count(), 1);
        m_programs->open(u"not-installed.desktop"_s, nullptr);
        QCOMPARE(failed.count(), 2);
    }

    void desktopsComeFromTheShell()
    {
        auto shell = std::make_unique<OtherShell>();
        shell->state =
            uR"({"desktops": [{"id": "a", "name": "One", "windows": 2, "current": true}], "arranges": false})"_s;
        Orla::DesktopList desktops;
        QTRY_COMPARE(desktops.list().size(), 1);
        QVERIFY(desktops.isAvailable() && !desktops.arranges());
        QCOMPARE(desktops.list().at(0).toMap().value(u"windows"_s).toInt(), 2);
        shell->state = uR"({"desktops": [{"id": "a"}, {"id": "b"}], "arranges": true})"_s;
        Q_EMIT shell->StateChanged();
        QTRY_COMPARE(desktops.list().size(), 2);
        QVERIFY(desktops.arranges());

        desktops.add();
        desktops.rename(u"a"_s, u"My name"_s);
        desktops.move(u"b"_s, -1);
        desktops.remove(u"b"_s);
        desktops.arrange(u"grid"_s);
        QTRY_COMPARE(shell->asked,
                     QStringList({u"add"_s, u"rename a My name"_s, u"move b -1"_s, u"remove b"_s, u"arrange grid"_s}));
        // It ends, and another one comes.
        QSignalSpy refused(&desktops, &Orla::DesktopList::refused);
        shell.reset();
        QTRY_VERIFY(!desktops.isAvailable());
        QCOMPARE(desktops.list().size(), 2);
        desktops.add();
        QTRY_COMPARE(refused.count(), 1);
        shell = std::make_unique<OtherShell>();
        shell->state = uR"({"desktops": [{"id": "c"}], "arranges": true})"_s;
        QTRY_VERIFY(desktops.isAvailable());
        QTRY_COMPARE(desktops.list().size(), 1);
    }

    void damagedStateHasNoDesktops()
    {
        OtherShell shell;
        for (const QString &state : {u""_s, u"null"_s, u"[1"_s, uR"({"desktops": 3, "arranges": "x"})"_s}) {
            shell.state = state;
            Orla::DesktopList desktops;
            QTRY_VERIFY(!desktops.arranges());
            QVERIFY(desktops.list().isEmpty());
        }
    }

    void factsAreTheOnesOfTheComputer()
    {
        const Orla::SystemFacts facts;
        QVERIFY(QVersionNumber::fromString(Orla::SystemFacts::version()).majorVersion() >= 0);
        QVERIFY(!Orla::SystemFacts::version().isEmpty());
        QVERIFY(Orla::SystemFacts::processors().toInt() > 0);
        const QSize size = QGuiApplication::primaryScreen()->size();
        QCOMPARE(Orla::SystemFacts::screens(), u"%1 × %2"_s.arg(size.width()).arg(size.height()));
    }

    void initTestCase()
    {
        QVERIFY(qEnvironmentVariable("XDG_CONFIG_HOME").startsWith(QDir::tempPath()));
        m_config = KSharedConfig::openConfig(QString(), KConfig::SimpleConfig); // Only in memory.
        m_settings = std::make_unique<Orla::DesktopSettings>(m_config);
        m_settings->setPins({u"browser"_s, u"terminal"_s});
        m_programs = std::make_unique<Orla::ProgramList>(*m_settings, Orla::Autostart(m_directory.path()));
    }

private:
    static QStringList names(const QList<Orla::Program> &programs)
    {
        QStringList result;
        for (const Orla::Program &program : programs) {
            result.append(program.name);
        }
        return result;
    }

    QTemporaryDir m_directory;
    FakeRegistry *m_registry = nullptr;
    std::unique_ptr<ShortcutList> m_keys;
    KSharedConfig::Ptr m_config;
    std::unique_ptr<Orla::DesktopSettings> m_settings;
    std::unique_ptr<Orla::ProgramList> m_programs;
};

int main(int argc, char **argv)
{
    const QTemporaryDir directory;
    for (const char *name : {"DATA_HOME", "CONFIG_HOME", "CACHE_HOME", "DATA_DIRS", "CONFIG_DIRS"}) {
        const QString path = directory.filePath(QString::fromLatin1(name));
        QDir().mkpath(path);
        qputenv(QByteArray("XDG_").append(name).constData(), QFile::encodeName(path));
    }
    qputenv("XDG_CURRENT_DESKTOP", "Orla");
    const QString entries = directory.filePath(u"DATA_HOME/applications"_s);
    QDir().mkpath(entries);
    const QString browser = u"\nMimeType=x-scheme-handler/http;"_s;
    for (const auto &[id, name, more] :
         {std::tuple(u"firefox"_s, u"Firefox"_s, browser), std::tuple(u"second"_s, u"Second"_s, browser),
          std::tuple(u"Alacritty"_s, u"Alacritty"_s, u"\nCategories=TerminalEmulator;"_s),
          std::tuple(u"other"_s, u"Other"_s, QString())}) {
        QFile file(entries + u'/' + id + ".desktop"_L1);
        if (!file.open(QIODevice::WriteOnly)) {
            return 1;
        }
        file.write(u"[Desktop Entry]\nType=Application\nName=%1\nExec=/bin/true%2\n"_s.arg(name, more).toUtf8());
    }
    const QGuiApplication application(argc, argv);
    SettingsServicesTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_settings_services.moc"
