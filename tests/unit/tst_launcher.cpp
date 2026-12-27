#include "app_catalog.h"
#include "app_identity.h"
#include "app_search.h"
#include "autostart.h"
#include "default_applications.h"
#include "file_types.h"
#include "launch_command.h"
#include "own_group.h"

#include <KService>

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using Orla::Application;
using Orla::Applications;
using Orla::LaunchProblem;

Q_DECLARE_METATYPE(LaunchProblem)

namespace
{
QStringList names(const Applications &applications)
{
    QStringList result;
    for (const Application &application : applications) {
        result.append(application.name);
    }
    return result;
}
} // namespace

// Answers as the one of the session would, on the bus of the test.
class FakeSystemd : public QDBusVirtualObject
{
public:
    QList<QDBusMessage> asked;

    [[nodiscard]] QString introspect(const QString & /*path*/) const override
    {
        return {};
    }
    bool handleMessage(const QDBusMessage &message, const QDBusConnection &connection) override
    {
        asked.append(message);
        return connection.send(
            message.createReply(QVariant::fromValue(QDBusObjectPath("/org/freedesktop/systemd1/job/1"))));
    }
};

// Only sees the desktop entries that it writes: main() gives it directories of its own.
class LauncherTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(qEnvironmentVariable("XDG_DATA_HOME").startsWith(QDir::tempPath()));
        QVERIFY(QDir().mkpath(entries()));
        QVERIFY(writeFileTypes(qEnvironmentVariable("XDG_DATA_HOME"), {{"inode/directory", {}}}));
        m_program = m_directory.filePath(u"program"_s);
        QFile program(m_program);
        QVERIFY(program.open(QIODevice::WriteOnly));
        program.write(
            "#!/bin/sh\n"
            "{ echo \"$#\"; printf '%s\\n' \"$@\"; echo \"token=$XDG_ACTIVATION_TOKEN\"; pwd; } > \"$1.new\"\n"
            "mv \"$1.new\" \"$1\"\n");
        QVERIFY(program.setPermissions(program.permissions() | QFile::ExeOwner));
        QFile broken(m_directory.filePath(u"broken-program"_s));
        QVERIFY(broken.open(QIODevice::WriteOnly));
        broken.write("#!/nonexistent/interpreter\n");
        QVERIFY(broken.setPermissions(broken.permissions() | QFile::ExeOwner));

        // All of them before the database is read, because it looks for changes only from time to time.
        write(u"one"_s, u"Name=Óne\nComment=First\nIcon=some-icon\nExec=/bin/true"_s);
        write(u"zebra"_s, u"Name=zebra\nExec=/bin/true"_s);
        write(u"other-desktop"_s, u"Name=Other\nExec=/bin/true\nOnlyShowIn=KDE;"_s);
        write(u"firefox"_s, u"Name=Firefox\nIcon=firefox\nExec=/bin/true %u\nMimeType=x-scheme-handler/http;"_s);
        write(u"chosen"_s, u"Name=Chosen\nExec=/bin/true %u\nMimeType=x-scheme-handler/http;"_s);
        write(u"hidden-browser"_s, u"Name=Hidden browser\nNoDisplay=true\nExec=/bin/true %u"_s);
        // Many programs open folders, and only some of them show what is inside.
        write(u"editor"_s, u"Name=Editor\nCategories=Development;\nExec=/bin/true %F\nMimeType=inode/directory;"_s);
        write(u"folders"_s,
              u"Name=Folders\nCategories=System;FileManager;\nExec=/bin/true %U\nMimeType=inode/directory;"_s);
        const QString terminal = u"Name=%1\nIcon=%1\nCategories=TerminalEmulator;\nExec=%2 %3"_s;
        write(u"Alacritty"_s, terminal.arg(u"Alacritty"_s, m_program, terminalOutput()));
        write(u"org.gnome.Ptyxis"_s, terminal.arg(u"Ptyxis"_s, m_program, terminalOutput()));
        write(u"org.orla.Sample"_s,
              u"Name=Sample\nIcon=org.orla.Sample\nExec=%1 \"%2\""_s.arg(m_program, plainOutput()));
        const QString hidden = u"Name=Hidden\nNoDisplay=true\nExec="_s;
        write(u"start"_s, hidden + u"%1 \"%2\" \"a;b\" %U\nPath=/usr"_s.arg(m_program, plainOutput()));
        write(u"text"_s, hidden + u"/bin/true \"one two\" %F\nTerminal=true"_s);
        write(u"gone"_s, hidden + u"/nonexistent/program"_s);
        write(u"shell"_s, hidden + u"/bin/true; touch %1"_s.arg(m_directory.filePath(u"pwned"_s)));
        write(u"broken"_s, hidden + broken.fileName());
    }

    void commandIsSplitWithoutAShell_data()
    {
        QTest::addColumn<QString>("exec");
        QTest::addColumn<QStringList>("arguments");
        QTest::newRow("plain") << u"/bin/true one two"_s << QStringList{u"/bin/true"_s, u"one"_s, u"two"_s};
        QTest::newRow("quotes") << u"/bin/true \"one two\" three"_s
                                << QStringList{u"/bin/true"_s, u"one two"_s, u"three"_s};
        QTest::newRow("no files") << u"/bin/true %U --end"_s << QStringList{u"/bin/true"_s, u"--end"_s};
        QTest::newRow("name") << u"/bin/true --title %c"_s << QStringList{u"/bin/true"_s, u"--title"_s, u"Some name"_s};
        QTest::newRow("icon") << u"/bin/true %i"_s << QStringList{u"/bin/true"_s, u"--icon"_s, u"some-icon"_s};
        QTest::newRow("percent") << u"/bin/true 100%%"_s << QStringList{u"/bin/true"_s, u"100%"_s};
        // The program itself asks for a shell. That is its choice, and nothing of the entry is added to it.
        QTest::newRow("own shell") << u"/bin/sh -c \"sleep 3 && true\""_s
                                   << QStringList{u"/bin/sh"_s, u"-c"_s, u"sleep 3 && true"_s};
    }
    void commandIsSplitWithoutAShell()
    {
        QFETCH(QString, exec);
        const auto command = Orla::launchCommand(KService(u"Some name"_s, exec, u"some-icon"_s), {});
        QVERIFY(command.has_value());
        QTEST(*command, "arguments");
    }

    void nameCannotAddArguments()
    {
        const QString name = u"A \"; touch pwned; $(touch pwned) `touch pwned` ' %U"_s;
        const auto command = Orla::launchCommand(KService(name, u"/bin/true %c end"_s, QString()), {});
        QVERIFY(command.has_value());
        QCOMPARE(*command, QStringList({u"/bin/true"_s, name, u"end"_s}));
    }

    void badCommandIsRefused_data()
    {
        QTest::addColumn<QString>("exec");
        QTest::addColumn<LaunchProblem>("problem");
        for (const char *exec : {"/bin/true; touch pwned", "/bin/true && touch pwned", "/bin/true | tee pwned",
                                 "/bin/true > pwned", "/bin/true $(touch pwned)", "/bin/true \"$(touch pwned)\"",
                                 "/bin/true `touch pwned`", "/bin/true $HOME", "/bin/true \"open", "/bin/true &"}) {
            QTest::newRow(exec) << QString::fromLatin1(exec) << LaunchProblem::InvalidCommand;
        }
        QTest::newRow("empty") << QString() << LaunchProblem::NoCommand;
        QTest::newRow("spaces") << u"   "_s << LaunchProblem::NoCommand;
        QTest::newRow("missing path") << u"/nonexistent/program"_s << LaunchProblem::MissingProgram;
        QTest::newRow("missing name") << u"orla-nonexistent-program --x"_s << LaunchProblem::MissingProgram;
        QTest::newRow("not a program") << u"/etc/passwd"_s << LaunchProblem::MissingProgram;
    }
    void badCommandIsRefused()
    {
        QFETCH(QString, exec);
        const auto command = Orla::launchCommand(KService(u"Bad"_s, exec, QString()), {});
        QVERIFY(!command.has_value());
        QTEST(command.error(), "problem");
    }

    void windowsBelongToTheirApplication_data()
    {
        QTest::addColumn<QString>("appId");
        QTest::addColumn<QString>("id");
        QTest::newRow("same id") << u"org.example.One"_s << u"org.example.One.desktop"_s;
        QTest::newRow("other letters") << u"alacritty"_s << u"Alacritty.desktop"_s;
        QTest::newRow("window class") << u"two-window"_s << u"two.desktop"_s;
        QTest::newRow("ambiguous class") << u"shared"_s << QString();
        QTest::newRow("unknown") << u"other"_s << QString();
        QTest::newRow("empty") << QString() << QString();
    }
    void windowsBelongToTheirApplication()
    {
        QFETCH(QString, appId);
        const Applications applications{{.id = u"org.example.One.desktop"_s},
                                        {.id = u"Alacritty.desktop"_s},
                                        {.id = u"two.desktop"_s, .windowClass = u"Two-Window"_s},
                                        {.id = u"three.desktop"_s, .windowClass = u"shared"_s},
                                        {.id = u"four.desktop"_s, .windowClass = u"shared"_s}};
        const Application *found = Orla::applicationOfWindow(applications, appId);
        QTEST(found ? found->id : QString(), "id");
    }

    // What a program tells about itself, for example to the server of sound.
    void programsBelongToTheirApplication_data()
    {
        QTest::addColumn<QString>("entry");
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("id");
        QTest::newRow("entry") << u"org.example.One"_s << u"Four"_s << u"org.example.One.desktop"_s;
        QTest::newRow("name") << u"gone"_s << u"PLAYER"_s << u"org.example.One.desktop"_s;
        QTest::newRow("file") << QString() << u"example-one"_s << u"org.example.One.desktop"_s;
        QTest::newRow("window class") << QString() << u"two-window"_s << u"two.desktop"_s;
        QTest::newRow("same name twice") << QString() << u"Same"_s << QString();
        QTest::newRow("same file twice") << QString() << u"same"_s << QString();
        QTest::newRow("other case") << QString() << u"Example-One"_s << QString();
        QTest::newRow("empty") << QString() << QString() << QString();
    }
    void programsBelongToTheirApplication()
    {
        QFETCH(const QString, entry);
        QFETCH(const QString, name);
        const Applications applications{
            {.id = u"org.example.One.desktop"_s, .name = u"Player"_s, .program = u"example-one"_s},
            {.id = u"two.desktop"_s, .name = u"Two"_s, .windowClass = u"Two-Window"_s},
            {.id = u"three.desktop"_s, .name = u"Same"_s, .program = u"same"_s},
            {.id = u"four.desktop"_s, .name = u"Same"_s, .program = u"same"_s}};
        const Application *found = Orla::applicationNamed(applications, entry, name);
        QTEST(found ? found->id : QString(), "id");
    }

    void searchIgnoresAccentsAndOrdersByName()
    {
        const Applications applications{
            {.name = u"Editor"_s, .description = u"Edita música"_s},
            {.name = u"Leitor de Música"_s},
            {.name = u"Músicas"_s},
            {.name = u"Navegador"_s, .otherNames = {u"Firefox"_s}},
            {.name = u"Amúsico"_s},
        };
        const auto found = [&applications](const QString &text) {
            return names(Orla::searchApplications(applications, text));
        };
        const QStringList expected{u"Músicas"_s, u"Leitor de Música"_s, u"Amúsico"_s, u"Editor"_s};
        QCOMPARE(found(u"musica"_s), QStringList({u"Músicas"_s, u"Leitor de Música"_s, u"Editor"_s}));
        QCOMPARE(found(u" MÚSIC "_s), expected);
        QCOMPARE(found(u"firefox"_s), QStringList{u"Navegador"_s});
        QCOMPARE(found(u"nothing"_s), QStringList());
        QCOMPARE(found(u"  "_s), names(applications));
    }

    // In whatever order the system gives them.
    void ownApplicationComesBeforeItsNamesake()
    {
        const Application own{.id = u"org.orla.Calculator.desktop"_s, .name = u"Calculadora"_s, .ownIcon = true};
        const Application other{.id = u"org.gnome.Calculator.desktop"_s, .name = u"Calculadora"_s};
        const Application third{.id = u"org.kde.kcalc.desktop"_s, .name = u"calculadora"_s};
        const Application before{.id = u"z.desktop"_s, .name = u"Ábaco"_s};
        const Applications expected{before, own, other, third};
        Applications given{third, other, own, before};
        for (int i = 0; i < 24; ++i) {
            Applications sorted = given;
            Orla::sortApplications(sorted);
            QCOMPARE(sorted, expected);
            QCOMPARE(Orla::searchApplications(sorted, u"calcul"_s).first(), own);
            std::ranges::next_permutation(given, {}, &Application::id);
        }
    }

    void catalogReadsTheInstalledOnes()
    {
        const Orla::AppCatalog catalog;
        const QStringList found = names(catalog.applications());
        QCOMPARE(found, QStringList({u"Alacritty"_s, u"Chosen"_s, u"Editor"_s, u"Firefox"_s, u"Folders"_s, u"Óne"_s,
                                     u"Ptyxis"_s, u"Sample"_s, u"zebra"_s}));
        QCOMPARE(catalog.browser(), u"firefox.desktop"_s);
        QCOMPARE(catalog.terminal(), u"Alacritty.desktop"_s);
        const Application *browser = catalog.find(u"firefox.desktop"_s);
        QVERIFY(browser);
        QVERIFY(browser->ownIcon);
        QCOMPARE(browser->icon, u"browser"_s);
        QCOMPARE(names(Orla::searchApplications(catalog.applications(), u"browser"_s)), QStringList{u"Firefox"_s});
        const Application *one = catalog.find(u"one.desktop"_s);
        QVERIFY(one);
        QVERIFY(!one->ownIcon);
        QCOMPARE(one->icon, u"some-icon"_s);
        QCOMPARE(catalog.find(u"start.desktop"_s), nullptr);
    }

    void personChoosesTheBrowser()
    {
        const QString path = qEnvironmentVariable("XDG_CONFIG_HOME") + "/mimeapps.list"_L1;
        QVERIFY(QDir().mkpath(QFileInfo(path).path()));
        const auto browserWith = [&path](const QByteArray &choice) {
            QFile file(path);
            if (file.open(QIODevice::WriteOnly)) {
                file.write("[Default Applications]\nx-scheme-handler/http=" + choice + "\n");
            }
            file.close();
            return Orla::AppCatalog().browser();
        };
        QCOMPARE(browserWith("chosen.desktop"), u"chosen.desktop"_s);
        QCOMPARE(browserWith("gone-browser.desktop;hidden-browser.desktop;"), u"hidden-browser.desktop"_s);
        QVERIFY(Orla::AppCatalog().find(u"hidden-browser.desktop"_s));
        QCOMPARE(browserWith("gone-browser.desktop"), u"firefox.desktop"_s);
        QVERIFY(QFile::remove(path));
    }

    // Spec 0020, R3.
    void whoShowsTheFolders()
    {
        QCOMPARE(Orla::folderViewer(), u"folders.desktop"_s);
        // Whatever the person chose is right.
        const QString path = qEnvironmentVariable("XDG_CONFIG_HOME") + "/mimeapps.list"_L1;
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("[Default Applications]\ninode/directory=gone-viewer.desktop;editor.desktop\n");
        file.close();
        QCOMPARE(Orla::folderViewer(), u"editor.desktop"_s);
        QVERIFY(QFile::remove(path));
    }

    // In a file that other desktops do not read. An open program notices it.
    void browserOfOrlaIsOnlyItsOwn()
    {
        const Orla::AppCatalog catalog;
        QSignalSpy changed(&catalog, &Orla::AppCatalog::changed);
        const QString own = qEnvironmentVariable("XDG_CONFIG_HOME") + "/orla-mimeapps.list"_L1;
        QCOMPARE(Orla::ownChoicesFile(), own);
        QStringList browsers = Orla::installedBrowsers();
        browsers.sort();
        QCOMPARE(browsers, QStringList({u"chosen.desktop"_s, u"firefox.desktop"_s}));
        QVERIFY(!Orla::chooseBrowser(u"not-installed.desktop"_s));
        QVERIFY(!QFile::exists(own));
        QVERIFY(Orla::chooseBrowser(u"chosen.desktop"_s));
        QCOMPARE(Orla::chosenBrowser(), u"chosen.desktop"_s);
        QTRY_COMPARE(catalog.browser(), u"chosen.desktop"_s);
        QCOMPARE(changed.count(), 1);
        QVERIFY(!QFile::exists(qEnvironmentVariable("XDG_CONFIG_HOME") + "/mimeapps.list"_L1));
        const QStringList written = read(own);
        for (const char *type : {"x-scheme-handler/http", "x-scheme-handler/https", "text/html"}) {
            QVERIFY2(written.contains(QLatin1StringView(type) + "=chosen.desktop;"_L1), type);
        }
        // Another desktop has neither that file nor the choice.
        qputenv("XDG_CURRENT_DESKTOP", "KDE");
        QCOMPARE(Orla::chosenBrowser(), QString());
        QCOMPARE(Orla::ownChoicesFile(), QString());
        QVERIFY(!Orla::chooseBrowser(u"firefox.desktop"_s));
        qputenv("XDG_CURRENT_DESKTOP", "Orla");
        QVERIFY(QFile::remove(own));
        QTRY_COMPARE(catalog.browser(), u"firefox.desktop"_s);
    }

    void personChoosesTheTerminal()
    {
        const QString output = terminalOutput();
        QStringList terminals = Orla::installedTerminals();
        terminals.sort();
        QCOMPARE(terminals, QStringList({u"Alacritty.desktop"_s, u"org.gnome.Ptyxis.desktop"_s}));
        Orla::AppCatalog catalog;
        catalog.setTerminal(u"org.gnome.Ptyxis.desktop"_s);
        QCOMPARE(catalog.terminal(), u"org.gnome.Ptyxis.desktop"_s);
        // It has an option of its own.
        QCOMPARE(catalog.launch(u"text.desktop"_s), std::nullopt);
        QTRY_VERIFY(QFile::exists(output));
        QCOMPARE(read(output).sliced(0, 5), QStringList({u"4"_s, output, u"--"_s, u"/bin/true"_s, u"one two"_s}));
        QVERIFY(QFile::remove(output));
        catalog.setTerminal(u"gone.desktop"_s); // Its entry is there, so it is a choice.
        QCOMPARE(catalog.terminal(), u"gone.desktop"_s);
        for (const QString &none : {u"not-installed.desktop"_s, QString()}) {
            catalog.setTerminal(none);
            QCOMPARE(catalog.terminal(), u"Alacritty.desktop"_s);
        }
    }

    void applicationsOpenWithTheSession()
    {
        const Orla::AppCatalog catalog;
        const QString directory = Orla::Autostart::defaultDirectory();
        QCOMPARE(directory, qEnvironmentVariable("XDG_CONFIG_HOME") + "/autostart"_L1);
        const Orla::Autostart autostart;
        QVERIFY(autostart.applications().isEmpty());
        QVERIFY(!autostart.add(catalog, u"not-installed.desktop"_s));
        QVERIFY(!autostart.add(catalog, u"../../one.desktop"_s));
        QVERIFY(!QFile::exists(directory));
        QVERIFY(autostart.add(catalog, u"one.desktop"_s));
        QVERIFY(autostart.add(catalog, u"firefox.desktop"_s));
        QVERIFY(autostart.add(catalog, u"firefox.desktop"_s));
        QCOMPARE(autostart.applications(), QStringList({u"firefox.desktop"_s, u"one.desktop"_s}));
        // The usual file, which only Orla opens.
        const QStringList written = read(directory + "/orla-one.desktop"_L1);
        for (const char *line : {"[Desktop Entry]", "Type=Application", "Name=Óne", "Exec=/bin/true",
                                 "OnlyShowIn=Orla;", "X-Orla-Application=one.desktop", "X-systemd-skip=true"}) {
            QVERIFY2(written.contains(QString::fromUtf8(line)), line);
        }
        // Those of others are not of Orla, and neither is one that the person hid.
        QFile other(directory + "/other.desktop"_L1);
        QVERIFY(other.open(QIODevice::WriteOnly));
        other.write("[Desktop Entry]\nType=Application\nName=Other\nExec=/bin/true\n");
        other.close();
        QFile hidden(directory + "/orla-zebra.desktop"_L1);
        QVERIFY(hidden.open(QIODevice::WriteOnly));
        hidden.write("[Desktop Entry]\nType=Application\nHidden=true\nX-Orla-Application=zebra.desktop\n");
        hidden.close();
        QCOMPARE(autostart.applications(), QStringList({u"firefox.desktop"_s, u"one.desktop"_s}));
        // One of an older version, which systemd opened too.
        QVERIFY(hidden.open(QIODevice::WriteOnly));
        hidden.write("[Desktop Entry]\nType=Application\nX-Orla-Application=zebra.desktop\n");
        hidden.close();
        autostart.repair();
        QVERIFY(read(hidden.fileName()).contains(u"X-systemd-skip=true"_s));
        QVERIFY(!read(other.fileName()).contains(u"X-systemd-skip=true"_s));
        QVERIFY(autostart.remove(u"one.desktop"_s));
        QVERIFY(autostart.remove(u"one.desktop"_s));
        QVERIFY(autostart.remove(u"zebra.desktop"_s));
        QCOMPARE(autostart.applications(), QStringList{u"firefox.desktop"_s});
        QVERIFY(QFile::exists(other.fileName()));
        // A directory that cannot be written.
        const Orla::Autostart nowhere(u"/proc/orla"_s);
        QVERIFY(!nowhere.add(catalog, u"one.desktop"_s));
        QVERIFY(nowhere.applications().isEmpty());
    }

    void newProgramAppears()
    {
        const Orla::AppCatalog catalog;
        QSignalSpy changed(&catalog, &Orla::AppCatalog::changed);
        write(u"later"_s, u"Name=Later\nExec=/bin/true"_s);
        QTRY_VERIFY_WITH_TIMEOUT(catalog.find(u"later.desktop"_s), 10000);
        QVERIFY(QFile::remove(entries() + u"/later.desktop"_s));
        QTRY_VERIFY_WITH_TIMEOUT(!catalog.find(u"later.desktop"_s), 10000);
        QCOMPARE(changed.count(), 2);
    }

    // A new account has no directory for it, and here the one of the data does not even exist.
    void firstProgramOfAPlaceAppears()
    {
        const QString place = qEnvironmentVariable("XDG_DATA_DIRS") + "/applications"_L1;
        QVERIFY(!QFile::exists(place));
        const Orla::AppCatalog catalog;
        QVERIFY(QDir().mkpath(place));
        QFile file(place + "/first.desktop"_L1);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("[Desktop Entry]\nType=Application\nName=First\nExec=/bin/true\n");
        file.close();
        QTRY_VERIFY_WITH_TIMEOUT(catalog.find(u"first.desktop"_s), 10000);
    }

    void launchStartsTheProgram()
    {
        const QString output = plainOutput();
        const Orla::AppCatalog catalog;
        QCOMPARE(catalog.launch(u"start.desktop"_s, u"some-token"_s), std::nullopt);
        QTRY_VERIFY(QFile::exists(output));
        QCOMPARE(read(output), QStringList({u"2"_s, output, u"a;b"_s, u"token=some-token"_s, u"/usr"_s}));
    }

    // The portals only know who asks for something by the name of its group (found in the virtual machine, spec 0037).
    void eachProgramHasItsGroup()
    {
        const QString output = plainOutput();
        QVERIFY(!QFile::exists(output) || QFile::remove(output));
        FakeSystemd systemd;
        QDBusConnection bus = QDBusConnection::sessionBus();
        QVERIFY(bus.registerVirtualObject(u"/org/freedesktop/systemd1"_s, &systemd));
        QVERIFY(bus.registerService(u"org.freedesktop.systemd1"_s));
        const Orla::AppCatalog catalog;
        QCOMPARE(catalog.launch(u"start.desktop"_s), std::nullopt);
        QTRY_COMPARE(systemd.asked.size(), 1);
        bus.unregisterService(u"org.freedesktop.systemd1"_s);
        const QDBusMessage &asked = systemd.asked.constFirst();
        QCOMPARE(asked.member(), u"StartTransientUnit"_s);
        QCOMPARE(asked.signature(), u"ssa(sv)a(sa(sv))"_s);
        QCOMPARE(asked.arguments().at(1).toString(), u"fail"_s);
        QMap<QString, QVariant> properties;
        const auto list = asked.arguments().at(2).value<QDBusArgument>();
        for (list.beginArray(); !list.atEnd();) {
            QString name;
            QDBusVariant value;
            list.beginStructure();
            list >> name >> value;
            list.endStructure();
            properties.insert(name, value.variant());
        }
        list.endArray();
        QCOMPARE(properties.value(u"Slice"_s).toString(), u"app.slice"_s);
        QCOMPARE(properties.value(u"CollectMode"_s).toString(), u"inactive-or-failed"_s);
        const auto pids = qdbus_cast<QList<uint>>(properties.value(u"PIDs"_s));
        QCOMPARE(pids.size(), 1);
        QCOMPARE(asked.arguments().at(0).toString(), u"app-orla-start-%1.scope"_s.arg(pids.constFirst()));
        QTRY_VERIFY(QFile::exists(output));
    }

    void namesOfGroups()
    {
        QCOMPARE(Orla::ownGroupOf(u"org.orla.Files.desktop"_s, 7), u"app-orla-org.orla.Files-7.scope"_s);
        QCOMPARE(Orla::ownGroupOf(u"arch-update.desktop"_s, 7), uR"(app-orla-arch\x2dupdate-7.scope)"_s);
        QCOMPARE(Orla::ownGroupOf(u"wine/maré.desktop"_s, 7), uR"(app-orla-wine\x2fmar\xc3\xa9-7.scope)"_s);
    }

    // Such as the name of a section of the settings.
    void applicationOfOrlaTakesArguments()
    {
        const QString output = plainOutput();
        QVERIFY(!QFile::exists(output) || QFile::remove(output));
        const Orla::AppCatalog catalog;
        const Application *sample = catalog.find(u"org.orla.Sample.desktop"_s);
        QVERIFY(sample);
        QVERIFY(sample->ownIcon);
        QCOMPARE(catalog.launch(sample->id, {}, {u"look; pwned"_s}), std::nullopt);
        QTRY_VERIFY(QFile::exists(output));
        QCOMPARE(read(output).sliced(0, 3), QStringList({u"2"_s, output, u"look; pwned"_s}));
    }

    void terminalProgramRunsInTheTerminal()
    {
        const QString output = terminalOutput();
        const Orla::AppCatalog catalog;
        QCOMPARE(catalog.launch(u"text.desktop"_s), std::nullopt);
        QTRY_VERIFY(QFile::exists(output));
        QCOMPARE(read(output).sliced(0, 5), QStringList({u"4"_s, output, u"-e"_s, u"/bin/true"_s, u"one two"_s}));
    }

    void problemsAreTold()
    {
        const Orla::AppCatalog catalog;
        QCOMPARE(catalog.launch(u"unknown.desktop"_s), LaunchProblem::Unknown);
        QCOMPARE(catalog.launch(u"gone.desktop"_s), LaunchProblem::MissingProgram);
        QCOMPARE(catalog.launch(u"shell.desktop"_s), LaunchProblem::InvalidCommand);
        QCOMPARE(catalog.launch(u"broken.desktop"_s), LaunchProblem::NotStarted);
        QVERIFY(!QFile::exists(m_directory.filePath(u"pwned"_s)));
    }

private:
    static QString entries()
    {
        return qEnvironmentVariable("XDG_DATA_HOME") + "/applications"_L1;
    }
    static void write(const QString &id, const QString &content)
    {
        QFile file(entries() + u'/' + id + ".desktop"_L1);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("[Desktop Entry]\nType=Application\n" + content.toUtf8() + '\n');
    }
    [[nodiscard]] QString plainOutput() const
    {
        return m_directory.filePath(u"plain output"_s);
    }
    [[nodiscard]] QString terminalOutput() const
    {
        return m_directory.filePath(u"terminal-output"_s);
    }
    static QStringList read(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()).trimmed().split(u'\n')
                                              : QStringList();
    }

    QTemporaryDir m_directory;
    QString m_program;
};

int main(int argc, char **argv)
{
    const QTemporaryDir directory;
    for (const char *name : {"DATA_HOME", "CONFIG_HOME", "CACHE_HOME", "DATA_DIRS", "CONFIG_DIRS"}) {
        qputenv(QByteArray("XDG_").append(name).constData(),
                QFile::encodeName(directory.filePath(QString::fromLatin1(name))));
    }
    qputenv("XDG_CURRENT_DESKTOP", "Orla");
    const QCoreApplication application(argc, argv);
    LauncherTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_launcher.moc"
