#include "fake_system.h"
#include "hotspot.h"
#include "network.h"

#include <QSysInfo>
#include <QtTest>

#include <memory>

using namespace Orla;
using namespace Qt::StringLiterals;

class HotspotTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void cleanup();
    void withoutService();
    void obstacles();
    void makesTheNetwork();
    void keepsThePassword();
    void refused();
    void endsBeforeItWorks();
    void changesHisMind();
    void passwords();

private:
    void begin(const QStringList &services = {u"network"_s}, bool plugged = true);

    std::unique_ptr<FakeSystem> m_system;
    std::unique_ptr<Hotspot> m_hotspot;
    std::unique_ptr<QSignalSpy> m_failed;
};

void HotspotTest::cleanup()
{
    m_failed.reset();
    m_hotspot.reset();
    m_system.reset();
}

void HotspotTest::begin(const QStringList &services, bool plugged)
{
    m_system = std::make_unique<FakeSystem>(services);
    m_hotspot = std::make_unique<Hotspot>(QDBusConnection::sessionBus());
    m_failed = std::make_unique<QSignalSpy>(m_hotspot.get(), &Hotspot::failed);
    m_system->tell({u"network"_s, u"pace"_s, u"5"_s});
    QTRY_COMPARE(m_hotspot->isAvailable(), services.first() != "cable"_L1);
    if (plugged) {
        m_system->tell({u"network"_s, u"plug"_s});
        QTRY_VERIFY(m_hotspot->obstacle().isEmpty());
    }
}

void HotspotTest::withoutService()
{
    m_hotspot = std::make_unique<Hotspot>(QDBusConnection::sessionBus());
    QTest::qWait(50);
    QVERIFY(!m_hotspot->isAvailable());
    m_hotspot->setOn(true);
    m_hotspot->askPassword();
    QVERIFY(!m_hotspot->isOn());
}

void HotspotTest::obstacles()
{
    begin({u"network"_s}, false);
    QCOMPARE(m_hotspot->obstacle(), u"alone"_s);
    m_hotspot->setOn(true);
    QVERIFY(!m_hotspot->isOn());
    // The Wi-Fi itself cannot be shared by the same radio.
    m_system->tell({u"network"_s, u"save"_s, u"Orla-Casa"_s, u"WPA3"_s});
    m_system->tell({u"network"_s, u"join"_s, u"Orla-Casa"_s});
    Network network(QDBusConnection::sessionBus());
    QTRY_VERIFY(network.current().rate > 0);
    QCOMPARE(m_hotspot->obstacle(), u"alone"_s);
    m_system->tell({u"network"_s, u"plug"_s});
    QTRY_COMPARE(m_hotspot->obstacle(), QString());
    network.setEnabled(false);
    QTRY_COMPARE(m_hotspot->obstacle(), u"off"_s);
}

void HotspotTest::makesTheNetwork()
{
    begin();
    Network network(QDBusConnection::sessionBus());
    QTRY_COMPARE(network.networks()->rowCount(), 6);
    m_hotspot->setOn(true);
    QVERIFY(m_hotspot->isOn());
    QVERIFY(m_hotspot->isStarting());
    const QJsonObject settings = m_system->next(u"add"_s).at(3).toObject();
    const QJsonObject wireless = settings.value("802-11-wireless"_L1).toObject();
    const QJsonObject security = settings.value("802-11-wireless-security"_L1).toObject();
    const QJsonObject connection = settings.value("connection"_L1).toObject();
    QCOMPARE(wireless.value("mode"_L1).toString(), u"ap"_s);
    QCOMPARE(wireless.value("ssid"_L1).toString(), QSysInfo::machineHostName());
    QCOMPARE(security.value("key-mgmt"_L1).toString(), u"wpa-psk"_s);
    QCOMPARE(security.value("psk"_L1).toString().size(), 12);
    QCOMPARE(settings.value("ipv4"_L1).toObject().value("method"_L1).toString(), u"shared"_s);
    QVERIFY(!connection.value("autoconnect"_L1).toBool(true));
    QVERIFY(connection.value("permissions"_L1).toArray().first().toString().startsWith("user:"_L1));
    QTRY_VERIFY(!m_hotspot->isStarting());
    QVERIFY(m_hotspot->isOn());
    QCOMPARE(m_hotspot->name(), QSysInfo::machineHostName());
    // It is not one of the networks to enter.
    QTest::qWait(50);
    QCOMPARE(network.networks()->rowCount(), 6);
    QVERIFY(network.current().id.isEmpty());

    QSignalSpy password(m_hotspot.get(), &Hotspot::password);
    m_hotspot->askPassword();
    QTRY_COMPARE(password.count(), 1);
    QCOMPARE(password.first().first().toString(), security.value("psk"_L1).toString());
    m_hotspot->setOn(false);
    QTRY_VERIFY(!m_hotspot->isOn());
    QCOMPARE(m_failed->count(), 0);
}

void HotspotTest::keepsThePassword()
{
    begin();
    for (int round = 0; round < 2; ++round) {
        m_hotspot->setOn(true);
        QTRY_VERIFY(m_hotspot->isOn() && !m_hotspot->isStarting());
        // The second time it is the same one.
        QVERIFY(!m_system->next(round == 0 ? u"add"_s : u"activate"_s).isEmpty());
        m_hotspot->setOn(false);
        QTRY_VERIFY(!m_hotspot->isOn());
    }
}

void HotspotTest::refused()
{
    begin();
    m_system->tell({u"network"_s, u"refuse"_s});
    m_hotspot->setOn(true);
    QTRY_COMPARE(m_failed->count(), 1);
    QCOMPARE(m_failed->first().first().toString(), u"permission"_s);
    QVERIFY(!m_hotspot->isOn());
}

// As when the program that gives the addresses is not installed: the service only knows it after it accepted.
void HotspotTest::endsBeforeItWorks()
{
    begin();
    m_system->tell({u"network"_s, u"fail"_s, u"17"_s});
    m_hotspot->setOn(true);
    QTRY_COMPARE(m_failed->count(), 1);
    QCOMPARE(m_failed->first().first().toString(), u"other"_s);
    QVERIFY(!m_hotspot->isOn());
}

void HotspotTest::changesHisMind()
{
    begin();
    m_hotspot->setOn(true);
    m_hotspot->setOn(false);
    QVERIFY(!m_hotspot->isOn());
    QTest::qWait(150);
    QVERIFY(!m_hotspot->isOn());
    // Also after the service began.
    m_hotspot->setOn(true);
    QVERIFY(!m_system->next(u"add"_s).isEmpty());
    m_hotspot->setOn(false);
    QVERIFY(!m_hotspot->isOn());
    QVERIFY(!m_system->next(u"deactivate"_s).isEmpty());
    QVERIFY(!m_hotspot->isOn());
    // And back, before the service ended it.
    m_hotspot->setOn(true);
    QVERIFY(m_hotspot->isOn());
    QVERIFY(!m_system->next(u"activate"_s).isEmpty());
    QTRY_VERIFY(!m_hotspot->isStarting());
    QVERIFY(m_hotspot->isOn());
    QCOMPARE(m_failed->count(), 0);
}

void HotspotTest::passwords()
{
    QSet<QString> all;
    for (int i = 0; i < 200; ++i) {
        const QString one = Hotspot::newPassword();
        QCOMPARE(one.size(), 12);
        QVERIFY(!one.contains(u'l') && !one.contains(u'o') && !one.contains(u'0') && !one.contains(u'1'));
        all.insert(one);
    }
    QCOMPARE(all.size(), 200);
}

QTEST_GUILESS_MAIN(HotspotTest)

#include "tst_hotspot.moc"
