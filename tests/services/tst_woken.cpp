#include "bus_object.h"
#include "discs.h"
#include "object_tree.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVirtualObject>
#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
constexpr auto service = "org.orla.Test.Tired"_L1;

// A service on a busy computer: the first question to each of its methods goes by without an answer.
class Tired : public QDBusVirtualObject
{
public:
    [[nodiscard]] QString introspect(const QString & /*path*/) const override
    {
        return {};
    }
    bool handleMessage(const QDBusMessage &message, const QDBusConnection &connection) override
    {
        if (!m_asked.contains(message.member())) {
            m_asked.append(message.member());
            return connection.send(message.createErrorReply(QDBusError::NoReply, u"Too late"_s));
        }
        const QVariantMap facts{{u"State"_s, 1}};
        if (message.member() == "GetAll"_L1) {
            return connection.send(message.createReply(facts));
        }
        const ObjectMap all{{QDBusObjectPath(u"/one"_s), {{u"org.orla.Test"_s, facts}}}};
        return connection.send(message.createReply(QVariant::fromValue(all)));
    }

private:
    QStringList m_asked;
};
} // namespace

// The beginning of the services: when nobody asked for them before, and when they are slow.
class WokenTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // In a computer where no other desktop asked for it, UDisks2 only begins when the shell does. The bus of this test
    // has an invented one that is like that.
    void discs()
    {
        const QDBusConnection bus = QDBusConnection::sessionBus();
        // The network and Bluetooth are of the system, which may not want them.
        const ObjectTree patient(bus, u"org.freedesktop.UDisks2"_s, u"/org/freedesktop/UDisks2"_s);
        QTest::qWait(500);
        QVERIFY(!patient.isAvailable());
        const Discs discs(bus);
        QTRY_VERIFY(discs.isAvailable());
        QTRY_VERIFY(patient.isAvailable());
    }

    // It would look as if the computer had no such thing until the next session.
    void slow()
    {
        const auto end = qScopeGuard([] { QDBusConnection::disconnectFromBus(service); });
        QDBusConnection own = QDBusConnection::connectToBus(QDBusConnection::SessionBus, service);
        Tired tired;
        QVERIFY(own.registerVirtualObject(u"/"_s, &tired, QDBusConnection::SubPath));
        QVERIFY(own.registerService(service));
        const QDBusConnection bus = QDBusConnection::sessionBus();
        const ObjectTree tree(bus, service, u"/"_s);
        const BusObject one(bus, service, u"/one"_s, {u"org.orla.Test"_s});
        QTest::qWait(300);
        QVERIFY(!tree.isAvailable() && !one.isAvailable());
        QTRY_VERIFY(tree.isAvailable());
        QCOMPARE(tree.paths(u"org.orla.Test"_s), QStringList(u"/one"_s));
        QTRY_VERIFY(one.isAvailable());
        QCOMPARE(one.value(u"org.orla.Test"_s, u"State"_s).toInt(), 1);
    }
};

QTEST_GUILESS_MAIN(WokenTest)
#include "tst_woken.moc"
