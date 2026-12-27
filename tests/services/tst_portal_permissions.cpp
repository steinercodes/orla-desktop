#include "app_permissions.h"

#include <QDBusConnectionInterface>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0023, R8, with the real store of xdg-desktop-portal, in a directory and on a bus of the test.
class PortalPermissionsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void cleanup();
    void readsWritesAndForgets();
    void showsWhatIsRemembered();
    void followsTheOthers();
    void withdraws();
    void withoutAStore();

private:
    void start();
    void store(const QString &table, const QString &id, const QString &application, const QStringList &permissions);
    static StoredPermissions stored(PermissionStore &store, const QString &table, const QString &id)
    {
        StoredPermissions result;
        bool done = false;
        store.read(table, id, [&](const StoredPermissions &found, bool) {
            result = found;
            done = true;
        });
        return QTest::qWaitFor([&done] { return done; }) ? result : StoredPermissions();
    }
    static QStringList lines(const AppPermissions &permissions)
    {
        QStringList result;
        for (const AppPermission &one : permissions.all()) {
            result.append(one.kind + u' ' + one.application + (one.allowed ? u" yes"_s : u" no"_s));
        }
        return result;
    }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QProcess> m_process;
    QDBusConnection m_bus = QDBusConnection::sessionBus(); // Private to this test.
};

void PortalPermissionsTest::start()
{
    m_process = std::make_unique<QProcess>();
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert(u"XDG_DATA_HOME"_s, m_folder->path());
    m_process->setProcessEnvironment(environment);
    m_process->start(u"/usr/lib/xdg-permission-store"_s);
    QTRY_VERIFY(m_bus.interface()->isServiceRegistered(u"org.freedesktop.impl.portal.PermissionStore"_s));
}

void PortalPermissionsTest::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    if (qstrcmp(QTest::currentTestFunction(), "withoutAStore") != 0) {
        start();
    }
}

void PortalPermissionsTest::cleanup()
{
    if (m_process) {
        m_process->terminate();
        m_process->waitForFinished();
        m_process.reset();
    }
}

void PortalPermissionsTest::store(const QString &table, const QString &id, const QString &application,
                                  const QStringList &permissions)
{
    PermissionStore other(m_bus);
    bool done = false;
    other.write(table, id, application, permissions, [&done] { done = true; });
    QTRY_VERIFY(done);
}

void PortalPermissionsTest::readsWritesAndForgets()
{
    PermissionStore store(m_bus);
    std::optional<bool> isReachable;
    store.read(u"screenshot"_s, u"screenshot"_s, [&isReachable](const StoredPermissions &found, bool reachable) {
        QVERIFY(found.isEmpty());
        isReachable = reachable;
    });
    // What was never written is not an error.
    QTRY_COMPARE(isReachable, std::optional(true));
    this->store(u"screenshot"_s, u"screenshot"_s, u"org.example.App"_s, {u"yes"_s});
    this->store(u"screenshot"_s, u"screenshot"_s, {}, {u"ask"_s});
    QCOMPARE(stored(store, u"screenshot"_s, u"screenshot"_s),
             (StoredPermissions{{{}, {u"ask"_s}}, {u"org.example.App"_s, {u"yes"_s}}}));
    bool done = false;
    store.forget(u"screenshot"_s, u"screenshot"_s, u"org.example.App"_s, [&done] { done = true; });
    QTRY_VERIFY(done);
    QCOMPARE(stored(store, u"screenshot"_s, u"screenshot"_s), (StoredPermissions{{{}, {u"ask"_s}}}));
}

void PortalPermissionsTest::showsWhatIsRemembered()
{
    store(u"devices"_s, u"camera"_s, u"org.example.App"_s, {u"no"_s});
    store(u"devices"_s, u"microphone"_s, u"org.example.App"_s, {u"yes"_s}); // Nobody asks for it.
    store(u"location"_s, u"location"_s, u"org.example.App"_s, {u"CITY"_s, u"12345"_s});
    store(u"location"_s, u"location"_s, u"org.example.Other"_s, {u"NONE"_s, u"0"_s});
    store(u"screenshot"_s, u"screenshot"_s, u"org.example.App"_s, {u"yes"_s});
    store(u"screenshot"_s, u"screenshot"_s, {}, {u"ask"_s});
    store(u"notifications"_s, u"notification"_s, {}, {u"no"_s});
    AppPermissions permissions(m_bus);
    QTest::qWait(100);
    QVERIFY(permissions.all().isEmpty());
    permissions.setWatching(true);
    QTRY_COMPARE(lines(permissions), QStringList({u"screenshot org.example.App yes"_s, u"camera org.example.App no"_s,
                                                  u"location org.example.App yes"_s, u"location org.example.Other no"_s,
                                                  u"notifications  no"_s}));
    QVERIFY(permissions.isAvailable());
}

void PortalPermissionsTest::followsTheOthers()
{
    AppPermissions permissions(m_bus);
    permissions.setWatching(true);
    QTRY_VERIFY(permissions.isAvailable());
    store(u"inhibit"_s, u"inhibit"_s, u"org.example.App"_s, {u"no"_s});
    QTRY_COMPARE(lines(permissions), QStringList{u"inhibit org.example.App no"_s});
    permissions.setWatching(false);
    store(u"inhibit"_s, u"inhibit"_s, u"org.example.Other"_s, {u"no"_s});
    QTest::qWait(100);
    QCOMPARE(permissions.all().size(), 1);
    permissions.setWatching(true);
    QTRY_COMPARE(permissions.all().size(), 2);
}

void PortalPermissionsTest::withdraws()
{
    store(u"devices"_s, u"camera"_s, u"org.example.App"_s, {u"no"_s});
    store(u"screenshot"_s, u"screenshot"_s, {}, {u"yes"_s});
    AppPermissions permissions(m_bus);
    permissions.setWatching(true);
    QTRY_COMPARE(permissions.all().size(), 2);
    permissions.withdraw(u"camera"_s, u"org.example.App"_s);
    permissions.withdraw(u"unknown"_s, u"org.example.App"_s);
    QTRY_COMPARE(lines(permissions), QStringList{u"screenshot  yes"_s});
    // The unidentified ones are asked each time, and not once for all of them.
    permissions.withdraw(u"screenshot"_s, {});
    QTRY_VERIFY(permissions.all().isEmpty());
    PermissionStore store(m_bus);
    QCOMPARE(stored(store, u"screenshot"_s, u"screenshot"_s), (StoredPermissions{{{}, {u"ask"_s}}}));
    QVERIFY(stored(store, u"devices"_s, u"camera"_s).isEmpty());
}

void PortalPermissionsTest::withoutAStore()
{
    AppPermissions permissions(m_bus);
    const QSignalSpy changed(&permissions, &AppPermissions::changed);
    permissions.setWatching(true);
    QTRY_COMPARE(changed.size(), 6);
    QVERIFY(!permissions.isAvailable());
    QVERIFY(permissions.all().isEmpty());
    // It comes later than the page that shows them.
    start();
    QTRY_VERIFY(permissions.isAvailable());
}

QTEST_GUILESS_MAIN(PortalPermissionsTest)
#include "tst_portal_permissions.moc"
