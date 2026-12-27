#include "keep_awake.h"

#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
constexpr auto service = "org.kde.Solid.PowerManagement.PolicyAgent"_L1;
constexpr auto path = "/org/kde/Solid/PowerManagement/PolicyAgent"_L1;
constexpr uint screen = 4;

// Another program of the session.
class Program
{
public:
    explicit Program(const QString &name)
        : m_name(name), m_bus(QDBusConnection::connectToBus(QDBusConnection::SessionBus, name))
    {
    }
    ~Program()
    {
        leave();
    }
    Q_DISABLE_COPY_MOVE(Program)

    // Exactly what the lock of the compositor sends: interface.cpp of kscreenlocker 6.8.4.
    QDBusMessage hold(uint policies = screen)
    {
        return ask(u"AddInhibition"_s, {policies, u"Player"_s, u"Um filme"_s});
    }
    void release(uint number)
    {
        ask(u"ReleaseInhibition"_s, {number});
    }
    void leave()
    {
        QDBusConnection::disconnectFromBus(m_name);
        m_bus = QDBusConnection(QString());
    }

private:
    QDBusMessage ask(const QString &method, const QVariantList &arguments)
    {
        QDBusMessage call = QDBusMessage::createMethodCall(service, path, service, method);
        call.setArguments(arguments);
        // The one that answers lives in this thread.
        const QDBusPendingCall answer = m_bus.asyncCall(call);
        return QTest::qWaitFor([&answer] { return answer.isFinished(); }) ? answer.reply() : QDBusMessage();
    }

    QString m_name;
    QDBusConnection m_bus;
};
} // namespace

// Spec 0023, R7.
class KeepAwakeTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void holdsUntilItIsReleased();
    void endsWithTheProgram();
    void otherPolicies();
    void tooMany();
    void oneIsThereAlready();

private:
    QDBusConnection m_bus = QDBusConnection::sessionBus(); // Private to this test.
};

void KeepAwakeTest::holdsUntilItIsReleased()
{
    const KeepAwake awake(m_bus);
    const QSignalSpy changed(&awake, &KeepAwake::changed);
    Program player(u"player"_s);
    Program other(u"other"_s);
    const uint first = player.hold().arguments().value(0).toUInt();
    const uint second = player.hold().arguments().value(0).toUInt();
    QVERIFY(first != 0 && second != 0 && first != second);
    QVERIFY(awake.isActive());
    // Not with the number of somebody else.
    other.release(first);
    other.release(second);
    QVERIFY(awake.isActive());
    player.release(first);
    QVERIFY(awake.isActive());
    player.release(second);
    QVERIFY(!awake.isActive());
    QCOMPARE(changed.size(), 2);
}

void KeepAwakeTest::endsWithTheProgram()
{
    const KeepAwake awake(m_bus);
    Program player(u"player"_s);
    Program other(u"other"_s);
    player.hold();
    player.hold();
    other.hold();
    player.leave();
    QTest::qWait(100);
    QVERIFY(awake.isActive());
    other.leave();
    QTRY_VERIFY(!awake.isActive());
}

// Orla neither suspends the computer nor changes its profile on its own, so there is nothing to keep.
void KeepAwakeTest::otherPolicies()
{
    const KeepAwake awake(m_bus);
    Program program(u"program"_s);
    const QDBusMessage answer = program.hold(3);
    QCOMPARE(answer.type(), QDBusMessage::ReplyMessage);
    QVERIFY(!awake.isActive());
    program.release(answer.arguments().value(0).toUInt());
    QVERIFY(!awake.isActive());
}

void KeepAwakeTest::tooMany()
{
    KeepAwake awake(m_bus);
    for (qsizetype i = 0; i < KeepAwake::most; ++i) {
        QVERIFY(awake.add({}, screen) != 0);
    }
    Program program(u"program"_s);
    QCOMPARE(program.hold().type(), QDBusMessage::ErrorMessage);
    QVERIFY(awake.isActive());
}

void KeepAwakeTest::oneIsThereAlready()
{
    auto first = std::make_unique<KeepAwake>(m_bus);
    QVERIFY(m_bus.interface()->isServiceRegistered(service));
    const auto other = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"second"_s);
    {
        const KeepAwake second(other);
        QCOMPARE(m_bus.interface()->serviceOwner(service).value(), m_bus.baseService());
    }
    QVERIFY(m_bus.interface()->isServiceRegistered(service));
    first.reset();
    QVERIFY(!m_bus.interface()->isServiceRegistered(service));
    QDBusConnection::disconnectFromBus(u"second"_s);
}

QTEST_GUILESS_MAIN(KeepAwakeTest)
#include "tst_keep_awake.moc"
