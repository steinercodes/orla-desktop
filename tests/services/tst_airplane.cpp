#include "airplane_mode.h"
#include "fake_system.h"

#include <QtTest>

#include <memory>

using namespace Orla;
using namespace Qt::StringLiterals;

class AirplaneTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void cleanup();
    void turnsBothOffAndOn();
    void remembersWhatWasOff();
    void endsWithOneOfThem();
    void endsFromAnotherProgram();
    void nextSession();
    void lateBluetooth();
    void refused();
    void withoutServices();

private:
    void begin();
    [[nodiscard]] bool bothAre(bool on) const
    {
        return m_network->isEnabled() == on && m_bluetooth->isEnabled() == on;
    }

    KSharedConfig::Ptr m_config;
    std::unique_ptr<FakeSystem> m_system;
    std::unique_ptr<Network> m_network;
    std::unique_ptr<Bluetooth> m_bluetooth;
    std::unique_ptr<AirplaneMode> m_mode;
};

void AirplaneTest::init()
{
    m_config = KSharedConfig::openConfig(QString(), KConfig::SimpleConfig);
}

void AirplaneTest::cleanup()
{
    m_mode.reset();
    m_bluetooth.reset();
    m_network.reset();
    m_system.reset();
}

void AirplaneTest::begin()
{
    m_system = std::make_unique<FakeSystem>(QStringList{u"network"_s, u"bluetooth"_s});
    m_network = std::make_unique<Network>(QDBusConnection::sessionBus());
    m_bluetooth = std::make_unique<Bluetooth>(QDBusConnection::sessionBus());
    m_mode = std::make_unique<AirplaneMode>(m_network.get(), m_bluetooth.get(), m_config);
    QTRY_VERIFY(m_network->isAvailable() && m_bluetooth->isAvailable());
}

void AirplaneTest::turnsBothOffAndOn()
{
    begin();
    QVERIFY(!m_mode->isOn());
    QVERIFY(bothAre(true));
    m_mode->setOn(true);
    QVERIFY(m_mode->isOn());
    QTRY_VERIFY(bothAre(false));
    m_mode->setOn(false);
    QVERIFY(!m_mode->isOn());
    QTRY_VERIFY(bothAre(true));
}

void AirplaneTest::remembersWhatWasOff()
{
    begin();
    m_bluetooth->setEnabled(false);
    QTRY_VERIFY(!m_bluetooth->isEnabled());
    m_mode->setOn(true);
    QTRY_VERIFY(bothAre(false));
    m_mode->setOn(false);
    QTRY_VERIFY(m_network->isEnabled());
    QTest::qWait(50);
    QVERIFY(!m_bluetooth->isEnabled());
}

void AirplaneTest::endsWithOneOfThem()
{
    begin();
    m_mode->setOn(true);
    QTRY_VERIFY(bothAre(false));
    QTRY_VERIFY(m_mode->isOn());
    m_network->setEnabled(true);
    QTRY_VERIFY(!m_mode->isOn());
    // As in the prototype, the other one also comes back.
    QTRY_VERIFY(bothAre(true));
}

void AirplaneTest::endsFromAnotherProgram()
{
    begin();
    m_mode->setOn(true);
    QTRY_VERIFY(bothAre(false));
    Network other(QDBusConnection::sessionBus());
    QTRY_VERIFY(other.isAvailable());
    QTest::qWait(20);
    other.setEnabled(true);
    QTRY_VERIFY(!m_mode->isOn());
}

void AirplaneTest::nextSession()
{
    begin();
    m_mode->setOn(true);
    QTRY_VERIFY(bothAre(false));
    m_mode = std::make_unique<AirplaneMode>(m_network.get(), m_bluetooth.get(), m_config);
    QVERIFY(m_mode->isOn());
    m_mode->setOn(false);
    QTRY_VERIFY(bothAre(true));

    // Another desktop turned one on in between: it ends, and nothing else changes.
    m_bluetooth->setEnabled(false);
    QTRY_VERIFY(!m_bluetooth->isEnabled());
    m_mode.reset();
    KConfigGroup group = m_config->group(u"Radios"_s);
    group.writeEntry("Airplane", "true");
    group.writeEntry("Bluetooth", "true");
    m_mode = std::make_unique<AirplaneMode>(m_network.get(), m_bluetooth.get(), m_config);
    QVERIFY(m_mode->isOn());
    QTRY_VERIFY_WITH_TIMEOUT(!m_mode->isOn(), 7000);
    QTest::qWait(50);
    QVERIFY(m_network->isEnabled() && !m_bluetooth->isEnabled());
}

// The Bluetooth of many computers is only there after the session began, and may be on. Nobody chose that.
void AirplaneTest::lateBluetooth()
{
    begin();
    m_mode->setOn(true);
    QTRY_VERIFY(bothAre(false));
    m_mode.reset();
    m_system->tell({u"bluetooth"_s, u"stop"_s});
    QTRY_VERIFY(!m_bluetooth->isAvailable());
    m_mode = std::make_unique<AirplaneMode>(m_network.get(), m_bluetooth.get(), m_config);
    QTest::qWait(5500);
    QVERIFY(m_mode->isOn());
    m_system->tell({u"bluetooth"_s, u"start"_s});
    QTRY_VERIFY(m_bluetooth->isEnabled());
    QVERIFY(m_mode->isOn());
    QTRY_VERIFY_WITH_TIMEOUT(!m_mode->isOn(), 7000);
    QTest::qWait(50);
    QVERIFY(!m_network->isEnabled());
}

void AirplaneTest::refused()
{
    begin();
    m_system->tell({u"network"_s, u"refuse"_s});
    m_mode->setOn(true);
    QTRY_VERIFY(!m_bluetooth->isEnabled());
    QTRY_VERIFY_WITH_TIMEOUT(!m_mode->isOn(), 7000);
    QVERIFY(m_network->isEnabled());
}

void AirplaneTest::withoutServices()
{
    m_network = std::make_unique<Network>(QDBusConnection::sessionBus());
    m_bluetooth = std::make_unique<Bluetooth>(QDBusConnection::sessionBus());
    m_mode = std::make_unique<AirplaneMode>(m_network.get(), m_bluetooth.get(), m_config);
    m_mode->setOn(true);
    QVERIFY(m_mode->isOn());
    m_mode->setOn(false);
    QVERIFY(!m_mode->isOn());
}

int main(int argc, char **argv)
{
    const QTemporaryDir directory;
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(directory.path()));
    const QCoreApplication application(argc, argv);
    AirplaneTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_airplane.moc"
