#include "desktop_settings.h"
#include "fake_workspace.h"
#include "overview.h"
#include "overview_screen.h"
#include "shell.h"

#include <QDBusConnection>
#include <QDBusContext>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QScreen>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;
using Orla::Overview;
using Orla::OverviewScreen;

// The effect that is inside of KWin, as far as the shell knows it.
class FakeEffect : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.orla.Overview")

public:
    QStringList calls;
    bool refuses = false;

public slots:
    Q_SCRIPTABLE void Show(const QString &places)
    {
        note("show " + places);
    }
    Q_SCRIPTABLE void Drag(const QString &window, double x, double y)
    {
        note(u"drag %1 %2 %3"_s.arg(window).arg(x).arg(y));
    }
    Q_SCRIPTABLE void Hide(int duration)
    {
        note(u"hide %1"_s.arg(duration));
    }

private:
    void note(const QString &call)
    {
        calls.append(call);
        if (refuses) {
            sendErrorReply(QDBusError::AccessDenied, u"Not you"_s);
        }
    }
};

// Whether the overview is open and what it has on each monitor, with a compositor that only exists here. In a private
// bus.
class OverviewTest : public QObject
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
        m_effect = std::make_unique<FakeEffect>();
        m_kwin =
            std::make_unique<QDBusConnection>(QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"kwin"_s));
        QVERIFY(m_kwin->registerService(u"org.kde.KWin"_s));
        QVERIFY(
            m_kwin->registerObject(u"/org/orla/Overview"_s, m_effect.get(), QDBusConnection::ExportScriptableSlots));
        m_overview = std::make_unique<Overview>(*m_shell);
        m_overview->setProperty("movement", 340);
    }
    void cleanup()
    {
        m_overview.reset();
        m_effect.reset(); // While its connection is there, which has to answer the calls that it did not get.
        m_kwin.reset();
        QDBusConnection::disconnectFromBus(u"kwin"_s);
        m_shell.reset();
        m_settings.reset();
        m_config.reset();
    }

    void opensWhenTheCompositorHasThePlaces()
    {
        m_overview->setPlaces(u"DP-1"_s, {{u"{one}"_s, QVariantList{10, 20, .5}}});
        m_overview->setPlaces(u"DP-2"_s, {{u"{two}"_s, QVariantList{1500, 20, .25}}});
        QTest::qWait(20);
        QVERIFY(m_effect->calls.isEmpty());
        m_overview->show();
        QVERIFY(m_overview->isRequested() && !m_overview->isOpen());
        QTRY_VERIFY(m_overview->isOpen());
        QCOMPARE(m_effect->calls.size(), 1);
        const QJsonObject told = asked(0);
        QCOMPARE(told["duration"_L1], 340);
        QCOMPARE(told["windows"_L1],
                 QJsonObject({{u"{one}"_s, QJsonArray{10, 20, .5}}, {u"{two}"_s, QJsonArray{1500, 20, .25}}}));

        // The same places again are nothing new. A monitor that leaves takes its windows along.
        m_overview->setPlaces(u"DP-1"_s, {{u"{one}"_s, QVariantList{10, 20, .5}}});
        QTest::qWait(20);
        QCOMPARE(m_effect->calls.size(), 1);
        m_overview->setPlaces(u"DP-2"_s, {});
        QTRY_COMPARE(m_effect->calls.size(), 2);
        QCOMPARE(asked(1)["windows"_L1].toObject().keys(), QStringList{u"{one}"_s});

        m_overview->toggle();
        QVERIFY(!m_overview->isRequested() && !m_overview->isOpen());
        QTRY_COMPARE(m_effect->calls.last(), u"hide 340"_s);
        m_overview->hide();
        QTest::qWait(20);
        QCOMPARE(m_effect->calls.size(), 3);
    }

    void saysWhyItDoesNotOpen()
    {
        QSignalSpy said(m_overview.get(), &Overview::message);
        QSignalSpy opened(m_overview.get(), &Overview::openChanged);
        m_effect->refuses = true;
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"^No overview: "_s));
        m_overview->show();
        QTRY_COMPARE(said.count(), 1);
        QVERIFY(!m_overview->isRequested() && opened.isEmpty());
        // One that was only slow does it after all, and nobody would bring the windows back.
        QTRY_COMPARE(m_effect->calls.last(), u"hide 0"_s);
        // And with a compositor that does not have the effect.
        m_kwin->unregisterObject(u"/org/orla/Overview"_s);
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"^No overview: "_s));
        m_overview->show();
        QTRY_COMPARE(said.count(), 2);
        QVERIFY(!m_overview->isRequested() && opened.isEmpty());
    }

    void closedBeforeItOpened()
    {
        m_overview->show();
        QCoreApplication::processEvents(); // It asks now.
        m_overview->hide();
        QTRY_COMPARE(m_effect->calls.size(), 2);
        QTest::qWait(20);
        QVERIFY(!m_overview->isOpen());
        QCOMPARE(m_effect->calls.last(), u"hide 340"_s);
    }

    void windowThatIsDraggedReturns()
    {
        m_overview->drag(u"{one}"_s, {5, 6}); // It is not open.
        open({{u"{one}"_s, QVariantList{10, 20, .5}}});
        m_overview->drag(u"{one}"_s, {50, 60.5});
        QTRY_COMPARE(m_effect->calls.last(), u"drag {one} 50 60.5"_s);
        m_overview->drop(false);
        QTRY_COMPARE(m_effect->calls.size(), 3);
        QCOMPARE(m_effect->calls.at(2), m_effect->calls.at(0));
        // One that goes to another desktop only returns when it is still there after a while.
        m_overview->drag(u"{one}"_s, {50, 60});
        m_overview->drop(true);
        QTest::qWait(100);
        QCOMPARE(m_effect->calls.size(), 4);
        m_overview->setPlaces(u"DP-1"_s, {});
        QTRY_COMPARE(m_effect->calls.size(), 5);
        QVERIFY(asked(4)["windows"_L1].toObject().isEmpty());
        QTest::qWait(600);
        QCOMPARE(m_effect->calls.size(), 5);
    }

    void closesWhenThePersonGoesToAWindow()
    {
        m_workspace->add(u"w1"_s, u"notes"_s);
        m_workspace->add(u"w2"_s, u"firefox"_s);
        open({});
        m_shell->close({u"w2"_s});
        m_shell->activateDesktop(u"two"_s);
        QVERIFY(m_overview->isRequested());
        m_shell->activate(u"w1"_s);
        QVERIFY(!m_overview->isRequested());
    }

    void keyboardStaysInIt()
    {
        m_workspace->add(u"w1"_s, u"notes"_s);
        open({});
        m_overview->returnKeyboard();
        QVERIFY(m_workspace->asked.isEmpty());
        m_overview->hide();
        m_workspace->deactivate();
        m_overview->returnKeyboard();
        QCOMPARE(m_workspace->asked, QStringList{u"activate w1"_s});
        QVERIFY(!m_overview->isRequested());
    }

    void monitorHasItsWindows()
    {
        const auto window = [](const QString &id, QRect area, int height) {
            return Orla::WindowInfo{.id = id,
                                    .application = u"notes"_s,
                                    .title = "Title of " + id,
                                    .desktops = {u"one"_s},
                                    .geometry = area,
                                    .height = height};
        };
        m_workspace->open = {window(u"w1"_s, {100, 100, 800, 600}, 3), window(u"w2"_s, {200, 60, 400, 500}, 1),
                             window(u"w3"_s, {0, 0, 300, 300}, 2)};
        m_workspace->open[2].minimized = true;
        m_workspace->open.append(window(u"w4"_s, {700, 300, 300, 300}, 4));
        m_workspace->open[3].desktops = {u"two"_s};
        Q_EMIT m_workspace->changed();

        const Orla::ScreenLayout metrics = Orla::screenLayout(m_settings->arrangement(), {1440, 900}, 2);
        OverviewScreen screen;
        screen.setProperty("output", QGuiApplication::primaryScreen()->name());
        screen.setProperty("geometry", QRect(100, 50, 1440, 900));
        screen.setProperty("metrics", QVariant::fromValue(metrics));
        screen.setShell(m_shell.get());
        QCOMPARE(screen.windowCount(), 0); // It is not in use.
        screen.setProperty("active", true);
        QCOMPARE(screen.windowIds(), QStringList({u"w1"_s, u"w2"_s})); // In the order in which they were opened.
        const Orla::WindowCell first = screen.windows()->items().at(0);
        QCOMPARE(first.title, u"Title of w1"_s);
        QCOMPARE(first.area.size(), QSizeF(800, 600) * first.scale);
        const QVariantList place = screen.places().value(u"w1"_s).toList();
        QCOMPARE(place, QVariantList({first.area.center().x() + 100, first.area.center().y() + 50, first.scale}));

        const QList<Orla::DesktopCell> desktops = screen.desktops()->items();
        QCOMPARE(desktops.size(), 2);
        QVERIFY(desktops.at(0).current && !desktops.at(1).current);
        // The highest one last, at its place on the monitor.
        QCOMPARE(desktops.at(0).windows.size(), 2);
        const double scale = double(screen.miniature().width()) / 1440;
        QCOMPARE(desktops.at(0).windows.at(1).area, QRectF(0, 50 * scale, 800 * scale, 600 * scale));
        QCOMPARE(desktops.at(1).windows.size(), 1);

        // It follows what happens.
        QSignalSpy changed(&screen, &OverviewScreen::changed);
        m_shell->activateDesktop(u"two"_s);
        QCOMPARE(screen.windowIds(), QStringList{u"w4"_s});
        m_shell->close({u"w4"_s});
        QCOMPARE(screen.windowCount(), 0);
        QVERIFY(!changed.isEmpty());
        screen.setProperty("active", false);
        m_shell->activateDesktop(u"one"_s);
        QCOMPARE(screen.windowCount(), 0);
    }

private:
    void open(const QVariantMap &places)
    {
        m_overview->setPlaces(u"DP-1"_s, places);
        m_overview->show();
        QTRY_VERIFY(m_overview->isOpen());
    }
    [[nodiscard]] QJsonObject asked(qsizetype call) const
    {
        return QJsonDocument::fromJson(m_effect->calls.at(call).mid(5).toUtf8()).object();
    }

    KSharedConfig::Ptr m_config;
    std::unique_ptr<Orla::DesktopSettings> m_settings;
    FakeWorkspace *m_workspace = nullptr;
    std::unique_ptr<Orla::Shell> m_shell;
    std::unique_ptr<FakeEffect> m_effect;
    std::unique_ptr<QDBusConnection> m_kwin;
    std::unique_ptr<Overview> m_overview;
};

int main(int argc, char *argv[])
{
    const QTemporaryDir directory;
    for (const char *name : {"DATA_HOME", "CONFIG_HOME", "CACHE_HOME", "DATA_DIRS", "CONFIG_DIRS"}) {
        qputenv(QByteArray("XDG_").append(name).constData(),
                QFile::encodeName(directory.filePath(QString::fromLatin1(name))));
    }
    const QGuiApplication application(argc, argv);
    OverviewTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "tst_overview.moc"
