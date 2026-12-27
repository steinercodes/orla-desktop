#include "appearance_settings.h"
#include "desktop_settings.h"
#include "screen_layout.h"
#include "style_miniature.h"
#include "styles.h"

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaProperty>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;
using Orla::Arrangement;
using Orla::Desktop;
using Orla::DesktopSettings;
using Orla::MiniaturePart;

namespace
{
QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QStringList defaultPins()
{
    return {u"org.orla.Files.desktop"_s,
            u"browser"_s,
            u"org.orla.Notes.desktop"_s,
            u"org.orla.Gallery.desktop"_s,
            u"org.orla.Player.desktop"_s,
            u"org.orla.Calendar.desktop"_s,
            u"terminal"_s,
            u"org.orla.Settings.desktop"_s};
}

// The names and values of the prototype.
QJsonObject prototypePreferences(const Arrangement &arrangement, int radius)
{
    return {{"barPos"_L1, arrangement.barPosition},
            {"barStyle"_L1, arrangement.barStyle},
            {"dockPos"_L1, arrangement.dockPosition},
            {"dockStyle"_L1, arrangement.dockStyle},
            {"dockAlign"_L1, arrangement.dockAlignment},
            {"dockLabels"_L1, arrangement.dockLabels},
            {"dockHide"_L1, arrangement.dockHides},
            {"dockSize"_L1, arrangement.dockSize},
            {"dockMag"_L1, arrangement.dockMagnifies},
            {"ctl"_L1, arrangement.buttonSide},
            {"ctlStyle"_L1, arrangement.buttonStyle},
            {"titleAlign"_L1, arrangement.titleAlignment},
            {"radius"_L1, radius},
            {"gap"_L1, arrangement.gap},
            {"showIcons"_L1, arrangement.desktopIcons}};
}
QString toText(const QJsonObject &object)
{
    return QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));
}

// Every arrangement that a person can choose, with a few sizes.
QList<Arrangement> everyArrangement()
{
    QList<Arrangement> result;
    for (const auto &bar : {u"top"_s, u"bottom"_s, u"off"_s}) {
        for (const auto &barStyle : {u"islands"_s, u"float"_s, u"full"_s}) {
            for (const auto &dock : {u"bottom"_s, u"top"_s, u"left"_s, u"right"_s}) {
                for (const auto &dockStyle : {u"float"_s, u"edge"_s}) {
                    for (const auto &alignment : {u"start"_s, u"center"_s, u"end"_s}) {
                        for (const int variant : {0, 1, 2, 3}) {
                            Arrangement arrangement;
                            arrangement.barPosition = bar;
                            arrangement.barStyle = barStyle;
                            arrangement.dockPosition = dock;
                            arrangement.dockStyle = dockStyle;
                            arrangement.dockAlignment = alignment;
                            arrangement.dockLabels = variant % 2 == 1;
                            arrangement.dockHides = variant / 2 % 2 == 1;
                            arrangement.dockSize = 30 + variant * 12;
                            arrangement.gap = variant * 7;
                            arrangement.buttonSide = variant % 2 == 0 ? u"left"_s : u"right"_s;
                            arrangement.buttonStyle = variant % 2 == 0 ? u"discs"_s : u"flat"_s;
                            arrangement.desktopIcons = variant < 2;
                            result.append(arrangement);
                        }
                    }
                }
            }
        }
    }
    return result;
}
} // namespace

// The preferences of the shell, and its measures against the code of the prototype itself. Runs in a private bus with
// directories of its own.
class DesktopTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(qEnvironmentVariable("XDG_CONFIG_HOME").startsWith(QDir::tempPath()));
        // Just what design/orla-janelas.js needs from the page and from orla-core.js.
        m_engine.evaluate(uR"(
            var window = { Orla: { S: {}, desks: [], uid: () => 'x', emit() {}, save() {}, on() {},
                                     clamp: (value, low, high) => Math.max(low, Math.min(high, value)) } };
            var document = { querySelector: () => null, addEventListener() {} };
        )"_s);
        QString script = QString::fromUtf8(readFile(QStringLiteral(ORLA_DESIGN_DIR "/orla-janelas.js")));
        // With the button that the owner of the design asked for at the end of the dock.
        const QString room = u"(l.vert ? 200 : 330)"_s;
        QVERIFY(script.contains(room));
        script.replace(room, u"(l.vert ? 237 : 367)"_s);
        const QJSValue result = m_engine.evaluate(script, u"orla-janelas.js"_s);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
    }
    void init()
    {
        QDir(directory()).removeRecursively();
        QVERIFY(QDir().mkpath(directory()));
    }

    void stylesAreThoseOfTheDesign()
    {
        const QJsonArray expected =
            QJsonDocument::fromJson(readFile(QStringLiteral(ORLA_DATA_DIR "/estilos.json"))).array();
        QCOMPARE(qsizetype(Orla::styles().size()), expected.size());
        for (qsizetype i = 0; i < expected.size(); ++i) {
            const Orla::Style &style = Orla::styles()[static_cast<std::size_t>(i)];
            QCOMPARE(style.id, expected[i]["id"_L1].toString());
            QCOMPARE(prototypePreferences(style.arrangement, style.windowRadius), expected[i]["p"_L1].toObject());
        }
    }

    void defaultsAreThoseOfTheDesign()
    {
        const QJsonObject defaults =
            QJsonDocument::fromJson(readFile(QStringLiteral(ORLA_DATA_DIR "/padroes.json"))).object();
        const Desktop desktop = open()->desktop();
        const QJsonObject arrangement = prototypePreferences(desktop.arrangement, defaults["radius"_L1].toInt());
        for (auto entry = arrangement.begin(); entry != arrangement.end(); ++entry) {
            QCOMPARE(entry.value(), defaults[entry.key()]);
        }
        QCOMPARE(desktop.wallpaper, defaults["wall"_L1].toString());
        QCOMPARE(desktop.barMenus, defaults["barMenus"_L1].toBool());
        QCOMPARE(desktop.barDate, defaults["barDate"_L1].toBool());
        QCOMPARE(desktop.barDesktops, defaults["barDesks"_L1].toBool());
        QCOMPARE(desktop.clock, defaults["wClock"_L1].toBool());
        QCOMPARE(desktop.agenda, defaults["wAgenda"_L1].toBool());
        QCOMPARE(desktop.media, defaults["wMedia"_L1].toBool());
        QCOMPARE(desktop.iconSize, defaults["iconSize"_L1].toString());
        QCOMPARE(desktop.iconsAligned, defaults["snap"_L1].toBool());
        QCOMPARE(desktop.seconds, defaults["seconds"_L1].toBool());
        QCOMPARE(desktop.hours24, defaults["h24"_L1].toBool());
        QCOMPARE(desktop.windowsSnap, defaults["edgeSnap"_L1].toBool());
        QCOMPARE(desktop.windowsSuggest, defaults["assist"_L1].toBool());
        QCOMPARE(desktop.windowsMaximize, defaults["openMax"_L1].toBool());
        QCOMPARE(desktop.wallpaperFit, defaults["wallFit"_L1].toString());
        QCOMPARE(desktop.wallpaperBlur, defaults["wallBlur"_L1].toInt());
        QCOMPARE(desktop.wallpaperDim, defaults["wallDim"_L1].toInt());
        QCOMPARE(desktop.wallpaperMinutes, defaults["wallEvery"_L1].toInt());
        QCOMPARE(desktop.wallpaperPerDesktop, defaults["deskWalls"_L1].toBool());
        QVERIFY(desktop.ownStyles.isEmpty());
        // The other pins of the design are applications that do not exist yet: decision 1A of spec 0012.
        QCOMPARE(desktop.pins, defaultPins());
        QCOMPARE(open()->style(), u"ilhas"_s);
        QVERIFY(!QFile::exists(path())); // Reading creates nothing.
    }

    void styleIsStoredWhole()
    {
        const auto settings = open();
        const auto appearance = std::make_unique<Orla::AppearanceSettings>(Orla::AppearanceSettings::openConfig());
        appearance->setTheme(u"dark"_s);
        for (const Orla::Style &style : Orla::styles()) {
            QSignalSpy failed(settings.get(), &DesktopSettings::saveFailed);
            settings->useStyle(style.id);
            QCOMPARE(settings->style(), style.id);
            QCOMPARE(settings->desktop().arrangement, style.arrangement);
            QVERIFY(failed.isEmpty());
            const auto again = open();
            QCOMPARE(again->style(), style.id);
        }
        settings->setPinned(u"some.desktop"_s, true);
        settings->useStyle(u"leme"_s);
        QCOMPARE(open()->pins(), defaultPins() + QStringList{u"some.desktop"_s});
        const auto stored =
            std::make_unique<Orla::AppearanceSettings>(KSharedConfig::openConfig(path(), KConfig::SimpleConfig));
        QCOMPARE(stored->windowRadius(), 12);
        QVERIFY(stored->dark()); // Of another group, and not touched.
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"There is no style"_s));
        settings->useStyle(u"nothing"_s);
        QCOMPARE(settings->style(), u"leme"_s);
    }

    void changedArrangementHasNoStyle()
    {
        write("[Desktop]\nDockSize=51\n");
        QCOMPARE(open()->style(), QString());
        write("[Appearance]\nWindowRadius=3\n");
        QCOMPARE(open()->style(), QString());
    }

    void changeReachesOtherPrograms()
    {
        const auto first = open();
        // Other flags give another object for the same file, as in another program.
        const DesktopSettings second(KSharedConfig::openConfig(u"orlarc"_s, KConfig::FullConfig));
        QSignalSpy changed(&second, &DesktopSettings::changed);
        first->useStyle(u"farol"_s);
        QTRY_COMPARE(second.style(), u"farol"_s);
        first->setPinned(defaultPins().constFirst(), false);
        QTRY_COMPARE(second.pins(), defaultPins().sliced(1));
        QVERIFY(changed.count() >= 2);
    }

    void listsKeepTheirOrder()
    {
        const auto settings = open();
        settings->setPins({u"browser"_s, u"terminal"_s});
        settings->setPinned(u"b.desktop"_s, true);
        settings->setPinned(u"a.desktop"_s, true);
        settings->setPinned(u"b.desktop"_s, true);
        settings->setPinned(u"browser"_s, false);
        settings->setPinned(u"other.desktop"_s, false);
        QCOMPARE(open()->pins(), QStringList({u"terminal"_s, u"b.desktop"_s, u"a.desktop"_s}));
        for (const auto &pin : open()->pins()) {
            settings->setPinned(pin, false);
        }
        QCOMPARE(open()->pins(), QStringList()); // An empty dock is a choice, not a damaged file.
        settings->setFavorite(u"a.desktop"_s, true);
        QCOMPARE(open()->favorites(),
                 QStringList({u"org.orla.Files.desktop"_s, u"org.orla.Notes.desktop"_s, u"org.orla.Player.desktop"_s,
                              u"org.orla.Calendar.desktop"_s, u"a.desktop"_s}));
        settings->setPins({u"b.desktop"_s, u"a.desktop"_s, u"c.desktop"_s});
        settings->setPins({u"c.desktop"_s, u"b.desktop"_s, u"a.desktop"_s});
        QCOMPARE(open()->pins(), QStringList({u"c.desktop"_s, u"b.desktop"_s, u"a.desktop"_s}));
    }

    void everyArrangementCanBeSavedAsAStyle()
    {
        const auto settings = open();
        const QList<Arrangement> all = everyArrangement();
        for (qsizetype i = 0; i < all.size(); i += 97) {
            settings->setArrangement(all[i]);
            QCOMPARE(settings->ownStyle(), QString());
            QVERIFY(settings->saveStyle(u"Meu estilo"_s));
            const auto again = open();
            QCOMPARE(again->ownStyles().size(), 1);
            QCOMPARE(again->ownStyles().constFirst().arrangement, all[i]);
            settings->useStyle(u"ilhas"_s);
            settings->useOwnStyle(u"Meu estilo"_s);
            QCOMPARE(open()->arrangement(), all[i]);
            QCOMPARE(open()->ownStyle(), u"Meu estilo"_s);
            settings->removeStyle(u"Meu estilo"_s);
            QVERIFY(open()->ownStyles().isEmpty());
            QCOMPARE(open()->arrangement(), all[i]); // Only its name is gone.
        }
    }

    void ownStylesHaveTheirOwnCorners()
    {
        const auto settings = open();
        const auto appearance = std::make_unique<Orla::AppearanceSettings>(Orla::AppearanceSettings::openConfig());
        appearance->setWindowRadius(3);
        QTRY_COMPARE(settings->style(), QString());
        QVERIFY(settings->saveStyle(u"  Mar, \"às vezes\" [1]=\\  "_s)); // Without the spaces around it.
        settings->useStyle(u"farol"_s);
        QVERIFY(settings->saveStyle(u"Casa"_s));
        QCOMPARE(settings->ownStyle(), QString()); // It has the name that the design gave it.
        settings->useOwnStyle(u"Mar, \"às vezes\" [1]=\\"_s);
        QCOMPARE(settings->ownStyle(), u"Mar, \"às vezes\" [1]=\\"_s);
        QTRY_COMPARE(appearance->windowRadius(), 3);
        // The same name takes the place of the first one, at the end, as in the prototype.
        QVERIFY(settings->saveStyle(u"Casa"_s));
        QCOMPARE(open()->ownStyles().size(), 2);
        QCOMPARE(open()->ownStyles().constLast().windowRadius, 3);
    }

    void nameOfAStyleIsChecked()
    {
        const auto settings = open();
        QSignalSpy failed(settings.get(), &DesktopSettings::saveFailed);
        for (const QString &name : {QString(), u"   "_s, u"a\nb"_s, QString(25, u'a')}) {
            QVERIFY(!settings->saveStyle(name));
        }
        QCOMPARE(failed.count(), 0); // Nothing failed: whoever asks for the name says what is wrong with it.
        QVERIFY(settings->saveStyle(QString(24, u'a')));
        for (int i = 1; i < 32; ++i) {
            QVERIFY(settings->saveStyle(QString::number(i)));
        }
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"were not saved"_s));
        QVERIFY(!settings->saveStyle(u"one too many"_s));
        QCOMPARE(open()->ownStyles().size(), 32);
    }

    void damagedStylesAreSkipped()
    {
        write(R"([Desktop]
OwnStyles=[{"Name":"a","Gap":"99","DockSize":"40"},{"Name":""},7,{"Name":"a"},{"Name":"b","WindowRadius":"x"}]
)");
        const auto styles = open()->ownStyles();
        QCOMPARE(styles.size(), 2);
        QCOMPARE(styles[0].name, u"a"_s);
        QCOMPARE(styles[0].arrangement.dockSize, 40);
        QCOMPARE(styles[0].arrangement.gap, 8);
        QCOMPARE(styles[1].name, u"b"_s);
        QCOMPARE(styles[1].windowRadius, 16);
    }

    void eachDesktopCanHaveItsWallpaper()
    {
        const auto settings = open();
        const QString first = u"0b8c2f5e-7f0e-4c0e-9a51-3e4a7f9f0001"_s;
        const QString second = u"0b8c2f5e-7f0e-4c0e-9a51-3e4a7f9f0002"_s;
        settings->setDesktopWallpaper(first, u"serra"_s);
        settings->setDesktopWallpaper(second, u"dunas"_s);
        settings->setDesktopWallpaper(second, u"salinas"_s);
        QCOMPARE(open()->desktopWallpapers(), QVariantMap({{first, u"serra"_s}, {second, u"salinas"_s}}));
        settings->setDesktopWallpaper(first, QString());
        QCOMPARE(open()->desktopWallpapers(), QVariantMap({{second, u"salinas"_s}}));
        QSignalSpy failed(settings.get(), &DesktopSettings::saveFailed);
        for (const auto &[desktop, wallpaper] : {std::pair(first, u"other"_s), std::pair(u"a:b,c"_s, u"serra"_s)}) {
            QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"were not saved"_s));
            settings->setDesktopWallpaper(desktop, wallpaper);
        }
        QCOMPARE(failed.count(), 2);
    }

    // A picture of the person: only the name of the copy that Orla made (spec 0033).
    void pictureOfThePersonCanBeTheWallpaper()
    {
        const auto settings = open();
        const QString own = u"own-0123456789abcdef"_s;
        settings->setProperty("wallpaper", own);
        settings->setDesktopWallpaper(u"1"_s, own);
        QCOMPARE(open()->desktop().wallpaper, own);
        QCOMPARE(open()->desktopWallpapers(), QVariantMap({{u"1"_s, own}}));
        // The copy may be gone, and only a copy is ever read.
        const QString folder =
            QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/orla/wallpapers"_L1;
        QCOMPARE(DesktopSettings::ownWallpaper(own), QUrl());
        QVERIFY(QDir().mkpath(folder));
        for (const QString &name : {own, u"dunas"_s}) {
            QFile file(folder + u'/' + name + ".jpg"_L1);
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        QCOMPARE(DesktopSettings::ownWallpaper(own), QUrl::fromLocalFile(folder + u'/' + own + ".jpg"_L1));
        for (const QString &other : {u"dunas"_s, u"../wallpapers/dunas"_s, QString()}) {
            QCOMPARE(DesktopSettings::ownWallpaper(other), QUrl());
        }
        QVERIFY(QDir(folder).removeRecursively());
    }

    // As the sections of Configurações do.
    void everyPreferenceIsKept()
    {
        const auto settings = open();
        const QMetaObject *type = settings->metaObject();
        const QVariantMap wanted{{u"wallpaper"_s, u"serra"_s}, {u"wallpaperFit"_s, u"tile"_s},
                                 {u"wallpaperBlur"_s, 40},     {u"wallpaperDim"_s, 70},
                                 {u"wallpaperMinutes"_s, 15},  {u"wallpaperPerDesktop"_s, true},
                                 {u"barMenus"_s, false},       {u"barDate"_s, false},
                                 {u"barDesktops"_s, false},    {u"clock"_s, false},
                                 {u"agenda"_s, false},         {u"performance"_s, false},
                                 {u"media"_s, false},          {u"weekStart"_s, 1},
                                 {u"seconds"_s, true},         {u"hours24"_s, false},
                                 {u"windowsSnap"_s, false},    {u"windowsSuggest"_s, false},
                                 {u"windowsMaximize"_s, true}, {u"terminal"_s, u"foot.desktop"_s},
                                 {u"iconSize"_s, u"l"_s},      {u"iconsAligned"_s, false}};
        for (auto entry = wanted.begin(); entry != wanted.end(); ++entry) {
            const QMetaProperty property = type->property(type->indexOfProperty(entry.key().toLatin1()));
            QVERIFY2(property.isWritable() && property.hasNotifySignal(), qPrintable(entry.key()));
            QVERIFY(property.read(settings.get()) != entry.value());
            QVERIFY(property.write(settings.get(), entry.value()));
            QCOMPARE(property.read(settings.get()), entry.value());
        }
        const auto again = open();
        for (auto entry = wanted.begin(); entry != wanted.end(); ++entry) {
            QCOMPARE(again->property(entry.key().toLatin1()), entry.value());
        }
    }

    // "Desktop.arrangement.gap = 3" changes only the gap.
    void partOfTheArrangementChangesFromQml()
    {
        const auto settings = open();
        QJSEngine engine;
        engine.globalObject().setProperty(u"settings"_s, engine.newQObject(settings.get()));
        QJSEngine::setObjectOwnership(settings.get(), QJSEngine::CppOwnership);
        const QJSValue result = engine.evaluate(uR"(
            settings.arrangement.gap = 3; settings.arrangement.titleAlignment = "center"; settings.barDate = false
        )"_s);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        Arrangement expected;
        expected.gap = 3;
        expected.titleAlignment = u"center"_s;
        QCOMPARE(open()->arrangement(), expected);
        QCOMPARE(open()->barDate(), false);
    }

    // As in the safe mode of the shell: the person can still change the style, only for now.
    void withoutAFileChangesStayInMemory()
    {
        DesktopSettings settings(KSharedConfig::openConfig(QString(), KConfig::SimpleConfig));
        const QSignalSpy failed(&settings, &DesktopSettings::saveFailed);
        settings.useStyle(u"cais"_s);
        settings.setPinned(defaultPins().constFirst(), false);
        QCOMPARE(settings.style(), u"cais"_s);
        QCOMPARE(settings.pins(), defaultPins().sliced(1));
        QCOMPARE(failed.count(), 0);
        QVERIFY(!QFile::exists(path()));
    }

    void refusedChangeIsTold()
    {
        const auto settings = open();
        QSignalSpy failed(settings.get(), &DesktopSettings::saveFailed);
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"were not saved"_s));
        settings->setPinned(u"../evil,/path"_s, true);
        QCOMPARE(failed.count(), 1);
        QCOMPARE(settings->pins(), defaultPins());
        QVERIFY(!QFile::exists(path()));
    }

    void damagedValuesBecomeTheDefaults_data()
    {
        QTest::addColumn<QByteArray>("line");
        for (const char *line : {"BarPosition=middle",
                                 "BarStyle=",
                                 "DockPosition=TOP",
                                 "DockStyle=1",
                                 "DockAlignment=\\xff",
                                 "DockLabels=yes",
                                 "DockHides=1",
                                 "DockMagnifies=no",
                                 "DockSize=0",
                                 "DockSize=99999999999999",
                                 "DockSize=50px",
                                 "Gap=-1",
                                 "Gap=25",
                                 "ButtonSide=up",
                                 "ButtonStyle=round",
                                 "TitleAlignment=right",
                                 "DesktopIcons=",
                                 "IconSize=x",
                                 "IconSize=M",
                                 "IconsAligned=1",
                                 "Pins=a,a",
                                 "Pins=/bin/sh",
                                 "Pins=a/b",
                                 "Favorites=\\n",
                                 "Wallpaper=../../x",
                                 "Wallpaper=own-",
                                 "Wallpaper=own-0123456789abcde",
                                 "Wallpaper=own-0123456789ABCDEF",
                                 "Wallpaper=own-0123456789abcd/x",
                                 "Wallpaper=/own-0123456789abcdef",
                                 "DesktopWallpapers=a:own-x",
                                 "WallpaperFit=stretch",
                                 "WallpaperBlur=41",
                                 "WallpaperDim=71",
                                 "WallpaperMinutes=2",
                                 "WallpaperPerDesktop=1",
                                 "DesktopWallpapers=x",
                                 "DesktopWallpapers=a:serra,a:dunas",
                                 "DesktopWallpapers=a:nothing",
                                 "OwnStyles=[",
                                 "OwnStyles={}",
                                 "Terminal=/bin/sh -c",
                                 "BarMenus=2",
                                 "Clock=\\0",
                                 "Agenda=maybe",
                                 "Performance=fast",
                                 "Media=perhaps",
                                 "WeekStart=2",
                                 "WeekStart=-1",
                                 "Seconds=x",
                                 "WindowsSnap=on",
                                 "WindowsSuggest=0",
                                 "WindowsMaximize=yes"}) {
            QTest::newRow(line) << QByteArray(line);
        }
    }
    void damagedValuesBecomeTheDefaults()
    {
        QFETCH(QByteArray, line);
        write("[Desktop]\n" + line + "\nHours24=false\n");
        Desktop expected;
        expected.hours24 = false; // The valid neighbor stays.
        QCOMPARE(open()->desktop(), expected);
    }

    void damagedFileBecomesTheDefaults()
    {
        for (const QByteArray &content :
             {QByteArray("\0\0\0\0", 4), QByteArray("[Desktop\nGap=3"), QByteArray(65536, '['), QByteArray("Gap=3\n"),
              QByteArray("[Desktop][Other]\nGap=3\n")}) {
            write(content);
            QCOMPARE(open()->desktop(), Desktop());
        }
    }

    // O.L() of the prototype, for every arrangement, screen and number of applications.
    void layoutIsThatOfThePrototype_data()
    {
        QTest::addColumn<QSize>("screen");
        for (const QSize size : {QSize(1440, 900), QSize(1280, 800), QSize(1920, 1080), QSize(2560, 1080),
                                 QSize(800, 600), QSize(700, 900), QSize(1093, 614)}) {
            QTest::addRow("%dx%d", size.width(), size.height()) << size;
        }
    }
    void layoutIsThatOfThePrototype()
    {
        QFETCH(QSize, screen);
        QJSValue run = m_engine.evaluate(uR"((function (text, width, height, applications) {
            const O = window.Orla;
            Object.assign(O.S, JSON.parse(text), { pins: Array.from({ length: applications }, (_, i) => 'app' + i) });
            O.wm.W = width;
            O.wm.H = height;
            const l = O.L();
            return [l.joined, l.barPos, l.barStyle, l.barH, l.vert, l.dockPos, l.dockStyle, l.dockAlign, l.dockLabels,
                    l.dockHide, l.d, l.dockT, l.gap, l.ins.t, l.ins.b, l.ins.l, l.ins.r,
                    l.area.x, l.area.y, l.area.w, l.area.h].join(' ');
        }))"_s);
        QVERIFY(run.isCallable());
        const QList<Arrangement> all = everyArrangement();
        for (const Arrangement &arrangement : all) {
            for (const int applications : {0, 2, 9, 25}) {
                const auto text = toText(prototypePreferences(arrangement, 16));
                const QString expected = run.call({text, screen.width(), screen.height(), applications}).toString();
                const Orla::ScreenLayout l = Orla::screenLayout(arrangement, screen, applications);
                const auto yes = [](bool value) { return value ? u"true"_s : u"false"_s; };
                const QStringList actual{yes(l.joined),
                                         l.barPosition,
                                         l.barStyle,
                                         QString::number(l.barHeight),
                                         yes(l.vertical),
                                         l.dockPosition,
                                         l.dockStyle,
                                         l.dockAlignment,
                                         yes(l.dockLabels),
                                         yes(l.dockHides),
                                         QString::number(l.iconSize),
                                         QString::number(l.dockThickness),
                                         QString::number(l.gap),
                                         QString::number(l.insets.top()),
                                         QString::number(l.insets.bottom()),
                                         QString::number(l.insets.left()),
                                         QString::number(l.insets.right()),
                                         QString::number(l.workArea.x()),
                                         QString::number(l.workArea.y()),
                                         QString::number(l.workArea.width()),
                                         QString::number(l.workArea.height())};
                QVERIFY2(actual.join(u' ') == expected, qPrintable(u"%1, %2 applications: %3 instead of %4"_s.arg(text)
                                                                       .arg(applications)
                                                                       .arg(actual.join(u' '), expected)));
            }
        }
    }

    void screenWithoutTheDockKeepsItsSpace()
    {
        const Orla::ScreenLayout layout = Orla::screenLayout({}, {1440, 900}, 8, false);
        QCOMPARE(layout.workArea, QRect(8, 51, 1424, 841));
    }

    // O.mini() of the prototype, for every arrangement.
    void miniatureIsThatOfThePrototype()
    {
        QJSValue run =
            m_engine.evaluate(uR"((text) => window.Orla.mini(JSON.parse(text)).map((part) => part.style))"_s);
        QVERIFY(run.isCallable());
        const QList<Arrangement> all = everyArrangement();
        for (const Arrangement &arrangement : all) {
            for (const int radius : {0, 16, 24}) {
                const QString text = toText(prototypePreferences(arrangement, radius));
                const QStringList expected = run.call({text}).toVariant().toStringList();
                const QList<MiniaturePart> actual = Orla::styleMiniature(arrangement, radius);
                QVERIFY2(actual.size() == expected.size(), qPrintable(text));
                for (qsizetype i = 0; i < actual.size(); ++i) {
                    QVERIFY2(sameDrawing(actual[i], expected[i]),
                             qPrintable(u"%1, part %2: %3"_s.arg(text).arg(i).arg(expected[i])));
                }
            }
        }
    }

private:
    static bool sameDrawing(const MiniaturePart &part, const QString &style)
    {
        QHash<QString, QString> css;
        for (const QString &declaration : style.split(u';')) {
            const qsizetype colon = declaration.indexOf(u':');
            css.insert(declaration.first(colon), declaration.sliced(colon + 1));
        }
        const auto number = [&css](const char *name) {
            QString text = css.value(QString::fromLatin1(name));
            return text.remove(QRegularExpression(u"(%|px)$"_s)).toDouble();
        };
        static const QHash<QString, QString> colors{{u"rgb(var(--frame)/.94)"_s, u"frame"_s},
                                                    {u"var(--sheet)"_s, u"sheet"_s},
                                                    {u"var(--ink3)"_s, u"ink3"_s},
                                                    {u"var(--accent)"_s, u"accent"_s},
                                                    {u"var(--sel2)"_s, u"selection2"_s},
                                                    {u"rgba(255,255,255,.85)"_s, u"icon"_s},
                                                    {u"var(--c-mare)"_s, u"mare"_s},
                                                    {u"var(--c-ceu)"_s, u"ceu"_s},
                                                    {u"var(--c-sol)"_s, u"sol"_s},
                                                    {u"var(--c-coral)"_s, u"coral"_s},
                                                    {u"var(--c-ameixa)"_s, u"ameixa"_s}};
        const auto near = [](double first, double second) { return std::abs(first - second) < 1e-6; };
        return near(part.area.x() / 1.6, number("left")) && near(part.area.y(), number("top")) &&
               near(part.area.width() / 1.6, number("width")) && near(part.area.height(), number("height")) &&
               near(part.radius, number("border-radius")) && part.layer == css.value(u"z-index"_s).toInt() &&
               near(part.opacity, css.contains(u"opacity"_s) ? number("opacity") : 1) &&
               part.raised == css.contains(u"box-shadow"_s) && part.color == colors.value(css.value(u"background"_s));
    }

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
        file.write(content);
    }
    static std::unique_ptr<DesktopSettings> open()
    {
        return std::make_unique<DesktopSettings>(Orla::AppearanceSettings::openConfig());
    }

    QJSEngine m_engine;
};

int main(int argc, char **argv)
{
    const QTemporaryDir directory;
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(directory.filePath(u"config"_s)));
    qputenv("XDG_DATA_HOME", QFile::encodeName(directory.filePath(u"data"_s)));
    const QGuiApplication application(argc, argv);
    DesktopTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_desktop.moc"
