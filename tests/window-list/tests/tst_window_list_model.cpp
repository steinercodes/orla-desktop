#include "window_list_model.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace orla::proof;

class FakeWindowSource : public WindowSource
{
    Q_OBJECT

public:
    using WindowSource::WindowSource;

    [[nodiscard]] QList<WindowInfo> windows() const override { return initial; }
    bool activate(const QString &id) override { return record(u"activate "_s + id); }
    bool setMinimized(const QString &id, bool minimized) override
    {
        return record((minimized ? u"minimize "_s : u"restore "_s) + id);
    }
    bool close(const QString &id) override { return record(u"close "_s + id); }
    bool moveToDesktop(const QString &id, const QString &desktopId) override
    {
        return record(u"move "_s + id + u' ' + desktopId);
    }

    QList<WindowInfo> initial;
    QStringList requests;
    bool accept = true;

private:
    bool record(const QString &request)
    {
        requests.append(request);
        return accept;
    }
};

class WindowListModelTest : public QObject
{
    Q_OBJECT

    static WindowInfo window(const QString &id, const QString &appId = u"firefox"_s)
    {
        return {.id = id, .appId = appId, .title = u"Title "_s + id, .desktops = {u"d1"_s}};
    }
    static AppIdentity identity() { return AppIdentity({{u"firefox.desktop"_s, u"Firefox"_s, {}}}); }

private slots:
    void listsInitialWindows()
    {
        FakeWindowSource source;
        source.initial = {window(u"a"_s), window(u"b"_s)};
        const WindowListModel model(source, identity());
        QCOMPARE(model.rowCount(), 2);
    }

    void followsAdditionChangeAndRemoval()
    {
        FakeWindowSource source;
        WindowListModel model(source, identity());
        const QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QSignalSpy changes(&model, &QAbstractItemModel::dataChanged);

        WindowInfo info = window(u"a"_s);
        Q_EMIT source.windowAdded(info);
        QCOMPARE(model.rowCount(), 1);
        Q_EMIT source.windowChanged(info);
        QCOMPARE(changes.count(), 0);
        info.minimized = true;
        Q_EMIT source.windowChanged(info);
        QCOMPARE(changes.count(), 1);
        QCOMPARE(model.data(model.index(0), WindowListModel::MinimizedRole).toBool(), true);
        Q_EMIT source.windowRemoved(u"a"_s);
        Q_EMIT source.windowRemoved(u"a"_s);
        QCOMPARE(model.rowCount(), 0);
    }

    void repeatedAdditionDoesNotDuplicate()
    {
        FakeWindowSource source;
        const WindowListModel model(source, identity());
        Q_EMIT source.windowAdded(window(u"a"_s));
        Q_EMIT source.windowAdded(window(u"a"_s));
        QCOMPARE(model.rowCount(), 1);
    }

    void hidesWindowsThatSkipTheTaskbar()
    {
        FakeWindowSource source;
        const WindowListModel model(source, identity());
        WindowInfo surface = window(u"bar"_s, u"orla-layer-surfaces"_s);
        surface.skipTaskbar = true;
        Q_EMIT source.windowAdded(surface);
        QCOMPARE(model.rowCount(), 0);

        // The flag may arrive after the window was announced.
        WindowInfo late = window(u"late"_s);
        Q_EMIT source.windowAdded(late);
        QCOMPARE(model.rowCount(), 1);
        late.skipTaskbar = true;
        Q_EMIT source.windowChanged(late);
        QCOMPARE(model.rowCount(), 0);
    }

    void unknownAppStaysUnknown()
    {
        FakeWindowSource source;
        source.initial = {window(u"a"_s, u"mystery"_s)};
        source.initial.first().title = u"Firefox"_s;
        const WindowListModel model(source, identity());
        QCOMPARE(model.data(model.index(0), WindowListModel::DesktopEntryRole).toString(), QString());
        QCOMPARE(model.data(model.index(0), WindowListModel::AppIdRole).toString(), u"mystery"_s);
    }

    void forwardsActionsToTheRightWindow()
    {
        FakeWindowSource source;
        source.initial = {window(u"a"_s), window(u"b"_s)};
        WindowListModel model(source, identity());
        QVERIFY(model.activate(u"b"_s));
        QVERIFY(model.setMinimized(u"a"_s, true));
        QVERIFY(model.setMinimized(u"a"_s, false));
        QVERIFY(model.moveToDesktop(u"b"_s, u"d2"_s));
        QVERIFY(model.close(u"b"_s));
        QCOMPARE(source.requests, QStringList({u"activate b"_s, u"minimize a"_s, u"restore a"_s, u"move b d2"_s, u"close b"_s}));
    }

    void actionOnRemovedWindowIsRefused()
    {
        FakeWindowSource source;
        source.initial = {window(u"a"_s)};
        WindowListModel model(source, identity());
        Q_EMIT source.windowRemoved(u"a"_s);
        QVERIFY(!model.close(u"a"_s));
        QVERIFY(source.requests.isEmpty());
    }

    void reportsRefusalFromTheSource()
    {
        FakeWindowSource source;
        source.initial = {window(u"a"_s)};
        source.accept = false;
        WindowListModel model(source, identity());
        QVERIFY(!model.close(u"a"_s));
    }
};

QTEST_GUILESS_MAIN(WindowListModelTest)

#include "tst_window_list_model.moc"
