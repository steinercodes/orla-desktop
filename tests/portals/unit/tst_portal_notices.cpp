#include "active_share.h"
#include "fake_workspace.h"
#include "notice_messenger.h"
#include "notification_portal.h"
#include "sharing_notices.h"

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QSignalSpy>
#include <QTest>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
constexpr auto service = "org.freedesktop.Notifications"_L1;
constexpr auto path = "/org/freedesktop/Notifications"_L1;
} // namespace

// The notices of the session, invented, on a connection of their own.
class FakeNotices : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")

public:
    struct Got {
        uint replaces = 0;
        QString name{};
        QString title{};
        QString body{};
        QStringList actions{};
        QVariantMap hints{};
    };

    FakeNotices()
    {
        m_bus.registerObject(path, this, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals);
        m_bus.registerService(service);
    }
    ~FakeNotices() override
    {
        m_bus.unregisterService(service);
        m_bus.unregisterObject(path);
        // While the connection is there, which has to answer the calls that it did not get.
        QCoreApplication::removePostedEvents(this);
        QDBusConnection::disconnectFromBus(u"notices"_s);
    }
    Q_DISABLE_COPY_MOVE(FakeNotices)

    // Answers only when the test says so.
    bool waits = false;
    QList<Got> got;
    QList<uint> closed;

    void answer(uint number)
    {
        m_bus.send(m_call.createReply(number));
    }

public Q_SLOTS:
    uint Notify(const QString &name, uint replaces, const QString & /*icon*/, const QString &title, const QString &body,
                const QStringList &actions, const QVariantMap &hints, int /*time*/)
    {
        got.append({replaces, name, title, body, actions, hints});
        if (waits) {
            setDelayedReply(true);
            m_call = message();
        }
        return replaces != 0 ? replaces : ++m_last;
    }
    void CloseNotification(uint number)
    {
        closed.append(number);
        Q_EMIT NotificationClosed(number, 3);
    }

Q_SIGNALS:
    void ActivationToken(uint number, const QString &token);
    void ActionInvoked(uint number, const QString &action);
    void NotificationClosed(uint number, uint reason);

private:
    QDBusConnection m_bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"notices"_s);
    QDBusMessage m_call;
    uint m_last = 0;
};

class PortalNoticesTest : public QObject
{
    Q_OBJECT

    static NoticeMessage titled(const QString &title)
    {
        return {.name = u"Program"_s, .title = title};
    }

    FakeWorkspace m_workspace;
    AppCatalog m_catalog;
    Choices m_choices{m_workspace, m_catalog};

private Q_SLOTS:
    void readsANotice()
    {
        const PortalNotice notice = noticeOfPortal(
            u"org.example.App"_s, u"App"_s,
            {{u"title"_s, u"Title"_s},
             {u"body"_s, u"1 < 2 & <b>plain</b>"_s},
             {u"icon"_s, u"mail"_s},
             {u"priority"_s, u"urgent"_s},
             {u"sound"_s, u"silent"_s},
             {u"default-action"_s, u"app.open"_s},
             {u"default-action-target"_s, 7},
             {u"buttons"_s, QVariant::fromValue(QList<QVariantMap>{{{u"label"_s, u"Yes"_s}, {u"action"_s, u"yes"_s}},
                                                                   {{u"label"_s, u"No name"_s}}})}});
        QCOMPARE(notice.message.name, u"App"_s);
        QCOMPARE(notice.message.title, u"Title"_s);
        // The server reads marks, and this text has none.
        QCOMPARE(notice.message.body, u"1 &lt; 2 &amp; &lt;b&gt;plain&lt;/b&gt;"_s);
        QCOMPARE(notice.message.icon, u"mail"_s);
        QCOMPARE(notice.message.hints.value(u"desktop-entry"_s), u"org.example.App"_s);
        QCOMPARE(notice.message.hints.value(u"urgency"_s), QVariant::fromValue(uchar(2)));
        QCOMPARE(notice.message.hints.value(u"suppress-sound"_s), true);
        QCOMPARE(notice.message.actions, QStringList({u"default"_s, {}, u"button-0"_s, u"Yes"_s}));
        QCOMPARE(notice.actions.value(u"default"_s), (PortalAction{.name = u"app.open"_s, .target = 7}));
        QCOMPARE(notice.actions.value(u"button-0"_s), (PortalAction{.name = u"yes"_s}));
    }

    void whereItAppears_data()
    {
        QTest::addColumn<QStringList>("ways");
        QTest::addColumn<QString>("hint");
        QTest::addColumn<QVariant>("value");
        QTest::newRow("passing") << QStringList{u"transient"_s} << u"transient"_s << QVariant(true);
        QTest::newRow("list") << QStringList{u"tray"_s} << u"x-orla-only-list"_s << QVariant(true);
        QTest::newRow("stays") << QStringList{u"persistent"_s} << u"resident"_s << QVariant(true);
        QTest::newRow("not when locked") << QStringList{u"hide-on-lockscreen"_s} << u"x-orla-lock"_s
                                         << QVariant(u"nothing"_s);
        QTest::newRow("only who") << QStringList{u"hide-content-on-lockscreen"_s} << u"x-orla-lock"_s
                                  << QVariant(u"sender"_s);
        QTest::newRow("both") << QStringList{u"hide-content-on-lockscreen"_s, u"hide-on-lockscreen"_s}
                              << u"x-orla-lock"_s << QVariant(u"nothing"_s);
        QTest::newRow("unknown") << QStringList{u"show-as-new"_s, u"blink"_s} << u"x-orla-lock"_s << QVariant();
    }
    void whereItAppears()
    {
        QFETCH(const QStringList, ways);
        QFETCH(const QString, hint);
        QFETCH(const QVariant, value);
        const PortalNotice notice = noticeOfPortal({}, u"App"_s, {{u"title"_s, u"T"_s}, {u"display-hint"_s, ways}});
        QCOMPARE(notice.message.hints.value(hint), value);
        QVERIFY(!notice.message.hints.contains(u"desktop-entry"_s));
    }

    void badContentIsLeftOut()
    {
        const PortalNotice notice = noticeOfPortal(u"a"_s, u"A"_s,
                                                   {{u"title"_s, 5},
                                                    {u"body"_s, QStringList{u"x"_s}},
                                                    {u"icon"_s, u"/home/person/secret.png"_s},
                                                    {u"buttons"_s, u"none"_s},
                                                    {u"display-hint"_s, 3}});
        QCOMPARE(notice.message.icon, QString());
        QCOMPARE(notice.message.actions, QStringList());
        QList<QVariantMap> many;
        for (int i = 0; i < 100; ++i) {
            many.append({{u"label"_s, u"L"_s}, {u"action"_s, u"a"_s}});
        }
        QCOMPARE(noticeOfPortal({}, {}, {{u"buttons"_s, QVariant::fromValue(many)}}).actions.size(), 8);
    }

    void keepsOneNoticeForEachKey()
    {
        FakeNotices server;
        NoticeMessenger messenger(QDBusConnection::sessionBus());
        QSignalSpy chosen(&messenger, &NoticeMessenger::chosen);
        QSignalSpy gone(&messenger, &NoticeMessenger::gone);
        messenger.send(u"a"_s, titled(u"One"_s));
        QTRY_COMPARE(server.got.size(), 1);
        QCOMPARE(server.got.at(0).replaces, 0);
        QTest::qWait(50);
        messenger.send(u"a"_s, titled(u"Two"_s));
        QTRY_COMPARE(server.got.size(), 2);
        QCOMPARE(server.got.at(1).replaces, 1);
        QTest::qWait(50);
        Q_EMIT server.ActivationToken(1, u"token"_s);
        Q_EMIT server.ActionInvoked(1, u"yes"_s);
        Q_EMIT server.ActionInvoked(99, u"yes"_s); // Of another program.
        QTRY_COMPARE(chosen.size(), 1);
        QCOMPARE(chosen.at(0), QVariantList({u"a"_s, u"yes"_s, u"token"_s}));
        messenger.withdraw(u"a"_s);
        QTRY_COMPARE(server.closed, QList<uint>{1});
        messenger.withdraw(u"a"_s);
        messenger.withdraw(u"never"_s);
        QTest::qWait(50);
        QCOMPARE(gone.size(), 1);
        QCOMPARE(chosen.size(), 1);
    }

    // An application may change its mind faster than the server answers.
    void changesWhileItWaitsForTheNumber()
    {
        FakeNotices server;
        server.waits = true;
        NoticeMessenger messenger(QDBusConnection::sessionBus());
        QSignalSpy gone(&messenger, &NoticeMessenger::gone);
        messenger.send(u"a"_s, titled(u"One"_s));
        QTRY_COMPARE(server.got.size(), 1);
        messenger.send(u"a"_s, titled(u"Two"_s));
        messenger.send(u"a"_s, titled(u"Three"_s));
        server.answer(5);
        QTRY_COMPARE(server.got.size(), 2);
        QCOMPARE(server.got.at(1).title, u"Three"_s);
        QCOMPARE(server.got.at(1).replaces, 5);
        messenger.withdraw(u"a"_s);
        QVERIFY(server.closed.isEmpty());
        server.answer(5);
        QTRY_COMPARE(server.closed, QList<uint>{5});
        QCOMPARE(gone.size(), 1);
        // And one that comes back after that.
        messenger.send(u"a"_s, titled(u"Four"_s));
        QTRY_COMPARE(server.got.size(), 3);
        messenger.withdraw(u"a"_s);
        messenger.send(u"a"_s, titled(u"Five"_s));
        server.answer(6);
        QTRY_COMPARE(server.got.size(), 4);
        QCOMPARE(server.got.at(3).title, u"Five"_s);
    }

    void nobodyShowsTheNotices()
    {
        NoticeMessenger messenger(QDBusConnection::sessionBus());
        QSignalSpy gone(&messenger, &NoticeMessenger::gone);
        messenger.send(u"a"_s, titled(u"One"_s));
        QTRY_COMPARE(gone.size(), 1);
    }

    void answersOfThePerson()
    {
        FakeNotices server;
        NoticeMessenger messenger(QDBusConnection::sessionBus());
        QObject parent;
        NotificationPortal portal(messenger, m_choices, &parent);
        QSignalSpy invoked(&portal, &NotificationPortal::ActionInvoked);
        portal.AddNotification(
            u"org.example.App"_s, u"n1"_s,
            {{u"title"_s, u"T"_s}, {u"default-action"_s, u"open"_s}, {u"default-action-target"_s, u"room"_s}});
        QTRY_COMPARE(server.got.size(), 1);
        QTest::qWait(50);
        Q_EMIT server.ActivationToken(1, u"token"_s);
        Q_EMIT server.ActionInvoked(1, u"default"_s);
        Q_EMIT server.ActionInvoked(1, u"unknown"_s);
        QTRY_COMPARE(invoked.size(), 1);
        QCOMPARE(invoked.at(0).sliced(0, 3), QVariantList({u"org.example.App"_s, u"n1"_s, u"open"_s}));
        const QVariantList parameter = invoked.at(0).at(3).toList();
        QCOMPARE(parameter.size(), 2);
        QCOMPARE(parameter.at(0), u"room"_s);
        QCOMPARE(parameter.at(1).toMap().value(u"activation-token"_s), u"token"_s);
        // Two applications may use the same id.
        portal.AddNotification(u"org.example.Other"_s, u"n1"_s, {{u"title"_s, u"T"_s}});
        QTRY_COMPARE(server.got.size(), 2);
        QCOMPARE(server.got.at(1).replaces, 0);
        QTest::qWait(50);
        portal.RemoveNotification(u"org.example.App"_s, u"n1"_s);
        QTRY_COMPARE(server.closed, QList<uint>{1});
        portal.AddNotification(u"org.example.App"_s, QString(5000, u'x'), {{u"title"_s, u"T"_s}});
        QTest::qWait(50);
        QCOMPARE(server.got.size(), 2);
    }

    // The keyboard reaches this one.
    void whatIsSharedIsInTheListToo()
    {
        FakeNotices server;
        NoticeMessenger messenger(QDBusConnection::sessionBus());
        ActiveShares shares;
        const SharingNotices notices(messenger, shares);
        const QSignalSpy stops(&shares, &ActiveShares::stopRequested);
        shares.add({.id = u"/s/1"_s, .application = u"Meetings"_s, .source = u"DP-1"_s});
        QTRY_COMPARE(server.got.size(), 1);
        QCOMPARE(server.got.at(0).body, u"Meetings sees “DP-1”"_s);
        QCOMPARE(server.got.at(0).hints.value(u"x-orla-only-list"_s), true);
        QTest::qWait(50);
        Q_EMIT server.ActionInvoked(1, u"stop"_s);
        QTRY_COMPARE(stops, (QList<QVariantList>{{u"/s/1"_s}}));
        shares.remove(u"/s/1"_s);
        QTRY_COMPARE(server.closed, QList<uint>{1});
    }
};

QTEST_MAIN(PortalNoticesTest)
#include "tst_portal_notices.moc"
