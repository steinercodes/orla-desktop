#include "appearance_settings.h"
#include "desktop_settings.h"
#include "own_bus.h"
#include "window_places.h"

#include <QDBusConnection>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QDir>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <chrono>
#include <memory>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;
using Orla::WindowPlaces;

namespace
{
QJsonObject object(const char *text)
{
    return QJsonDocument::fromJson(text).object();
}
} // namespace

// The shell's side of the conversation with the script of KWin, whose part is played here. Runs in a private bus.
class WindowPlacesTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(qEnvironmentVariable("XDG_CONFIG_HOME").startsWith(QDir::tempPath()));
        QVERIFY(Orla::ownBus().registerService(u"org.orla.Shell"_s));
        QVERIFY(m_kwin.registerService(u"org.kde.KWin"_s));
    }
    void init()
    {
        QFile::remove(QDir(qEnvironmentVariable("XDG_CONFIG_HOME")).filePath(u"orlarc"_s));
        m_settings = std::make_unique<Orla::DesktopSettings>(Orla::AppearanceSettings::openConfig());
        m_places = std::make_unique<WindowPlaces>(*m_settings);
    }
    void cleanup()
    {
        m_places.reset();
        m_settings.reset();
    }

    void firstAnswerHasThePreferences()
    {
        QVERIFY(!m_places->isAvailable());
        const QJsonArray orders = wait(true);
        QVERIFY(m_places->isAvailable());
        QCOMPARE(orders, QJsonArray{object(R"({"preferences": {"gap": 8, "snaps": true, "suggests": true,
                                               "opensMaximized": false, "refit": false}})")});
    }

    void answersOnlyWhenThereIsAnOrder()
    {
        wait(true);
        const auto pending = ask(false);
        QTest::qWait(200);
        QVERIFY(!pending->isFinished());
        m_places->take(u"{one}"_s, {0, 0, .5, 1}, {QVariant(QVariantList{.5, 0, .5, 1})}, u"DP-1"_s);
        QCOMPARE(answer(*pending), QJsonArray{object(R"({"take": {"window": "{one}", "place": [0, 0, 0.5, 1],
                                                         "rest": [[0.5, 0, 0.5, 1]], "output": "DP-1"}})")});
    }

    void ordersWaitForTheScript()
    {
        m_places->arrange(u"columns"_s); // Nobody was there to do it, and it is not done later.
        wait(true);
        m_places->arrange(u"grid"_s);
        m_places->arrange(u"cascade"_s, u"DP-1"_s);
        m_places->arrange(u"anything"_s); // Not one of them.
        QCOMPARE(wait(false), (QJsonArray{object(R"({"arrange": {"kind": "grid", "output": ""}})"),
                                          object(R"({"arrange": {"kind": "cascade", "output": "DP-1"}})")}));
    }

    void desktopsChangeTheirOrder()
    {
        wait(true);
        m_places->moveDesktop(u"{one}"_s, 2);
        m_places->moveDesktop(u"{one}"_s, -1);
        m_places->moveDesktop({}, 1);
        QCOMPARE(wait(false), QJsonArray{object(R"({"desktop": {"id": "{one}", "position": 2}})")});
    }

    void orderOfAPlaceThatIsNoneIsRefused()
    {
        wait(true);
        QTest::failOnWarning(QRegularExpression(u"cannot reach"_s));
        for (const QVariantList &place : {QVariantList{},
                                          {0, 0, 1},
                                          {0, 0, 1.2, 1},
                                          {-.1, 0, 1, 1},
                                          {0, 0, 0, 1},
                                          {0, 0, u"x"_s, 1},
                                          {.6, 0, .5, 1}}) {
            m_places->take(u"{one}"_s, place, {}, {});
        }
        m_places->take({}, {0, 0, .5, 1}, {}, {});
        m_places->arrange(u"columns"_s);
        QCOMPARE(wait(false), QJsonArray{object(R"({"arrange": {"kind": "columns", "output": ""}})")});
    }

    void changedPreferencesAreTold()
    {
        wait(true);
        auto pending = ask(false);
        m_settings->useStyle(u"farol"_s);
        QJsonObject told = answer(*pending)[0]["preferences"_L1].toObject();
        QCOMPARE(told["gap"_L1], 14);
        QVERIFY(told["refit"_L1].toBool());
        // Windows only move when the arrangement of the screen is another one.
        pending = ask(false);
        m_settings->setClock(false);
        QTest::qWait(100);
        QVERIFY(!pending->isFinished());
        Orla::Arrangement arrangement = m_settings->arrangement();
        arrangement.dockPosition = u"left"_s;
        m_settings->setArrangement(arrangement);
        told = answer(*pending)[0]["preferences"_L1].toObject();
        QCOMPARE(told["gap"_L1], 14);
        QVERIFY(told["refit"_L1].toBool());
    }

    void scriptThatStartsAgainIsToldAgain()
    {
        wait(true);
        m_settings->useStyle(u"leme"_s);
        const QJsonArray orders = wait(true);
        QCOMPARE(orders.size(), 1);
        QCOMPARE(orders[0]["preferences"_L1]["gap"_L1], 6);
    }

    // D-Bus would give up after 25 seconds, and the script would think that the shell is gone.
    void answersBeforeTheScriptGivesUp()
    {
        QVERIFY(WindowPlaces::longestWait < 20s);
        m_places.reset();
        m_places = std::make_unique<WindowPlaces>(*m_settings, 100ms);
        wait(true);
        QCOMPARE(wait(false), QJsonArray());
        QVERIFY(m_places->isAvailable());
        QTRY_VERIFY(!m_places->isAvailable()); // Nobody came back.
    }

    void onlyTheCompositorIsHeard()
    {
        QDBusConnection other = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"other"_s);
        for (const auto &[method, arguments] : {std::pair(u"Wait"_s, QVariantList{true}),
                                                {u"Report"_s, {uR"({"preview": null})"_s}},
                                                {u"ShowMenu"_s, {u"{one}"_s, 1., 1.}},
                                                {u"ShowLayouts"_s, {u"{one}"_s, 1., 1., false}},
                                                {u"LeaveLayouts"_s, {}}}) {
            QDBusPendingCallWatcher watcher(other.asyncCall(message(method, arguments), 2000));
            QSignalSpy finished(&watcher, &QDBusPendingCallWatcher::finished);
            QVERIFY(finished.wait(3000));
            QCOMPARE(watcher.error().type(), QDBusError::AccessDenied);
        }
        QVERIFY(!m_places->isAvailable());
        QDBusConnection::disconnectFromBus(u"other"_s);
    }

    void framesAskForTheMenuAndTheLayouts()
    {
        QSignalSpy menu(m_places.get(), &WindowPlaces::menuRequested);
        QSignalSpy layouts(m_places.get(), &WindowPlaces::layoutsRequested);
        QSignalSpy left(m_places.get(), &WindowPlaces::layoutsLeft);
        m_kwin.send(message(u"ShowMenu"_s, {u"{one}"_s, 12., 20.5}));
        m_kwin.send(message(u"ShowLayouts"_s, {u"{two}"_s, 300., 27., true}));
        m_kwin.send(message(u"LeaveLayouts"_s, {}));
        QTRY_COMPARE(left.count(), 1);
        QCOMPARE(menu.count(), 1);
        QCOMPARE(menu[0], QVariantList({u"{one}"_s, QPointF(12, 20.5)}));
        QCOMPARE(layouts.count(), 1);
        QCOMPARE(layouts[0], QVariantList({u"{two}"_s, QPointF(300, 27), true}));
    }

    void previewAndOffer()
    {
        wait(true);
        QSignalSpy previewed(m_places.get(), &WindowPlaces::previewChanged);
        QSignalSpy offered(m_places.get(), &WindowPlaces::offerChanged);
        report(R"({"preview": {"output": "DP-1", "area": [8, 51, 708, 763]}})");
        QTRY_COMPARE(previewed.count(), 1);
        QCOMPARE(m_places->preview(), (Orla::ScreenPart{.output = u"DP-1"_s, .area = {8, 51, 708, 763}}));
        report(R"({"preview": null})");
        QTRY_COMPARE(previewed.count(), 2);
        QCOMPARE(m_places->preview(), Orla::ScreenPart());

        report(R"({"offer": {"output": "DP-1", "area": [724, 51, 708, 378], "place": [0.5, 0, 0.5, 0.5],
                             "rest": [[0.5, 0.5, 0.5, 0.5]], "windows": ["{two}", "{three}"]}})");
        QTRY_COMPARE(offered.count(), 1);
        QCOMPARE(m_places->offer(), (Orla::ScreenPart{.output = u"DP-1"_s, .area = {724, 51, 708, 378}}));
        QCOMPARE(m_places->offeredWindows(), QStringList({u"{two}"_s, u"{three}"_s}));

        m_places->fill(u"{three}"_s);
        QCOMPARE(m_places->offer(), Orla::ScreenPart());
        QCOMPARE(wait(false), QJsonArray{object(R"({"take": {"window": "{three}", "place": [0.5, 0, 0.5, 0.5],
                                                             "rest": [[0.5, 0.5, 0.5, 0.5]], "output": "DP-1"}})")});
        m_places->fill(u"{three}"_s); // There is no offer any more.
        report(R"({"offer": {"output": "DP-1", "area": [724, 51, 708, 378], "place": [0.5, 0, 0.5, 1], "rest": [],
                             "windows": ["{two}"]}})");
        QTRY_VERIFY(!m_places->offer().output.isEmpty());
        m_places->fill(u"{three}"_s); // Not one that was offered.
        m_places->dismiss();
        QVERIFY(m_places->offer().output.isEmpty());
        m_places->arrange(u"grid"_s);
        QCOMPARE(wait(false), QJsonArray{object(R"({"arrange": {"kind": "grid", "output": ""}})")});
    }

    void damagedNewsAreIgnored_data()
    {
        QTest::addColumn<QByteArray>("news");
        for (const char *news :
             {"", "null", "[]", "{", R"({"preview": 3})", R"({"preview": {"output": "", "area": [1, 2, 3, 4]}})",
              R"({"preview": {"output": "DP-1", "area": [1, 2, 3]}})",
              R"({"preview": {"output": "DP-1", "area": [1, 2, -3, 4]}})",
              R"({"preview": {"output": "DP-1", "area": [1, 2, 1e9, 4]}})",
              R"({"offer": {"output": "DP-1", "area": [1, 2, 3, 4], "place": [2, 0, 1, 1], "windows": ["a"]}})",
              R"({"offer": {"output": "DP-1", "area": [1, 2, 3, 4], "place": [0, 0, 1, 1], "windows": []}})"}) {
            QTest::newRow(news) << QByteArray(news);
        }
    }
    void damagedNewsAreIgnored()
    {
        QFETCH(QByteArray, news);
        report(news.constData());
        QTest::qWait(50);
        QCOMPARE(m_places->preview(), Orla::ScreenPart());
        QCOMPARE(m_places->offer(), Orla::ScreenPart());
    }

private:
    static QDBusMessage message(const QString &method, const QVariantList &arguments)
    {
        QDBusMessage call =
            QDBusMessage::createMethodCall(u"org.orla.Shell"_s, u"/org/orla/Windows"_s, u"org.orla.Windows"_s, method);
        call.setArguments(arguments);
        return call;
    }
    std::unique_ptr<QDBusPendingCallWatcher> ask(bool fresh)
    {
        return std::make_unique<QDBusPendingCallWatcher>(m_kwin.asyncCall(message(u"Wait"_s, {fresh}), 5000));
    }
    static QJsonArray answer(QDBusPendingCallWatcher &pending)
    {
        QSignalSpy finished(&pending, &QDBusPendingCallWatcher::finished);
        if (!pending.isFinished()) {
            finished.wait(1500);
        }
        const QDBusReply<QString> reply = pending.reply();
        return reply.isValid() ? QJsonDocument::fromJson(reply.value().toUtf8()).array()
                               : QJsonArray{reply.error().message()};
    }
    QJsonArray wait(bool fresh)
    {
        return answer(*ask(fresh));
    }
    void report(const char *news)
    {
        m_kwin.send(message(u"Report"_s, {QString::fromUtf8(news)}));
    }

    QDBusConnection m_kwin = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"kwin"_s);
    std::unique_ptr<Orla::DesktopSettings> m_settings;
    std::unique_ptr<WindowPlaces> m_places;
};

int main(int argc, char **argv)
{
    const QTemporaryDir directory;
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(directory.path()));
    const QGuiApplication application(argc, argv);
    WindowPlacesTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_window_places.moc"
