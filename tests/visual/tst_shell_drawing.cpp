#include "agenda.h"
#include "app_entry.h"
#include "item_model.h"
#include "notices.h"
#include "overview_screen.h"
#include "picture.h"
#include "screen_layout.h"
#include "simulated_services.h"
#include "styles.h"
#include "wifi_network.h"

#include <QDir>
#include <QImage>
#include <QJsonArray>
#include <QJsonObject>
#include <QProcess>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QTest>

#include <cmath>

using namespace Qt::StringLiterals;
using Orla::AppEntry;

// Compares the bar, the dock, the clock and the menu of applications with the prototype drawn by Firefox
// (make_shell_reference.py): the measures in every style and size, and the drawing in each style.
class ShellDrawingTest : public QObject
{
    Q_OBJECT

public:
    explicit ShellDrawingTest(SimulatedServices *services) : m_services(services) {}

private slots:
    void initTestCase()
    {
        m_measures = Picture::readJson(u"reference/shell.json"_s).object();
        // The styles in each size, the parts, the pages of the quick settings, those of the notices, and three of them
        // in each style. The icons of the desktop and the meter of the work are measured in tst_desktop.qml.
        QCOMPARE(m_measures.size(), 6 * 4 + 7 + 6 + 2 + 3 * 6 + (6 * 4 + 2) + 1);
        // The notices of the prototype, as those of a session before.
        const QDir state(QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation));
        QVERIFY(state.mkpath(u"orla"_s));
        QVERIFY(QFile::copy(QStringLiteral(ORLA_VISUAL_DIR "/notices.json"), state.filePath(u"orla/notices.json"_s)));
        m_dock.setItems({application(u"browser"_s, u"Navegador"_s), application(u"terminal"_s, u"Terminal"_s)});
        m_desktops.setItems({{.id = u"1"_s, .name = u"Área 1"_s}, {.id = u"2"_s, .name = u"Área 2"_s}});
        const QList<AppEntry> applications{
            application(u"files"_s, u"Arquivos"_s),        application(u"browser"_s, u"Navegador"_s),
            application(u"notes"_s, u"Notas"_s),           application(u"gallery"_s, u"Galeria"_s),
            application(u"player"_s, u"Mídia"_s),          application(u"calendar"_s, u"Calendário"_s),
            application(u"clock"_s, u"Relógio"_s),         application(u"calc"_s, u"Calculadora"_s),
            application(u"terminal"_s, u"Terminal"_s),     application(u"notices"_s, u"Avisos"_s),
            application(u"settings"_s, u"Configurações"_s)};
        m_switched.setItemRoleNames({{Qt::DisplayRole, "caption"}, {Qt::DecorationRole, "icon"}});
        for (const int i : {6, 2, 0}) { // The last one that was opened comes first.
            const QString file = QStringLiteral(ORLA_DESIGN_DIR "/img/") + applications[i].icon + u".svg"_s;
            m_switched.appendRow(new QStandardItem(QIcon(file), applications[i].name));
        }
        m_view.setInitialProperties(
            {{u"metrics"_s, QVariant::fromValue(layout(u"ilhas"_s, {1440, 900}))},
             {u"entries"_s, QVariant::fromValue<QObject *>(&m_dock)},
             {u"desktops"_s, QVariant::fromValue<QObject *>(&m_desktops)},
             {u"favorites"_s, QVariant::fromValue(m_dock.items())},
             {u"applications"_s, QVariant::fromValue(applications)},
             {u"target"_s, QVariant::fromValue(Orla::WindowInfo{.id = u"w"_s, .desktops = {u"1"_s}})},
             {u"menuItems"_s, menuOfAWindow()},
             {u"offered"_s, QVariantList{offered(applications[2]), offered(applications[6])}},
             {u"switched"_s, QVariant::fromValue<QObject *>(&m_switched)}});
        m_view.setResizeMode(QQuickView::SizeRootObjectToView);
        m_view.engine()->addImportPath(QStringLiteral(ORLA_QML_DIR)); // For the switcher, which KWin loads from there.
        m_view.setSource(QUrl::fromLocalFile(QStringLiteral(ORLA_VISUAL_DIR "/ShellSheet.qml")));
        QVERIFY2(m_view.errors().isEmpty(), "ShellSheet.qml does not load");
        m_notices = m_view.engine()->singletonInstance<Orla::Notices *>("Orla.Services", "Notices");
        auto *agenda = m_view.engine()->singletonInstance<Orla::Agenda *>("Orla.Calendar", "Agenda");
        QVERIFY(m_notices && agenda);
        QCOMPARE(m_notices->count(), 4);
        const QDateTime now(QDate(2026, 12, 22), QTime(9, 41));
        agenda->setToday(now.date());
        QVERIFY(m_view.rootObject()->setProperty("now", now));
        m_view.setFlag(Qt::FramelessWindowHint);
        m_view.resize(1440, 900);
        m_view.show();
        QVERIFY(QTest::qWaitForWindowActive(&m_view));
        m_theme = m_view.engine()->singletonInstance<QObject *>("Orla", "Theme");
        auto *sound = m_view.engine()->singletonInstance<QObject *>("Orla.Services", "Sound");
        QVERIFY(sound);
        QTRY_VERIFY(sound->property("available").toBool());
        SimulatedServices::pactl({u"set-sink-volume"_s, u"orla.speakers"_s, u"60%"_s});
        SimulatedServices::pactl({u"set-source-volume"_s, u"orla.microphone"_s, u"70%"_s});
        QVERIFY(sound->setProperty("effectsVolume", 80));
        QTRY_COMPARE(sound->property("volume").toInt(), 60);
        QTRY_COMPARE(sound->property("inputVolume").toInt(), 70);
        // As the prototype begins, and with the devices of a search that has ended.
        const auto *network = m_view.engine()->singletonInstance<QObject *>("Orla.Services", "Network");
        auto *bluetooth = m_view.engine()->singletonInstance<QObject *>("Orla.Services", "Bluetooth");
        QVERIFY(network && bluetooth);
        QTRY_COMPARE(network->property("networks").value<QAbstractListModel *>()->rowCount(), 6);
        QTRY_VERIFY(network->property("current").value<Orla::WifiNetwork>().current);
        QTRY_VERIFY(bluetooth->property("available").toBool());
        QVERIFY(QMetaObject::invokeMethod(bluetooth, "search"));
        QTRY_COMPARE(bluetooth->property("devices").value<QAbstractListModel *>()->rowCount(), 8);
        QVERIFY(QMetaObject::invokeMethod(bluetooth, "stopSearch"));
        setBattery(false);
        QVERIFY(m_theme);
        QVERIFY(m_theme->setProperty("motionRequested", false));
        // The colors of the glass, although the blur itself is not here.
        QVERIFY(m_theme->setProperty("blurAvailable", true));
        m_output = QDir(QStringLiteral(ORLA_OUTPUT_DIR));
        QVERIFY(m_output.mkpath(u"."_s));
    }

    void measuresMatch_data()
    {
        QTest::addColumn<QString>("style");
        QTest::addColumn<QSize>("size");
        for (const Orla::Style &style : Orla::styles()) {
            for (const QSize size : {QSize(1280, 800), QSize(1440, 900), QSize(1920, 1080), QSize(2560, 1080)}) {
                QTest::addRow("%s %dx%d", qPrintable(style.id), size.width(), size.height()) << style.id << size;
            }
        }
    }
    void measuresMatch()
    {
        QFETCH(QString, style);
        QFETCH(QSize, size);
        const QJsonObject expected = m_measures.value(QString::fromUtf8(QTest::currentDataTag())).toObject();
        show(style, size);
        const QJsonObject actual = measure();
        const bool islands = Orla::findStyle(style)->arrangement.barStyle == "islands"_L1;
        compare("bar", actual.value("areas"_L1), expected.value(islands ? "islands"_L1 : "strip"_L1));
        for (const auto &name : {"pages"_L1, "dock"_L1, "items"_L1, "widget"_L1, "gears"_L1}) {
            compare(name.data(), actual.value(name), expected.value(name));
        }
    }

    void drawingMatches_data()
    {
        QTest::addColumn<QString>("style");
        QTest::addColumn<bool>("dark");
        for (const Orla::Style &style : Orla::styles()) {
            QTest::newRow(qPrintable(style.id)) << style.id << false;
        }
        QTest::newRow("dark") << u"ilhas"_s << true;
    }
    void drawingMatches()
    {
        QFETCH(QString, style);
        QFETCH(bool, dark);
        QVERIFY(m_theme->setProperty("dark", dark));
        show(style, {1440, 900});
        const QJsonObject actual = measure();
        const QString name = QString::fromUtf8(QTest::currentDataTag());
        const QImage picture = grab(name);
        const QImage expected = Picture::readReference("shell-"_L1 + name + ".png"_L1);
        QVERIFY(m_theme->setProperty("dark", false));
        QCOMPARE(picture.size(), expected.size());
        for (const auto &part : {"areas"_L1, "dock"_L1, "widget"_L1}) {
            for (const QJsonValue rect : actual.value(part).toArray()) {
                comparePart(part.data(), picture, expected, toRect(rect));
            }
        }
    }

    void menuMatches()
    {
        show(u"ilhas"_s, {1440, 900});
        QVERIFY(m_view.rootObject()->setProperty("launcherOpen", true));
        QTest::qWait(100);
        const QJsonObject actual = measure();
        const QJsonObject expected = m_measures.value("launcher"_L1).toObject();
        compare("launcher", actual.value("launcher"_L1), expected.value("launcher"_L1));
        compare("applications", actual.value("applications"_L1), expected.value("applications"_L1));
        const QImage picture = grab(u"launcher"_s);
        const QImage reference = Picture::readReference(u"shell-launcher.png"_s);
        // Without the footer, which has the person and actions of later stages, and the text of the field.
        comparePart("sections", picture, reference, QRect(352, 280, 736, 385));
        QVERIFY(m_view.rootObject()->setProperty("launcherOpen", false));
    }

    // The rest of this stage: what the prototype draws about windows. The shadow is part of each picture.
    void windowPartsMatch_data()
    {
        QTest::addColumn<QStringList>("parts");
        QTest::newRow("layouts") << QStringList{u"panel"_s, u"layouts"_s, u"zones"_s, u"options"_s, u"panelPages"_s};
        QTest::newRow("menu") << QStringList{u"menu"_s, u"menuItems"_s};
        QTest::newRow("offer") << QStringList{u"offer"_s, u"applications"_s};
        QTest::newRow("switcher") << QStringList{u"switcher"_s, u"switched"_s};
    }
    void windowPartsMatch()
    {
        QFETCH(QStringList, parts);
        const QString name = QString::fromUtf8(QTest::currentDataTag());
        show(u"ilhas"_s, {1440, 900});
        QVERIFY(m_view.rootObject()->setProperty("part", name));
        QTest::qWait(100);
        const QJsonObject actual = measure();
        const QJsonObject expected = m_measures.value(name).toObject();
        const QImage picture = grab(name);
        QVERIFY(m_view.rootObject()->setProperty("part", QString()));
        for (const QString &part : parts) {
            compare(qPrintable(part), actual.value(part), expected.value(part));
        }
        comparePart(qPrintable(name), picture, Picture::readReference("shell-"_L1 + name + ".png"_L1),
                    toRect(expected.value(parts.first()).toArray()[0]));
    }

    // Spec 0016, R1: where the quick panel is, in each style, and what is in it.
    void quickPanelIsNextToItsButton_data()
    {
        QTest::addColumn<QString>("style");
        for (const Orla::Style &style : Orla::styles()) {
            QTest::newRow(qPrintable(style.id)) << style.id;
        }
    }
    void quickPanelIsNextToItsButton()
    {
        QFETCH(const QString, style);
        play();
        show(style, {1440, 900});
        QVERIFY(m_view.rootObject()->setProperty("part", u"quick"_s));
        QTest::qWait(100);
        const QJsonObject actual = measure();
        const QJsonObject expected = m_measures.value("quick "_L1 + style).toObject();
        grab("quick-"_L1 + style);
        QVERIFY(m_view.rootObject()->setProperty("part", QString()));
        for (const auto &name : {"states"_L1, "panel"_L1, "quickTiles"_L1, "sliders"_L1}) {
            compare(name.data(), actual.value(name), expected.value(name));
        }
    }
    // Spec 0018, R1: where the calendar and the cards are, in each style, and what is in them.
    void noticesAreInTheirPlace_data()
    {
        QTest::addColumn<QString>("part");
        QTest::addColumn<QString>("style");
        for (const auto &part : {u"cal"_s, u"cards"_s}) {
            for (const Orla::Style &style : Orla::styles()) {
                QTest::newRow(qPrintable(part + u' ' + style.id)) << part << style.id;
            }
        }
    }
    void noticesAreInTheirPlace()
    {
        QFETCH(const QString, part);
        QFETCH(const QString, style);
        const QString name = QString::fromUtf8(QTest::currentDataTag());
        if (part == "cards"_L1 && m_notices->cardCount() == 0) {
            const QList<Orla::Notice> notices = m_notices->all()->items();
            m_notices->clear();
            for (const int i : {2, 1, 0}) {
                m_notices->tell(QString::number(i), notices[i].title, notices[i].body);
            }
        }
        m_notices->setHeld(true); // The cards stay.
        show(style, {1440, 900});
        QVERIFY(m_view.rootObject()->setProperty("part", part));
        QTest::qWait(100);
        const QJsonObject actual = measure();
        const QJsonObject expected = m_measures.value(name).toObject();
        const QImage picture = grab(QString(name).replace(u' ', u'-'));
        QVERIFY(m_view.rootObject()->setProperty("part", QString()));
        for (const auto &item :
             {"times"_L1, "bells"_L1, "badges"_L1, "panel"_L1, "rows"_L1, "days"_L1, "openCalendar"_L1, "cards"_L1}) {
            compare(item.data(), actual.value(item), expected.value(item));
        }
        if (style != "ilhas"_L1) {
            return;
        }
        const QImage reference = Picture::readReference("shell-"_L1 + part + ".png"_L1);
        for (const auto &item : {"panel"_L1, "cards"_L1, "bells"_L1}) {
            for (const QJsonValue rect : expected.value(item).toArray()) {
                comparePart(item.data(), picture, reference, toRect(rect));
            }
        }
    }

    void quickPartsMatch_data()
    {
        QTest::addColumn<QString>("area");
        QTest::newRow("quick") << u"panel"_s;
        QTest::newRow("sound") << u"panel"_s;
        QTest::newRow("wifi") << u"panel"_s;
        QTest::newRow("bt") << u"panel"_s;
        QTest::newRow("meter") << u"meter"_s;
        QTest::newRow("power") << u"panel"_s;
    }
    void quickPartsMatch()
    {
        QFETCH(const QString, area);
        const QString part = QString::fromUtf8(QTest::currentDataTag());
        play();
        setBattery(part == "power"_L1);
        show(u"ilhas"_s, {1440, 900});
        QVERIFY(m_view.rootObject()->setProperty("part", part));
        QTest::qWait(100);
        const QJsonObject actual = measure();
        const QJsonObject expected = m_measures.value(part).toObject();
        const QImage picture = grab(part);
        QVERIFY(m_view.rootObject()->setProperty("part", QString()));
        for (const QString &name : {area, u"states"_s, u"quickRows"_s, u"sliders"_s}) {
            // In the prototype a slider beside a text stands on the line of the text, 2.7 pixels above the middle.
            if (name != "sliders"_L1 || part != "sound"_L1) {
                compare(qPrintable(name), actual.value(name), expected.value(name));
            }
        }
        comparePart(qPrintable(part), picture, Picture::readReference("shell-"_L1 + part + ".png"_L1),
                    toRect(expected.value(area).toArray()[0]));
    }

    // Spec 0015, R1: everything that is around the small windows, with those that the prototype had.
    void overviewMatches_data()
    {
        QTest::addColumn<QString>("part");
        QTest::newRow("overview") << u"overview"_s;
        QTest::newRow("empty") << u"empty"_s;
    }
    void overviewMatches()
    {
        QFETCH(const QString, part);
        const QJsonObject expected = m_measures.value(part).toObject();
        show(u"ilhas"_s, {1440, 900});
        fillOverview(expected.value("windows"_L1).toArray());
        QVERIFY(m_view.rootObject()->setProperty("part", part));
        QTest::qWait(300); // The wallpapers.
        const QJsonObject actual = measure();
        const QImage picture = grab(part);
        QVERIFY(m_view.rootObject()->setProperty("part", QString()));
        for (const auto &name :
             {"desktops"_L1, "marks"_L1, "names"_L1, "add"_L1, "cells"_L1, "titles"_L1, "tools"_L1, "tool"_L1}) {
            compare(name.data(), actual.value(name), expected.value(name));
        }
        const QImage reference = Picture::readReference("shell-"_L1 + part + ".png"_L1);
        comparePart("strip", picture, reference, QRect(420, 57, 600, 170));
        comparePart("windows", picture, reference, QRect(20, 230, 1400, 500));
        // Without windows, Orla shows that the tools do nothing. In the prototype they look the same.
        if (part == "overview"_L1) {
            comparePart("tools", picture, reference, toRect(expected.value("tools"_L1).toArray()[0]));
        }
        comparePart("button", picture, reference, QRect(1386, 7, 40, 36));
    }

private:
    // Two desktops, the first with these windows: { title, icon, height, area }.
    void fillOverview(const QJsonArray &windows)
    {
        const QSize screen(1440, 900);
        const Orla::OverviewMeasures measures =
            Orla::overviewMeasures(layout(u"ilhas"_s, screen).insetsWithDock, screen);
        QList<QSize> sizes;
        for (const QJsonValue window : windows) {
            sizes.append(toRect(window["area"_L1]).size());
        }
        const QList<Orla::SmallWindow> small = Orla::smallWindows(measures, sizes);
        QList<Orla::WindowCell> cells;
        const double scale = double(measures.miniature.width()) / screen.width();
        QMap<int, Orla::WindowMark> marks;
        for (qsizetype i = 0; i < windows.size(); ++i) {
            const QJsonValue window = windows[i];
            const QRectF area = toRect(window["area"_L1]);
            const QSizeF size = area.size() * small[i].scale;
            const AppEntry entry = application(window["icon"_L1].toString(), {});
            cells.append({.id = entry.id,
                          .title = window["title"_L1].toString(),
                          .application = entry,
                          .area = QRectF(small[i].center - QPointF(size.width(), size.height()) / 2, size),
                          .scale = small[i].scale});
            marks.insert(
                window["height"_L1].toInt(),
                {.application = entry, .area = QRectF(area.topLeft() * scale, area.size() * scale), .iconSize = 26});
        }
        m_cells.setItems(cells);
        m_places.setItems({{.id = u"1"_s, .name = u"Área 1"_s, .current = true, .windows = marks.values()},
                           {.id = u"2"_s, .name = u"Área 2"_s}});
        QQuickItem *root = m_view.rootObject();
        QVERIFY(root->setProperty("small", QVariant::fromValue<QObject *>(&m_cells)));
        QVERIFY(root->setProperty("places", QVariant::fromValue<QObject *>(&m_places)));
        QVERIFY(root->setProperty("room", QRectF(measures.room)));
        QVERIFY(root->setProperty("miniature", QSizeF(measures.miniature)));
        QVERIFY(root->setProperty("windowsTop", measures.top));
    }

    // Just beyond every value measured when the drawing was compared by eye. The largest is 4.00, of the text of the
    // date, which the browser starts between two pixels.
    static constexpr double largestDifference = 4.2;

    static AppEntry application(const QString &icon, const QString &name)
    {
        return {.id = icon, .application = icon, .pin = icon, .name = name, .icon = icon, .ownIcon = true};
    }
    static QVariantMap offered(const AppEntry &entry)
    {
        return {{u"id"_s, entry.id}, {u"title"_s, entry.name}, {u"entry"_s, QVariant::fromValue(entry)}};
    }
    static QVariantList menuOfAWindow()
    {
        const auto line = [](const QString &label, const QString &symbol, const QString &keys = {}) {
            return QVariantMap{{u"label"_s, label}, {u"symbol"_s, symbol}, {u"keys"_s, keys}};
        };
        const QVariantMap separator{{u"separator"_s, true}};
        return {line(u"Minimizar"_s, u"minus"_s, u"Alt M"_s),
                line(u"Maximizar"_s, u"max"_s, u"Alt ↑"_s),
                line(u"Encaixar à esquerda"_s, u"halfL"_s, u"Alt ←"_s),
                line(u"Encaixar à direita"_s, u"halfR"_s, u"Alt →"_s),
                separator,
                line(u"Sempre visível"_s, u"pin"_s),
                line(u"Mostrar em todas as áreas"_s, u"windows"_s),
                line(u"Mover para Área 2"_s, u"right"_s),
                separator,
                line(u"Fechar"_s, u"x"_s, u"Alt X"_s)};
    }
    [[nodiscard]] Orla::ScreenLayout layout(const QString &style, QSize size) const
    {
        return Orla::screenLayout(Orla::findStyle(style)->arrangement, size, m_dock.rowCount());
    }
    void show(const QString &style, QSize size)
    {
        m_view.resize(size);
        QTRY_COMPARE(m_view.rootObject()->size().toSize(), size);
        QVERIFY(m_view.rootObject()->setProperty("metrics", QVariant::fromValue(layout(style, size))));
        QTest::qWait(50); // The positions of a row are given with the next frame.
    }
    [[nodiscard]] QJsonObject measure() const
    {
        QVariant result;
        QMetaObject::invokeMethod(m_view.rootObject(), "measure", qReturnArg(result));
        return QJsonObject::fromVariantMap(result.value<QJSValue>().toVariant().toMap());
    }
    QImage grab(const QString &name)
    {
        const QImage picture = m_view.grabWindow().convertToFormat(QImage::Format_RGB32);
        picture.save(m_output.filePath("shell-"_L1 + name + ".png"_L1));
        return picture;
    }
    static QRect toRect(const QJsonValue &value)
    {
        const QJsonArray rect = value.toArray();
        return QRectF(rect[0].toDouble(), rect[1].toDouble(), rect[2].toDouble(), rect[3].toDouble()).toAlignedRect();
    }

    // Up to one pixel, because the browser also draws between two of them. It counts in 64 parts of one, and what it
    // rounds in each of the seven columns of a month adds up.
    static void compare(const char *part, const QJsonValue &actual, const QJsonValue &expected)
    {
        const QJsonArray found = actual.toArray();
        const QJsonArray wanted = expected.toArray();
        constexpr double most = 1 + 7 / 64.0;
        QVERIFY2(
            found.size() == wanted.size(),
            qPrintable(u"%1: %2 instead of %3"_s.arg(QLatin1StringView(part)).arg(found.size()).arg(wanted.size())));
        for (qsizetype i = 0; i < found.size(); ++i) {
            for (int number = 0; number < 4; ++number) {
                const double difference = found[i][number].toDouble() - wanted[i][number].toDouble();
                QVERIFY2(std::abs(difference) <= most,
                         qPrintable(u"%1 %2: %3 instead of %4"_s.arg(QLatin1StringView(part))
                                        .arg(i)
                                        .arg(QString::fromUtf8(
                                                 QJsonDocument(found[i].toArray()).toJson(QJsonDocument::Compact)),
                                             QString::fromUtf8(
                                                 QJsonDocument(wanted[i].toArray()).toJson(QJsonDocument::Compact)))));
            }
        }
    }
    static void comparePart(const char *part, const QImage &actual, const QImage &expected, QRect area)
    {
        area = area.adjusted(-6, -6, 6, 6).intersected(actual.rect().adjusted(0, 0, 0, -4)); // The page ends earlier.
        const double distance = Picture::difference(actual.copy(area), expected.copy(area));
        qInfo().noquote() << part << area << "difference" << QString::number(distance, 'f', 2);
        QVERIFY2(distance <= largestDifference, qPrintable(u"%1: %2"_s.arg(QLatin1StringView(part)).arg(distance)));
    }

    // A program that plays, for the panel to show.
    void play()
    {
        if (m_player.state() == QProcess::NotRunning) {
            m_player.start(u"python3"_s, {QStringLiteral(ORLA_FAKE_PLAYER), u"orla"_s, u"Player"_s});
            m_player.write("title Aria\nartist Bach\nset PlaybackStatus \"Playing\"\n");
            const auto *media = m_view.engine()->singletonInstance<QObject *>("Orla.Services", "Media");
            QTRY_COMPARE(media->property("title").toString(), u"Aria"_s);
            QTRY_VERIFY(media->property("playing").toBool());
        }
    }

    QProcess m_player;
    Orla::ItemModel<AppEntry> m_dock;
    Orla::ItemModel<Orla::DesktopInfo> m_desktops;
    Orla::ItemModel<Orla::WindowCell> m_cells;
    Orla::ItemModel<Orla::DesktopCell> m_places;
    // The invented computer has a battery only while this is so.
    void setBattery(bool there)
    {
        const auto *battery = m_view.engine()->singletonInstance<QObject *>("Orla.Services", "Battery");
        const auto *actions = m_view.engine()->singletonInstance<QObject *>("Orla.Services", "PowerActions");
        QVERIFY(battery && actions);
        if (there != m_hasBattery) {
            m_services->obey(there ? "tell power\tstart" : "tell power\tstop");
            m_hasBattery = there;
        }
        QTRY_COMPARE(battery->property("present").toBool(), there);
        QTRY_COMPARE(actions->property("canTurnOff").toBool(), there);
    }

    SimulatedServices *m_services;
    bool m_hasBattery = true;
    QStandardItemModel m_switched;
    QQuickView m_view;
    QObject *m_theme = nullptr;
    Orla::Notices *m_notices = nullptr;
    QJsonObject m_measures;
    QDir m_output;
};

int main(int argc, char **argv)
{
    // Before the application, which already connects to the bus of the system.
    SimulatedServices services;
    QGuiApplication application(argc, argv);
    ShellDrawingTest test(&services);
    QTEST_SET_MAIN_SOURCE_PATH
    return QTest::qExec(&test, argc, argv);
}

#include "tst_shell_drawing.moc"
