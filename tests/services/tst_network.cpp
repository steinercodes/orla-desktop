#include "fake_system.h"
#include "network.h"
#include "network_secrets.h"

#include <QtTest>

#include <memory>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
const QString password = u"senha-inventada"_s;

QString id(const QString &name)
{
    return QString::fromLatin1(name.toUtf8().toHex());
}
} // namespace

class NetworkTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void cleanup();

    void descriptions();
    void withoutService();
    void readsTheNetworks();
    void followsOtherPrograms();
    void joinsASavedOne();
    void joinsAnOpenOne();
    void asksForThePassword();
    void refusedPassword();
    void anotherProgramMeanwhile();
    void choosesAnother();
    void joinsAHiddenOne();
    void leavesAndForgets();
    void options();
    void turnsOffAndOn();
    void failures();
    void permission();
    void serviceComesBack();
    void cable();
    void cableWhileJoining();
    void onlyNetworkManagerMayAsk();
    void keptByAnotherProgram();

private:
    void begin(const QStringList &services = {u"network"_s});
    [[nodiscard]] QStringList names() const;

    std::unique_ptr<FakeSystem> m_system;
    std::unique_ptr<Network> m_network;
    std::unique_ptr<NetworkSecrets> m_secrets;
    std::unique_ptr<QSignalSpy> m_joined;
    std::unique_ptr<QSignalSpy> m_failed;
};

void NetworkTest::init() {}

void NetworkTest::cleanup()
{
    m_joined.reset();
    m_failed.reset();
    m_network.reset();
    m_secrets.reset();
    m_system.reset();
}

void NetworkTest::begin(const QStringList &services)
{
    m_system = std::make_unique<FakeSystem>(services);
    m_network = std::make_unique<Network>(QDBusConnection::sessionBus());
    m_secrets = std::make_unique<NetworkSecrets>(QDBusConnection::sessionBus());
    m_joined = std::make_unique<QSignalSpy>(m_network.get(), &Network::joined);
    m_failed = std::make_unique<QSignalSpy>(m_network.get(), &Network::failed);
    QTRY_VERIFY(m_network->isAvailable());
    QCOMPARE(m_system->next(u"agent"_s).last().toString(), u"org.orla.Shell"_s);
}

QStringList NetworkTest::names() const
{
    QStringList all;
    for (const WifiNetwork &one : m_network->networks()->items()) {
        all.append(one.name);
    }
    return all;
}

void NetworkTest::descriptions()
{
    const auto security = [](std::uint32_t flags, std::uint32_t wpa, std::uint32_t rsn) {
        WifiNetwork network;
        const WifiSecurity numbers{.flags = flags, .wpa = wpa, .rsn = rsn};
        describeSecurity(numbers, network);
        return QStringList{network.access, network.security, keyManagement(numbers)};
    };
    QCOMPARE(security(0, 0, 0), (QStringList{u"open"_s, {}, {}}));
    QCOMPARE(security(1, 0, 0), (QStringList{u"other"_s, u"WEP"_s, {}}));
    QCOMPARE(security(1, 0x188, 0), (QStringList{u"password"_s, u"WPA"_s, u"wpa-psk"_s}));
    QCOMPARE(security(1, 0, 0x188), (QStringList{u"password"_s, u"WPA2"_s, u"wpa-psk"_s}));
    QCOMPARE(security(1, 0, 0x588), (QStringList{u"password"_s, u"WPA2/WPA3"_s, u"wpa-psk"_s}));
    QCOMPARE(security(1, 0, 0x488), (QStringList{u"password"_s, u"WPA3"_s, u"sae"_s}));
    QCOMPARE(security(1, 0, 0x288), (QStringList{u"other"_s, u"802.1X"_s, {}}));
    QCOMPARE(security(1, 0, 0x888), (QStringList{u"open"_s, {}, u"owe"_s}));

    const auto frequency = [](std::uint32_t megahertz) {
        WifiNetwork network;
        describeFrequency(megahertz, network);
        return std::pair(network.band, network.channel);
    };
    QCOMPARE(frequency(2412), std::pair(u"2.4"_s, 1));
    QCOMPARE(frequency(2484), std::pair(u"2.4"_s, 14));
    QCOMPARE(frequency(5220), std::pair(u"5"_s, 44));
    QCOMPARE(frequency(5955), std::pair(u"6"_s, 1));
    QCOMPARE(frequency(0), std::pair(QString(), 0));

    QCOMPARE((QList{signalLevel(0), signalLevel(30), signalLevel(31), signalLevel(56), signalLevel(81)}),
             (QList{1, 1, 2, 3, 4}));
    QCOMPARE(networkName("Caf\xc3\xa9"), u"Café"_s);
    QCOMPARE(networkName("Caf\xe9"), u"Café"_s);
    QCOMPARE(networkName(" a\n\tb "), u"a b"_s);
}

void NetworkTest::withoutService()
{
    Network network(QDBusConnection::sessionBus());
    QTest::qWait(100);
    QVERIFY(!network.isAvailable() && !network.hasWifi() && !network.isEnabled() && !network.isBlocked());
    QVERIFY(network.current().id.isEmpty() && network.cable().isEmpty());
    // And nothing happens.
    network.join(id(u"Orla-Casa"_s));
    network.joinHidden(u"Farol"_s);
    network.scan();
    network.leave();
    network.forget(id(u"Orla-Casa"_s));
    network.setAutomatic(id(u"Orla-Casa"_s), false);
    QVERIFY(!network.isScanning());
}

void NetworkTest::readsTheNetworks()
{
    begin();
    QTRY_COMPARE(names(), (QStringList{u"Farol 5G"_s, u"Orla-Casa"_s, u"Café do Porto"_s, u"Orla-Casa 2.4"_s,
                                       u"Convidados"_s, u"Vizinho do 302"_s}));
    const WifiNetwork home = m_network->network(id(u"Orla-Casa"_s));
    QCOMPARE(home.security, u"WPA3"_s);
    QCOMPARE(home.band, u"5"_s);
    QCOMPARE(home.channel, 44);
    QCOMPARE(home.level, 4);
    QVERIFY(!home.saved && !home.current);
    QCOMPARE(m_network->network(id(u"Café do Porto"_s)).access, u"open"_s);
    QVERIFY(m_network->network(u"nothing"_s).id.isEmpty());
    // Many access points of one network are one line, with the strongest of them.
    m_system->tell({u"network"_s, u"network"_s, uR"(["Convidados", 95, "WPA2", 5180, 300])"_s});
    QTRY_COMPARE(m_network->network(id(u"Convidados"_s)).level, 4);
    QCOMPARE(m_network->network(id(u"Convidados"_s)).band, u"5"_s);
    QCOMPARE(names().count(u"Convidados"_s), 1);
    // One without a name, and one of a company, that Orla cannot join.
    m_system->tell({u"network"_s, u"network"_s, uR"(["", 95, "WPA2", 5180, 300])"_s});
    m_system->tell({u"network"_s, u"network"_s, uR"(["Empresa", 95, "802.1X", 5180, 300])"_s});
    QTRY_VERIFY(names().contains(u"Empresa"_s));
    QVERIFY(!names().contains(QString()));
    m_network->join(id(u"Empresa"_s));
    QTest::qWait(100);
    QVERIFY(m_network->current().id.isEmpty());
}

void NetworkTest::followsOtherPrograms()
{
    begin();
    m_system->tell({u"network"_s, u"save"_s, u"Orla-Casa"_s, u"WPA3"_s});
    QTRY_VERIFY(m_network->network(id(u"Orla-Casa"_s)).saved);
    QCOMPARE(names().first(), u"Orla-Casa"_s);
    m_system->tell({u"network"_s, u"pace"_s, u"60"_s});
    m_system->tell({u"network"_s, u"join"_s, u"Orla-Casa"_s});
    QTRY_COMPARE(m_network->current().step, u"connecting"_s);
    QTRY_COMPARE(m_network->current().step, u"address"_s);
    QTRY_VERIFY(m_network->current().current && m_network->current().step.isEmpty());
    const WifiNetwork home = m_network->current();
    QCOMPARE(home.address, u"192.168.4.27"_s);
    QCOMPARE(home.gateway, u"192.168.4.1"_s);
    QCOMPARE(home.rate, 866);
    QCOMPARE(home.hardwareAddress, u"D2:11:22:33:44:55"_s);
    QVERIFY(home.privateAddress);
    m_system->tell({u"network"_s, u"strength"_s, u"Orla-Casa"_s, u"40"_s});
    QTRY_COMPARE(m_network->current().level, 2);
    m_system->tell({u"network"_s, u"leave"_s});
    QTRY_VERIFY(m_network->current().id.isEmpty());
    // Only what this object was asked for is told to the person.
    QCOMPARE(m_joined->count() + m_failed->count(), 0);
    m_system->tell({u"network"_s, u"gone"_s, u"Orla-Casa"_s});
    QTRY_COMPARE(m_network->network(id(u"Orla-Casa"_s)).level, 0);
    QVERIFY(m_network->network(id(u"Orla-Casa"_s)).saved);
}

void NetworkTest::joinsASavedOne()
{
    begin();
    m_system->tell({u"network"_s, u"save"_s, u"Farol 5G"_s, u"WPA2"_s});
    QTRY_VERIFY(m_network->network(id(u"Farol 5G"_s)).saved);
    m_network->join(id(u"Farol 5G"_s));
    QCOMPARE(m_system->next(u"activate"_s).last().toString(), u"Farol 5G"_s);
    QTRY_COMPARE(m_joined->count(), 1);
    QCOMPARE(m_joined->first().first().toString(), u"Farol 5G"_s);
    QTRY_COMPARE(m_network->current().name, u"Farol 5G"_s);
    // It is there already.
    m_network->join(id(u"Farol 5G"_s));
    QCOMPARE(m_system->read(200), QJsonArray());
}

void NetworkTest::joinsAnOpenOne()
{
    begin();
    QTRY_VERIFY(!names().isEmpty());
    m_network->join(id(u"Café do Porto"_s));
    const QJsonArray added = m_system->next(u"add"_s);
    QCOMPARE(added.at(2).toString(), u"Café do Porto"_s);
    const QJsonObject settings = added.at(3).toObject();
    QVERIFY(!settings.contains("802-11-wireless-security"_L1));
    QCOMPARE(settings["802-11-wireless"_L1]["assigned-mac-address"_L1].toString(), u"stable-ssid"_s);
    // Only for this person, so that no password of the administrator is needed.
    QVERIFY(settings["connection"_L1]["permissions"_L1][0].toString().startsWith("user:"_L1));
    QTRY_COMPARE(m_joined->count(), 1);
    QVERIFY(m_secrets->network().isEmpty());
    QTRY_VERIFY(m_network->current().saved);
}

void NetworkTest::asksForThePassword()
{
    begin();
    QTRY_VERIFY(!names().isEmpty());
    m_network->join(id(u"Farol 5G"_s));
    QTRY_COMPARE(m_secrets->network(), u"Farol 5G"_s);
    QVERIFY(!m_secrets->isWrong());
    QCOMPARE(m_secrets->shortest(), 8);
    QTRY_COMPARE(m_network->current().step, u"checking"_s);
    // It never was in what Orla sent.
    QVERIFY(!QJsonDocument(m_system->next(u"add"_s)).toJson().contains("psk\":"));
    m_secrets->answer(u"another one"_s);
    QCOMPARE(m_system->next(u"secret"_s).last(), QJsonValue(false));
    QTRY_VERIFY(m_secrets->isWrong());
    QCOMPARE(m_secrets->network(), u"Farol 5G"_s);
    m_secrets->answer(password);
    QCOMPARE(m_system->next(u"secret"_s).last(), QJsonValue(true));
    QTRY_COMPARE(m_joined->count(), 1);
    QVERIFY(m_secrets->network().isEmpty());
    QCOMPARE(m_failed->count(), 0);
    // Without a question there is nothing to answer.
    m_secrets->answer(password);
    m_secrets->refuse();
    // The next time nobody asks.
    m_network->leave();
    QTRY_VERIFY(m_network->current().id.isEmpty());
    m_network->join(id(u"Farol 5G"_s));
    QTRY_COMPARE(m_joined->count(), 2);
}

void NetworkTest::refusedPassword()
{
    begin();
    QTRY_VERIFY(!names().isEmpty());
    m_network->join(id(u"Orla-Casa"_s));
    QTRY_COMPARE(m_secrets->network(), u"Orla-Casa"_s);
    QCOMPARE(m_secrets->shortest(), 1);
    m_secrets->refuse();
    // Nothing stays, and the person knows why.
    QCOMPARE(m_system->next(u"delete"_s).last().toString(), u"Orla-Casa"_s);
    QTRY_VERIFY(m_network->current().id.isEmpty() && !m_network->network(id(u"Orla-Casa"_s)).saved);
    QCOMPARE(m_failed->count(), 0);
    // The same when the person gives up on the network, and not on the password.
    m_network->join(id(u"Orla-Casa"_s));
    QTRY_COMPARE(m_secrets->network(), u"Orla-Casa"_s);
    m_network->leave();
    QCOMPARE(m_system->next(u"delete"_s).last().toString(), u"Orla-Casa"_s);
    QTRY_VERIFY(m_network->current().id.isEmpty() && !m_network->network(id(u"Orla-Casa"_s)).saved);
    // One that was there before stays there.
    m_system->tell({u"network"_s, u"save"_s, u"Convidados"_s, u"WPA2"_s});
    m_system->tell({u"network"_s, u"agent-owned"_s, u"Convidados"_s});
    QTRY_VERIFY(m_network->network(id(u"Convidados"_s)).saved);
    m_network->join(id(u"Convidados"_s));
    QTRY_COMPARE(m_secrets->network(), u"Convidados"_s);
    m_secrets->refuse();
    QTRY_VERIFY(m_network->current().id.isEmpty());
    QVERIFY(m_network->network(id(u"Convidados"_s)).saved);
}

// What is told to the person is only what they asked for here.
void NetworkTest::anotherProgramMeanwhile()
{
    begin();
    m_system->tell({u"network"_s, u"save"_s, u"Orla-Casa"_s, u"WPA3"_s});
    QTRY_VERIFY(m_network->network(id(u"Orla-Casa"_s)).saved);
    m_network->join(id(u"Farol 5G"_s));
    QTRY_COMPARE(m_secrets->network(), u"Farol 5G"_s);
    m_system->tell({u"network"_s, u"leave"_s});
    QCOMPARE(m_system->next(u"delete"_s).last().toString(), u"Farol 5G"_s);
    QTRY_VERIFY(m_secrets->network().isEmpty() && !m_network->network(id(u"Farol 5G"_s)).saved);
    m_network->join(id(u"Farol 5G"_s));
    QTRY_COMPARE(m_secrets->network(), u"Farol 5G"_s);
    m_system->tell({u"network"_s, u"join"_s, u"Orla-Casa"_s});
    QTRY_COMPARE(m_network->current().name, u"Orla-Casa"_s);
    QTRY_VERIFY(m_network->current().step.isEmpty());
    QTRY_VERIFY(!m_network->network(id(u"Farol 5G"_s)).saved);
    QCOMPARE(m_joined->count() + m_failed->count(), 0);
    // From one network to the other, the end of the first one is not the end of the attempt.
    m_network->join(id(u"Farol 5G"_s));
    QTRY_COMPARE(m_secrets->network(), u"Farol 5G"_s);
    m_secrets->answer(password);
    QTRY_COMPARE(m_joined->count(), 1);
    m_network->join(id(u"Orla-Casa"_s));
    QTRY_COMPARE(m_joined->count(), 2);
    QCOMPARE(m_joined->last().first().toString(), u"Orla-Casa"_s);
}

// A new network that never worked does not stay when the person chooses another one instead of waiting for it.
void NetworkTest::choosesAnother()
{
    begin();
    const auto isSaved = [this](const QString &name) { return m_network->network(id(name)).saved; };
    m_network->join(id(u"Farol 5G"_s));
    QTRY_COMPARE(m_secrets->network(), u"Farol 5G"_s);
    m_network->join(id(u"Café do Porto"_s));
    QTRY_COMPARE(m_joined->count(), 1);
    QCOMPARE(m_joined->first().first().toString(), u"Café do Porto"_s);
    QTRY_VERIFY(!isSaved(u"Farol 5G"_s));
    QVERIFY(isSaved(u"Café do Porto"_s) && m_secrets->network().isEmpty());
    // Before the service answered about the first one.
    m_network->leave();
    QTRY_VERIFY(m_network->current().id.isEmpty());
    m_network->join(id(u"Farol 5G"_s));
    m_network->join(id(u"Café do Porto"_s));
    QTRY_COMPARE(m_joined->count(), 2);
    QTRY_VERIFY(!isSaved(u"Farol 5G"_s));
    QVERIFY(isSaved(u"Café do Porto"_s));
    QCOMPARE(m_failed->count(), 0);
}

void NetworkTest::joinsAHiddenOne()
{
    begin();
    m_system->tell({u"network"_s, u"hide"_s, u"Cabine"_s, u"WPA2"_s});
    QTRY_VERIFY(!names().isEmpty());
    m_network->joinHidden(u" Cabine "_s);
    QVERIFY(m_network->isScanning());
    QCOMPARE(m_system->next(u"scan"_s).last().toString(), u"Cabine"_s);
    QTRY_COMPARE(m_secrets->network(), u"Cabine"_s);
    m_secrets->answer(password);
    QCOMPARE(m_system->next(u"add"_s)[3]["802-11-wireless"_L1]["hidden"_L1], QJsonValue(true));
    QTRY_COMPARE(m_joined->count(), 1);
    QTRY_VERIFY(m_network->current().hidden);
    m_network->joinHidden(u"Nowhere"_s);
    QTRY_COMPARE(m_failed->count(), 1);
    QCOMPARE(m_failed->first(), (QVariantList{u"Nowhere"_s, u"away"_s}));
    QVERIFY(!m_network->isScanning());
}

void NetworkTest::leavesAndForgets()
{
    begin();
    m_system->tell({u"network"_s, u"save"_s, u"Orla-Casa"_s, u"WPA3"_s});
    m_system->tell({u"network"_s, u"join"_s, u"Orla-Casa"_s});
    QTRY_COMPARE(m_network->current().address, u"192.168.4.27"_s);
    m_network->leave();
    QCOMPARE(m_system->next(u"deactivate"_s).last().toString(), u"Orla-Casa"_s);
    QTRY_VERIFY(m_network->current().id.isEmpty());
    QVERIFY(m_network->network(id(u"Orla-Casa"_s)).saved);
    m_network->forget(id(u"Orla-Casa"_s));
    QCOMPARE(m_system->next(u"delete"_s).last().toString(), u"Orla-Casa"_s);
    QTRY_VERIFY(!m_network->network(id(u"Orla-Casa"_s)).saved);
}

void NetworkTest::options()
{
    begin();
    const QString home = id(u"Orla-Casa"_s);
    m_system->tell({u"network"_s, u"save"_s, u"Orla-Casa"_s, u"WPA3"_s});
    QTRY_VERIFY(m_network->network(home).saved);
    QVERIFY(m_network->network(home).automatic && !m_network->network(home).limited);
    m_network->setAutomatic(home, false);
    QTRY_VERIFY(!m_network->network(home).automatic);
    m_network->setLimited(home, true);
    QTRY_VERIFY(m_network->network(home).limited);
    m_network->setLimited(home, false);
    QTRY_VERIFY(!m_network->network(home).limited);
    QVERIFY(!m_network->network(home).privateAddress);
    m_network->setPrivateAddress(home, true);
    QTRY_VERIFY(m_network->network(home).privateAddress);
    m_network->setPrivateAddress(home, false);
    QTRY_VERIFY(!m_network->network(home).privateAddress);
    for (const QString &server : {u"fast"_s, u"family"_s, QString()}) {
        m_network->setNameServer(home, server);
        QTRY_COMPARE(m_network->network(home).nameServer, server);
    }
    // The service refuses servers for something that this network does not use.
    m_system->tell({u"network"_s, u"method"_s, u"Orla-Casa"_s, u"ipv6"_s, u"disabled"_s});
    m_network->setNameServer(home, u"family"_s);
    QTRY_COMPARE(m_network->network(home).nameServer, u"family"_s);
    m_network->setNameServer(home, QString());
    QTRY_COMPARE(m_network->network(home).nameServer, QString());
    // Everything that was there before is still there, and the password too.
    m_network->join(home);
    QTRY_COMPARE(m_joined->count(), 1);
    // Now it counts at once.
    // Except for the address, which stays until the next connection. What the person chose is what is seen.
    QVERIFY(!m_network->network(home).privateAddress);
    QVERIFY(m_network->network(home).addressWaits);
    m_network->setPrivateAddress(home, true);
    QTRY_VERIFY(m_network->network(home).privateAddress);
    QVERIFY(!m_network->network(home).addressWaits);
    (void)m_system->next(u"reapply"_s);
    m_network->setNameServer(home, u"fast"_s);
    QCOMPARE(m_system->next(u"reapply"_s).last().toString(), u"wlan0"_s);
}

void NetworkTest::turnsOffAndOn()
{
    begin();
    QTRY_VERIFY(m_network->isEnabled() && !names().isEmpty());
    m_network->setEnabled(false);
    QCOMPARE(m_system->next(u"wifi"_s).last(), QJsonValue(false));
    QTRY_VERIFY(!m_network->isEnabled() && names().isEmpty());
    m_network->setEnabled(true);
    QTRY_VERIFY(m_network->isEnabled() && !names().isEmpty());
}

void NetworkTest::failures()
{
    begin();
    m_system->tell({u"network"_s, u"save"_s, u"Orla-Casa"_s, u"WPA3"_s});
    QTRY_VERIFY(m_network->network(id(u"Orla-Casa"_s)).saved);
    for (const auto &[number, reason] :
         {std::pair(53, u"away"_s), std::pair(17, u"address"_s), std::pair(11, u"other"_s)}) {
        m_system->tell({u"network"_s, u"fail"_s, QString::number(number)});
        m_failed->clear();
        m_network->join(id(u"Orla-Casa"_s));
        QTRY_COMPARE(m_failed->count(), 1);
        QCOMPARE(m_failed->first(), (QVariantList{u"Orla-Casa"_s, reason}));
        QTRY_VERIFY(m_network->current().id.isEmpty());
    }
    QVERIFY(m_network->network(id(u"Orla-Casa"_s)).saved);
    // A new one that did not work is not saved.
    m_network->join(id(u"Café do Porto"_s));
    QTRY_COMPARE(m_failed->count(), 2);
    QTRY_VERIFY(!m_network->network(id(u"Café do Porto"_s)).saved);
}

void NetworkTest::permission()
{
    begin();
    m_system->tell({u"network"_s, u"save"_s, u"Orla-Casa"_s, u"WPA3"_s});
    QTRY_VERIFY(m_network->network(id(u"Orla-Casa"_s)).saved);
    m_system->tell({u"network"_s, u"refuse"_s});
    const QVariantList refused{u"Orla-Casa"_s, u"permission"_s};
    m_network->join(id(u"Orla-Casa"_s));
    QTRY_COMPARE(m_failed->count(), 1);
    QCOMPARE(m_failed->takeFirst(), refused);
    m_network->forget(id(u"Orla-Casa"_s));
    QTRY_COMPARE(m_failed->count(), 1);
    QCOMPARE(m_failed->takeFirst(), refused);
    m_network->setAutomatic(id(u"Orla-Casa"_s), false);
    QTRY_COMPARE(m_failed->count(), 1);
    QCOMPARE(m_failed->takeFirst(), refused);
    QVERIFY(m_network->network(id(u"Orla-Casa"_s)).automatic);
}

void NetworkTest::serviceComesBack()
{
    begin();
    QTRY_VERIFY(!names().isEmpty());
    m_network->join(id(u"Farol 5G"_s));
    QTRY_COMPARE(m_secrets->network(), u"Farol 5G"_s);
    m_system->tell({u"network"_s, u"stop"_s});
    QTRY_VERIFY(!m_network->isAvailable() && names().isEmpty());
    QTRY_VERIFY(m_secrets->network().isEmpty());
    m_system->tell({u"network"_s, u"start"_s});
    QTRY_VERIFY(m_network->isAvailable() && !names().isEmpty());
    QCOMPARE(m_system->next(u"agent"_s).last().toString(), u"org.orla.Shell"_s);
    m_network->join(id(u"Farol 5G"_s));
    QTRY_COMPARE(m_secrets->network(), u"Farol 5G"_s);
    m_secrets->answer(password);
    QTRY_COMPARE(m_joined->count(), 1);
}

void NetworkTest::cable()
{
    begin({u"cable"_s});
    QVERIFY(!m_network->hasWifi() && m_network->hasCable());
    QCOMPARE(m_network->cable(), u"unplugged"_s);
    m_system->tell({u"network"_s, u"plug"_s});
    QTRY_COMPARE(m_network->cable(), u"connected"_s);
    QCOMPARE(m_network->cableRate(), 1000);
    QCOMPARE(m_network->cableAddress(), u"192.168.4.27"_s);
    m_system->tell({u"network"_s, u"unplug"_s});
    QTRY_COMPARE(m_network->cable(), u"unplugged"_s);
}

// What happens to another device says nothing about the network that the person waits for.
void NetworkTest::cableWhileJoining()
{
    begin({u"network"_s, u"cable"_s});
    QTRY_VERIFY(!names().isEmpty());
    m_network->join(id(u"Farol 5G"_s));
    QTRY_COMPARE(m_secrets->network(), u"Farol 5G"_s);
    m_system->tell({u"network"_s, u"plug"_s});
    QTRY_COMPARE(m_network->cable(), u"connected"_s);
    m_system->tell({u"network"_s, u"unplug"_s});
    QTRY_COMPARE(m_network->cable(), u"unplugged"_s);
    QCOMPARE(m_secrets->network(), u"Farol 5G"_s);
    m_secrets->answer(password);
    QTRY_COMPARE(m_joined->count(), 1);
    QCOMPARE(m_failed->count(), 0);
}

void NetworkTest::onlyNetworkManagerMayAsk()
{
    begin();
    // Another program with the same question.
    auto other = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"other"_s);
    QDBusMessage message = QDBusMessage::createMethodCall(
        QDBusConnection::sessionBus().baseService(), u"/org/freedesktop/NetworkManager/SecretAgent"_s,
        u"org.freedesktop.NetworkManager.SecretAgent"_s, u"GetSecrets"_s);
    const InterfaceMap connection{{u"802-11-wireless"_s, {{u"ssid"_s, QByteArray("Orla-Casa")}}},
                                  {u"802-11-wireless-security"_s, {{u"key-mgmt"_s, u"wpa-psk"_s}}}};
    message << QVariant::fromValue(connection) << QVariant::fromValue(QDBusObjectPath(u"/any"_s))
            << u"802-11-wireless-security"_s << QStringList() << uint(1);
    QDBusPendingCall answer = other.asyncCall(message);
    QTRY_VERIFY(answer.isFinished());
    QVERIFY(answer.isError());
    QCOMPARE(answer.error().type(), QDBusError::AccessDenied);
    QVERIFY(m_secrets->network().isEmpty());
    QDBusConnection::disconnectFromBus(u"other"_s);
}

void NetworkTest::keptByAnotherProgram()
{
    begin();
    const QString home = id(u"Orla-Casa"_s);
    m_system->tell({u"network"_s, u"save"_s, u"Orla-Casa"_s, u"WPA3"_s});
    m_system->tell({u"network"_s, u"agent-owned"_s, u"Orla-Casa"_s});
    QTRY_VERIFY(m_network->network(home).saved);
    m_network->join(home);
    QTRY_COMPARE(m_secrets->network(), u"Orla-Casa"_s);
    m_secrets->answer(password);
    // From now on NetworkManager has it, so the person writes it only once.
    const QJsonValue security = m_system->next(u"update"_s)[3]["802-11-wireless-security"_L1];
    QCOMPARE(security["psk-flags"_L1], QJsonValue(0));
    QTRY_COMPARE(m_joined->count(), 1);
    m_network->leave();
    QTRY_VERIFY(m_network->current().id.isEmpty());
    m_network->join(home);
    QTRY_COMPARE(m_joined->count(), 2);
}

QTEST_GUILESS_MAIN(NetworkTest)

#include "tst_network.moc"
