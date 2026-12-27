#include "appearance_settings.h"
#include "theme_hours.h"
#include "time_zone.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;
using Orla::Appearance;
using Orla::AppearanceSettings;

// Runs in a private bus with a disposable configuration directory: see the CMakeLists.txt and main().
class AppearanceTest : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        QVERIFY(qEnvironmentVariable("XDG_CONFIG_HOME").startsWith(QDir::tempPath()));
        QFile::setPermissions(directory(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        QDir(directory()).removeRecursively();
        QVERIFY(QDir().mkpath(directory()));
    }

    void defaultsAreThoseOfTheDesign()
    {
        QFile file(QStringLiteral(ORLA_DATA_DIR "/padroes.json"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QJsonObject defaults = QJsonDocument::fromJson(file.readAll()).object();
        const Appearance appearance = open()->appearance();
        QCOMPARE(appearance.theme, defaults["theme"_L1].toString());
        QCOMPARE(appearance.font, defaults["font"_L1].toString());
        QCOMPARE(appearance.accent, defaults["accent"_L1].toString());
        QCOMPARE(appearance.customAccent, QColor(defaults["accentHex"_L1].toString()));
        QCOMPARE(appearance.glass, defaults["glass"_L1].toInt());
        QCOMPARE(appearance.textScale, defaults["scale"_L1].toInt());
        QCOMPARE(appearance.windowRadius, defaults["radius"_L1].toInt());
        QCOMPARE(appearance.motion, defaults["motion"_L1].toBool());
        QCOMPARE(appearance.highContrast, defaults["contrast"_L1].toBool());
        QCOMPARE(appearance.strongFocus, defaults["focusRing"_L1].toBool());
        QCOMPARE(appearance.bigPointer, defaults["bigCursor"_L1].toBool());
        QVERIFY(!QFile::exists(path())); // Reading creates nothing.
    }

    void everyPreferenceIsKept()
    {
        const auto settings = open();
        QSignalSpy changed(settings.get(), &AppearanceSettings::changed);
        QSignalSpy failed(settings.get(), &AppearanceSettings::saveFailed);
        settings->setTheme(u"dark"_s);
        settings->setFont(u"serif"_s);
        settings->setAccent(u"custom"_s);
        settings->setCustomAccent(QColor(0x12, 0x34, 0x56));
        settings->setGlass(0);
        settings->setTextScale(135);
        settings->setWindowRadius(24);
        settings->setMotion(false);
        settings->setHighContrast(true);
        settings->setStrongFocus(true);
        settings->setBigPointer(true);
        QCOMPARE(changed.count(), 11);
        settings->setStrongFocus(true);
        QCOMPARE(changed.count(), 11);
        QCOMPARE(failed.count(), 0);

        const Appearance expected{.theme = u"dark"_s,
                                  .accent = u"custom"_s,
                                  .customAccent = QColor(0x12, 0x34, 0x56),
                                  .font = u"serif"_s,
                                  .glass = 0,
                                  .textScale = 135,
                                  .windowRadius = 24,
                                  .motion = false,
                                  .highContrast = true,
                                  .strongFocus = true,
                                  .bigPointer = true};
        QCOMPARE(settings->appearance() == expected, true);
        QCOMPARE(open()->appearance() == expected, true);
        QCOMPARE(QDir(directory()).entryList(QDir::Files | QDir::Hidden), QStringList{u"orlarc"_s});
    }

    void damagedValueBecomesItsDefault_data()
    {
        QTest::addColumn<QByteArray>("line");
        for (const char *line : {"Theme=auto",       "Theme=",
                                 "Dark=maybe",       "Font=Comic Sans",
                                 "BigPointer=yes",   "Accent=../../etc/passwd",
                                 "Accent=",          "CustomAccent=blue",
                                 "CustomAccent=#12", "Glass=101",
                                 "Glass=-1",         "Glass=99999999999999",
                                 "TextScale=0",      "TextScale=abc",
                                 "TextScale=136",    "WindowRadius=25",
                                 "Motion=",          "Motion=\xff\xfe",
                                 "HighContrast=2",   "StrongFocus=1e9"}) {
            QTest::newRow(line) << QByteArray(line);
        }
    }

    // The other values of the file still count.
    void damagedValueBecomesItsDefault()
    {
        QFETCH(QByteArray, line);
        const bool textScale = line.startsWith("TextScale");
        write("[Appearance]\n" + line + (textScale ? "\nGlass=10\n" : "\nTextScale=85\n"));
        Appearance expected;
        (textScale ? expected.glass : expected.textScale) = textScale ? 10 : 85;
        QVERIFY(open()->appearance() == expected);
    }

    void damagedFileDoesNotPreventOpening_data()
    {
        QTest::addColumn<QByteArray>("content");
        QTest::newRow("empty") << QByteArray();
        QTest::newRow("binary") << "\x00\x01\xff[\n=\n[[[]\n\x7f\x02"_ba;
        QTest::newRow("cut in the middle") << QByteArray("[Appearance]\nDark=tru");
        QTest::newRow("no group") << QByteArray("Dark=true\n");
        QTest::newRow("one very long line") << QByteArray("[Appearance]\nAccent=") + QByteArray(1'000'000, 'a');
    }

    void damagedFileDoesNotPreventOpening()
    {
        QFETCH(QByteArray, content);
        write(content);
        const auto settings = open();
        QVERIFY(settings->appearance() == Appearance());
        settings->setTheme(u"dark"_s);
        QCOMPARE(open()->theme(), u"dark"_s);
    }

    // Before the theme by the hour there was only this one.
    void darkOfTheFirstVersionIsKept()
    {
        write("[Appearance]\nDark=true\n");
        const auto settings = open();
        QCOMPARE(settings->theme(), u"dark"_s);
        QVERIFY(settings->dark());
        settings->setTheme(u"light"_s);
        QCOMPARE(open()->theme(), u"light"_s);
        write("[Appearance]\nDark=true\nTheme=time\n");
        QCOMPARE(open()->theme(), u"time"_s);
    }

    // within('18:00', '06:00') of design/orla-core.js.
    void themeByTheHour()
    {
        QDateTime now(QDate(2026, 12, 23), QTime(17, 59, 59));
        Orla::ThemeHours hours([&now] { return now; });
        QSignalSpy changed(&hours, &Orla::ThemeHours::changed);
        QVERIFY(!hours.isDark());
        hours.follow(u"dark"_s);
        QVERIFY(hours.isDark());
        hours.follow(u"time"_s);
        QVERIFY(!hours.isDark());
        QCOMPARE(hours.nextChange(), QDateTime(now.date(), QTime(18, 0)));
        now = now.addSecs(1);
        hours.look();
        QVERIFY(hours.isDark());
        QCOMPARE(changed.count(), 1);
        QCOMPARE(hours.nextChange(), QDateTime(now.date().addDays(1), QTime(6, 0)));
        now = QDateTime(now.date().addDays(1), QTime(5, 59, 59));
        hours.look();
        QVERIFY(hours.isDark());
        QCOMPARE(hours.nextChange(), QDateTime(now.date(), QTime(6, 0)));
        now = now.addSecs(1);
        hours.look();
        QVERIFY(!hours.isDark());
        QCOMPARE(changed.count(), 2);
        // The clock goes to another time zone, with nothing else to say it.
        now = QDateTime(now.date(), QTime(22, 0));
        Q_EMIT Orla::TimeZone::ofThisComputer().changed();
        QVERIFY(hours.isDark());
        QCOMPARE(changed.count(), 3);
        QCOMPARE(hours.nextChange(), QDateTime(now.date().addDays(1), QTime(6, 0)));
        hours.follow(u"light"_s);
        QVERIFY(!hours.nextChange().isValid());
    }

    void switchingTheDarkThemeLeavesTheOneByTheHour()
    {
        const auto settings = open();
        settings->setTheme(u"time"_s);
        const bool dark = settings->dark();
        const int hour = QTime::currentTime().hour();
        QCOMPARE(dark, hour >= 18 || hour < 6);
        settings->setDark(!dark);
        QCOMPARE(settings->theme(), dark ? u"light"_s : u"dark"_s);
        QCOMPARE(settings->dark(), !dark);
    }

    // The clock of the system wakes it, not a count of the time that passed.
    void timerFollowsTheClock()
    {
        Orla::WallTimer timer;
        QSignalSpy reached(&timer, &Orla::WallTimer::reached);
        timer.wakeAt(QDateTime::currentDateTime().addMSecs(-5000));
        QTRY_COMPARE(reached.count(), 1);
        QVERIFY(!timer.isActive());
        timer.wakeAt(QDateTime::currentDateTime().addMSecs(120));
        QTRY_COMPARE(reached.count(), 2);
        timer.wakeAt(QDateTime::currentDateTime().addMSecs(100));
        timer.stop();
        QTest::qWait(200);
        QCOMPARE(reached.count(), 2);
    }

    void directoryInThePlaceOfTheFile()
    {
        QVERIFY(QDir().mkpath(path()));
        const auto settings = open();
        QVERIFY(settings->appearance() == Appearance());
        expectRefusal(*settings);
    }

    void unreadableFile()
    {
        write("[Appearance]\nDark=true\n");
        QVERIFY(QFile::setPermissions(path(), {}));
        QVERIFY(open()->appearance() == Appearance());
    }

    void directoryWithoutPermissionToWrite()
    {
        write("[Appearance]\nGlass=10\n");
        QVERIFY(QFile::setPermissions(path(), QFile::ReadOwner));
        QVERIFY(QFile::setPermissions(directory(), QFile::ReadOwner | QFile::ExeOwner));
        const auto settings = open();
        QCOMPARE(settings->glass(), 10);
        expectRefusal(*settings);
        QCOMPARE(settings->glass(), 10);
    }

    void invalidChangeIsRefused()
    {
        const auto settings = open();
        QSignalSpy failed(settings.get(), &AppearanceSettings::saveFailed);
        settings->setAccent(u"purple"_s);
        settings->setTextScale(500);
        settings->setGlass(-3);
        settings->setCustomAccent(QColor());
        QCOMPARE(failed.count(), 4);
        QVERIFY(settings->appearance() == Appearance());
        settings->setTheme(u"auto"_s);
        settings->setFont(u"Onest"_s);
        QCOMPARE(failed.count(), 6);
        QVERIFY(!QFile::exists(path()));
    }

    void immutableValueIsKept()
    {
        write("[Appearance]\nGlass[$i]=10\n");
        const auto settings = open();
        QSignalSpy failed(settings.get(), &AppearanceSettings::saveFailed);
        settings->setGlass(50);
        QCOMPARE(settings->glass(), 10);
        QCOMPARE(failed.count(), 1);
    }

    void otherEntriesAreKept()
    {
        write("[Appearance]\nFutureKey=x\n\n[Bar]\nPosition=top\n");
        open()->setDark(true);
        const QByteArray content = read();
        QVERIFY(content.contains("FutureKey=x"));
        QVERIFY(content.contains("[Bar]\nPosition=top"));
        QVERIFY(content.contains("Theme=dark"));
    }

    // Some people keep their preferences in another directory, with a link here.
    void symbolicLinkIsKept()
    {
        const QString target = directory() + "/dotfiles-orlarc"_L1;
        QFile file(target);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("[Appearance]\nGlass=10\n");
        file.close();
        QVERIFY(QFile::link(target, path()));
        const auto settings = open();
        QCOMPARE(settings->glass(), 10);
        settings->setDark(true);
        QVERIFY(QFileInfo(path()).isSymLink());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(file.readAll().contains("Theme=dark"));
    }

    // KConfig does not write through a link to nowhere. It must be reported, and the link kept.
    void brokenLinkIsReported()
    {
        QVERIFY(QFile::link(directory() + "/missing"_L1, path()));
        const auto settings = open();
        QVERIFY(settings->appearance() == Appearance());
        expectRefusal(*settings);
        QVERIFY(QFileInfo(path()).isSymLink());
    }

    // KDE's own preferences are neither read nor written.
    void preferencesOfOthersDoNotCount()
    {
        QFile globals(directory() + "/kdeglobals"_L1);
        QVERIFY(globals.open(QIODevice::WriteOnly));
        globals.write("[Appearance]\nDark=true\n");
        globals.close();
        const auto settings = open();
        QCOMPARE(settings->dark(), false);
        settings->setGlass(20);
        QVERIFY(globals.open(QIODevice::ReadOnly));
        QCOMPARE(globals.readAll(), QByteArray("[Appearance]\nDark=true\n"));
    }

    void changeOfAnotherProgramArrives()
    {
        const auto settings = open();
        QSignalSpy changed(settings.get(), &AppearanceSettings::changed);
        QCOMPARE(QProcess::execute(QCoreApplication::applicationFilePath(), {u"--save-coral"_s}), 0);
        QTRY_COMPARE(changed.count(), 1);
        QCOMPARE(settings->accent(), u"coral"_s);
    }

private:
    static QString directory()
    {
        return qEnvironmentVariable("XDG_CONFIG_HOME");
    }

    static QString path()
    {
        return directory() + "/orlarc"_L1;
    }

    static void write(const QByteArray &content)
    {
        QFile file(path());
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(content), content.size());
    }

    static QByteArray read()
    {
        QFile file(path());
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    // Each one reads the file again, as a new program does.
    static std::unique_ptr<AppearanceSettings> open()
    {
        const auto config = AppearanceSettings::openConfig();
        config->reparseConfiguration();
        return std::make_unique<AppearanceSettings>(config);
    }

    static void expectRefusal(AppearanceSettings &settings)
    {
        QSignalSpy failed(&settings, &AppearanceSettings::saveFailed);
        const Appearance before = settings.appearance();
        settings.setDark(true);
        QCOMPARE(failed.count(), 1);
        QVERIFY(settings.appearance() == before);
    }
};

int main(int argc, char **argv)
{
    const QGuiApplication application(argc, argv);
    if (application.arguments().contains("--save-coral"_L1)) {
        AppearanceSettings settings(AppearanceSettings::openConfig());
        settings.setAccent(u"coral"_s);
        return settings.accent() == "coral"_L1 ? 0 : 1;
    }
    const QTemporaryDir directory;
    qputenv("XDG_CONFIG_HOME", (directory.path() + "/config"_L1).toUtf8());
    AppearanceTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_appearance.moc"
