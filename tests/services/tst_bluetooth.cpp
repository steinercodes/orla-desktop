#include "bluetooth.h"
#include "fake_system.h"
#include "pairing_questions.h"
#include "radio_block.h"

#include <QTemporaryFile>
#include <QtTest>

#include <memory>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
constexpr auto headphones = "/org/bluez/hci0/dev_00_00_00_00_00_01"_L1;
constexpr auto mouse = "/org/bluez/hci0/dev_00_00_00_00_00_03"_L1;
constexpr auto keyboard = "/org/bluez/hci0/dev_00_00_00_00_00_04"_L1;
constexpr auto phone = "/org/bluez/hci0/dev_00_00_00_00_00_05"_L1;
constexpr auto pad = "/org/bluez/hci0/dev_00_00_00_00_00_06"_L1;
constexpr auto old = "/org/bluez/hci0/dev_00_00_00_00_00_07"_L1;
constexpr auto reader = "/org/bluez/hci0/dev_00_00_00_00_00_08"_L1;
} // namespace

class BluetoothTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void cleanup();

    void withoutService();
    void readsTheDevices();
    void followsOtherPrograms();
    void searches();
    void searchThatEnds();
    void connectsAndDisconnects();
    void pairs_data();
    void pairs();
    void codeThatIsShown();
    void codeThatIsWritten();
    void refuses();
    void givesUp();
    void otherSideGivesUp();
    void failures_data();
    void failures();
    void renamesAndForgets();
    void turnsOffAndOn();
    void blocked();
    void unblocks();
    void serviceComesBack();
    void onlyBlueZMayAsk();

private:
    void begin(const QString &paired = u"[]"_s);
    void searchFor(const QString &id);
    [[nodiscard]] QStringList names() const;

    std::unique_ptr<FakeSystem> m_system;
    std::unique_ptr<Bluetooth> m_bluetooth;
    std::unique_ptr<PairingQuestions> m_questions;
    std::unique_ptr<QSignalSpy> m_joined;
    std::unique_ptr<QSignalSpy> m_failed;
    bool m_canUnblock = true;
};

void BluetoothTest::init()
{
    const QDBusConnection bus = QDBusConnection::sessionBus();
    m_canUnblock = true;
    m_bluetooth = std::make_unique<Bluetooth>(bus, nullptr, [this] {
        if (m_canUnblock) {
            m_system->tell({u"bluetooth"_s, u"unblock"_s});
        }
        return m_canUnblock;
    });
    m_questions = std::make_unique<PairingQuestions>(bus);
    m_joined = std::make_unique<QSignalSpy>(m_bluetooth.get(), &Bluetooth::joined);
    m_failed = std::make_unique<QSignalSpy>(m_bluetooth.get(), &Bluetooth::failed);
}

void BluetoothTest::cleanup()
{
    m_joined.reset();
    m_failed.reset();
    m_questions.reset();
    m_bluetooth.reset();
    m_system.reset();
}

void BluetoothTest::begin(const QString &paired)
{
    m_system = std::make_unique<FakeSystem>(QStringList{u"bluetooth"_s});
    QCOMPARE(m_system->next(u"agent"_s).at(2), u"KeyboardDisplay"_s);
    QVERIFY(!m_system->next(u"default agent"_s).isEmpty());
    m_system->tell({u"bluetooth"_s, u"pace"_s, u"5"_s});
    m_system->tell({u"bluetooth"_s, u"devices"_s, paired});
    QTRY_VERIFY(m_bluetooth->isAvailable());
    QTRY_COMPARE(m_bluetooth->devices()->rowCount(), QJsonDocument::fromJson(paired.toUtf8()).array().size());
}

void BluetoothTest::searchFor(const QString &id)
{
    m_bluetooth->search();
    QVERIFY(m_bluetooth->isSearching());
    QTRY_COMPARE(m_bluetooth->device(id).id, id);
}

QStringList BluetoothTest::names() const
{
    QStringList all;
    for (const BluetoothDevice &one : m_bluetooth->devices()->items()) {
        all.append(one.name);
    }
    return all;
}

void BluetoothTest::withoutService()
{
    QTest::qWait(50);
    QVERIFY(!m_bluetooth->isAvailable());
    QVERIFY(!m_bluetooth->isEnabled());
    m_bluetooth->setEnabled(true);
    m_bluetooth->search();
    m_bluetooth->connectTo(headphones);
    m_bluetooth->forget(headphones);
    QVERIFY(!m_bluetooth->isSearching());
    QCOMPARE(m_failed->count(), 0);
}

void BluetoothTest::readsTheDevices()
{
    begin(uR"(["mouse","fone","celular"])"_s);
    QVERIFY(m_bluetooth->isEnabled());
    QCOMPARE(m_bluetooth->name(), u"orla-dev"_s);
    QCOMPARE(names(), (QStringList{u"Celular Gaivota"_s, u"Fone Concha"_s, u"Mouse Seixo"_s}));
    QCOMPARE(m_bluetooth->connectedCount(), 0);
    QCOMPARE(m_bluetooth->connected(), BluetoothDevice());
    m_system->tell({u"bluetooth"_s, u"connect"_s, u"mouse"_s});
    QTRY_COMPARE(m_bluetooth->connectedCount(), 1);
    // Those in use come first.
    QCOMPARE(names().first(), u"Mouse Seixo"_s);
    QCOMPARE(m_bluetooth->connected(), (BluetoothDevice{.id = mouse,
                                                        .address = u"00:00:00:00:00:03"_s,
                                                        .name = u"Mouse Seixo"_s,
                                                        .kind = u"mouse"_s,
                                                        .saved = true,
                                                        .connected = true,
                                                        .battery = 91}));
    QCOMPARE(m_bluetooth->device(phone).kind, u"phone"_s);
    QCOMPARE(m_bluetooth->device(phone).battery, -1);
}

void BluetoothTest::followsOtherPrograms()
{
    begin(uR"(["fone"])"_s);
    m_system->tell({u"bluetooth"_s, u"connect"_s, u"fone"_s});
    QTRY_COMPARE(m_bluetooth->device(headphones).battery, 82);
    m_system->tell({u"bluetooth"_s, u"battery"_s, u"fone"_s, u"14"_s});
    QTRY_COMPARE(m_bluetooth->device(headphones).battery, 14);
    m_system->tell({u"bluetooth"_s, u"disconnect"_s, u"fone"_s});
    QTRY_VERIFY(!m_bluetooth->device(headphones).connected);
    QTRY_COMPARE(m_bluetooth->device(headphones).battery, -1);
    // One that is near, without a search of Orla, is not for the list.
    m_system->tell({u"bluetooth"_s, u"near"_s, u"mouse"_s});
    m_system->tell({u"bluetooth"_s, u"put"_s, u"caixa"_s});
    QTRY_COMPARE(names(), (QStringList{u"Caixa Recife"_s, u"Fone Concha"_s}));
}

void BluetoothTest::searches()
{
    begin(uR"(["fone"])"_s);
    m_bluetooth->search();
    QVERIFY(m_bluetooth->isSearching());
    QVERIFY(!m_system->next(u"search"_s).isEmpty());
    // The one without a name stays out.
    QTRY_COMPARE(m_bluetooth->devices()->rowCount(), 8);
    QTest::qWait(50);
    QCOMPARE(m_bluetooth->devices()->rowCount(), 8);
    QCOMPARE(names().first(), u"Fone Concha"_s);
    QCOMPARE(m_bluetooth->device(old).kind, u"other"_s);
    m_bluetooth->stopSearch();
    QVERIFY(!m_bluetooth->isSearching());
    QVERIFY(!m_system->next(u"stop"_s).isEmpty());
    // They stay in the list, to choose one of them.
    QCOMPARE(m_bluetooth->devices()->rowCount(), 8);
}

void BluetoothTest::searchThatEnds()
{
    begin();
    m_bluetooth->search();
    m_bluetooth->setEnabled(false);
    QTRY_VERIFY(!m_bluetooth->isSearching());
    QCOMPARE(m_bluetooth->devices()->rowCount(), 0);
    m_bluetooth->search();
    QVERIFY(!m_bluetooth->isSearching());
}

void BluetoothTest::connectsAndDisconnects()
{
    begin(uR"(["fone"])"_s);
    m_bluetooth->connectTo(headphones);
    QCOMPARE(m_bluetooth->device(headphones).step, u"connecting"_s);
    m_bluetooth->connectTo(headphones); // Once is enough.
    QTRY_COMPARE(m_joined->count(), 1);
    QCOMPARE(m_joined->first().at(0), u"Fone Concha"_s);
    QTRY_VERIFY(m_bluetooth->device(headphones).connected);
    QVERIFY(m_bluetooth->device(headphones).step.isEmpty());
    QCOMPARE(m_system->read(), (QJsonArray{u"bluetooth"_s, u"connect"_s, u"fone"_s}));
    const QSignalSpy left(m_bluetooth.get(), &Bluetooth::left);
    m_bluetooth->disconnectFrom(headphones);
    QTRY_VERIFY(!m_bluetooth->device(headphones).connected);
    QTRY_COMPARE(left.count(), 1);
    QCOMPARE(left.first().at(0), u"Fone Concha"_s);
    QCOMPARE(m_system->read(), (QJsonArray{u"bluetooth"_s, u"disconnect"_s, u"fone"_s}));
}

void BluetoothTest::pairs_data()
{
    QTest::addColumn<QString>("id");
    QTest::addColumn<QString>("kind");
    QTest::addColumn<QString>("code");
    QTest::newRow("without a question") << QString(headphones) << QString() << QString();
    QTest::newRow("the same code") << QString(phone) << u"compare"_s << u"071234"_s;
    QTest::newRow("only a permission") << QString(pad) << u"allow"_s << QString();
}

void BluetoothTest::pairs()
{
    QFETCH(const QString, id);
    QFETCH(const QString, kind);
    QFETCH(const QString, code);
    begin();
    searchFor(id);
    m_bluetooth->connectTo(id);
    QCOMPARE(m_bluetooth->device(id).step, u"pairing"_s);
    QVERIFY(!m_bluetooth->isSearching());
    if (!kind.isEmpty()) {
        QTRY_COMPARE(m_questions->kind(), kind);
        QCOMPARE(m_questions->code(), code);
        QCOMPARE(m_questions->device(), m_bluetooth->device(id).name);
        QCOMPARE(m_joined->count(), 0);
        m_questions->accept();
        QVERIFY(m_questions->kind().isEmpty());
    }
    QTRY_COMPARE(m_joined->count(), 1);
    QTRY_VERIFY(m_bluetooth->device(id).connected);
    QVERIFY(m_bluetooth->device(id).saved);
    // It may come back by itself.
    QCOMPARE(m_system->next(u"set"_s), (QJsonArray{u"bluetooth"_s, u"set"_s, u"Trusted"_s, true}));
    QCOMPARE(m_failed->count(), 0);
}

void BluetoothTest::codeThatIsShown()
{
    begin();
    searchFor(keyboard);
    m_bluetooth->connectTo(keyboard);
    QTRY_COMPARE(m_questions->kind(), u"show"_s);
    QCOMPARE(m_questions->code(), u"071234"_s);
    // The person writes it in the keyboard, and the question goes away by itself.
    m_system->tell({u"bluetooth"_s, u"typed"_s});
    QTRY_VERIFY(m_questions->kind().isEmpty());
    QTRY_COMPARE(m_joined->count(), 1);
}

void BluetoothTest::codeThatIsWritten()
{
    begin();
    searchFor(reader);
    m_bluetooth->connectTo(reader);
    QTRY_COMPARE(m_questions->kind(), u"write"_s);
    QVERIFY(m_questions->isNumeric());
    for (const auto &wrong : {u""_s, u"abc"_s, u"1234567"_s, u"-1"_s}) {
        m_questions->accept(wrong);
        QCOMPARE(m_questions->kind(), u"write"_s);
    }
    m_questions->accept(u"004321"_s);
    QCOMPARE(m_system->next(u"answer"_s), (QJsonArray{u"bluetooth"_s, u"answer"_s, 4321}));
    QTRY_COMPARE(m_joined->count(), 1);

    searchFor(old);
    m_bluetooth->connectTo(old);
    QTRY_COMPARE(m_questions->kind(), u"write"_s);
    QVERIFY(!m_questions->isNumeric());
    m_questions->accept(u"0000"_s);
    QCOMPARE(m_system->next(u"answer"_s), (QJsonArray{u"bluetooth"_s, u"answer"_s, u"0000"_s}));
    QTRY_COMPARE(m_joined->count(), 2);
}

void BluetoothTest::refuses()
{
    begin();
    searchFor(phone);
    m_bluetooth->connectTo(phone);
    QTRY_COMPARE(m_questions->kind(), u"compare"_s);
    m_questions->refuse();
    QVERIFY(m_questions->kind().isEmpty());
    QTRY_VERIFY(m_bluetooth->device(phone).step.isEmpty());
    QVERIFY(!m_bluetooth->device(phone).saved);
    // The person knows, and needs no message.
    QCOMPARE(m_failed->count(), 0);
    QCOMPARE(m_joined->count(), 0);
}

void BluetoothTest::givesUp()
{
    begin();
    searchFor(keyboard);
    m_bluetooth->connectTo(keyboard);
    QTRY_COMPARE(m_questions->kind(), u"show"_s);
    m_questions->refuse();
    QVERIFY(m_questions->kind().isEmpty());
    QVERIFY(!m_system->next(u"cancel"_s).isEmpty());
    QTRY_VERIFY(m_bluetooth->device(keyboard).step.isEmpty());

    m_bluetooth->connectTo(phone);
    QTRY_COMPARE(m_questions->kind(), u"compare"_s);
    m_bluetooth->disconnectFrom(phone);
    QVERIFY(m_bluetooth->device(phone).step.isEmpty());
    QVERIFY(!m_system->next(u"cancel"_s).isEmpty());
    QTest::qWait(50);
    QCOMPARE(m_failed->count(), 0);
}

void BluetoothTest::otherSideGivesUp()
{
    begin();
    searchFor(phone);
    m_bluetooth->connectTo(phone);
    QTRY_COMPARE(m_questions->kind(), u"compare"_s);
    m_system->tell({u"bluetooth"_s, u"cancel"_s});
    QTRY_VERIFY(m_questions->kind().isEmpty());
    QTRY_COMPARE(m_failed->count(), 1);
    QCOMPARE(m_failed->first(), (QVariantList{u"Celular Gaivota"_s, u"away"_s}));
}

void BluetoothTest::failures_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("message");
    QTest::addColumn<QString>("reason");
    QTest::newRow("off") << u"Failed"_s << u"br-connection-page-timeout"_s << u"away"_s;
    QTest::newRow("not there") << u"NotAvailable"_s << u"No such device"_s << u"away"_s;
    QTest::newRow("refused") << u"AuthenticationFailed"_s << QString() << u"refused"_s;
    QTest::newRow("other") << u"Failed"_s << u"br-connection-unknown"_s << u"other"_s;
}

void BluetoothTest::failures()
{
    QFETCH(const QString, name);
    QFETCH(const QString, message);
    QFETCH(const QString, reason);
    begin(uR"(["fone"])"_s);
    m_system->tell({u"bluetooth"_s, u"fail"_s, name, message});
    m_bluetooth->connectTo(headphones);
    QTRY_COMPARE(m_failed->count(), 1);
    QCOMPARE(m_failed->first(), (QVariantList{u"Fone Concha"_s, reason}));
    QVERIFY(m_bluetooth->device(headphones).step.isEmpty());
    // Again works.
    m_bluetooth->connectTo(headphones);
    QTRY_COMPARE(m_joined->count(), 1);
}

void BluetoothTest::renamesAndForgets()
{
    begin(uR"(["fone","mouse"])"_s);
    m_bluetooth->rename(headphones, u"  Fone da sala com um nome longo demais  "_s);
    QTRY_COMPARE(m_bluetooth->device(headphones).name, u"Fone da sala com um nome"_s);
    m_bluetooth->rename(headphones, QString());
    QTRY_COMPARE(m_bluetooth->device(headphones).name, u"Fone Concha"_s);
    m_bluetooth->forget(headphones);
    QTRY_COMPARE(names(), QStringList{u"Mouse Seixo"_s});
}

void BluetoothTest::turnsOffAndOn()
{
    begin(uR"(["fone"])"_s);
    m_bluetooth->setVisible(true);
    QTRY_VERIFY(m_bluetooth->isVisible());
    QCOMPARE(m_system->next(u"set"_s), (QJsonArray{u"bluetooth"_s, u"set"_s, u"DiscoverableTimeout"_s, 0}));
    m_bluetooth->setEnabled(false);
    QTRY_VERIFY(!m_bluetooth->isEnabled());
    QCOMPARE(m_bluetooth->devices()->rowCount(), 0);
    QVERIFY(!m_bluetooth->isBlocked());
    m_bluetooth->setEnabled(true);
    QTRY_COMPARE(names(), QStringList{u"Fone Concha"_s});
}

void BluetoothTest::blocked()
{
    begin();
    m_system->tell({u"bluetooth"_s, u"block"_s});
    // Told by two signals.
    QTRY_VERIFY(m_bluetooth->isBlocked() && !m_bluetooth->isEnabled());
    m_canUnblock = false;
    m_bluetooth->setEnabled(true);
    QCOMPARE(m_failed->count(), 1);
    QCOMPARE(m_failed->first(), (QVariantList{QString(), u"blocked"_s}));
    m_canUnblock = true;
    m_bluetooth->setEnabled(true);
    QTRY_VERIFY(m_bluetooth->isEnabled() && !m_bluetooth->isBlocked());
}

void BluetoothTest::unblocks()
{
    QVERIFY(!unblockBluetooth(u"/does/not/exist"_s));
    // struct rfkill_event of the kernel: index, type 2 (Bluetooth), operation 3 (all of them), and nothing blocked.
    QTemporaryFile device;
    QVERIFY(device.open());
    QVERIFY(unblockBluetooth(device.fileName()));
    QCOMPARE(device.readAll(), QByteArray::fromHex("0000000002030000"));
}

void BluetoothTest::serviceComesBack()
{
    begin(uR"(["fone"])"_s);
    m_system->tell({u"bluetooth"_s, u"stop"_s});
    QTRY_VERIFY(!m_bluetooth->isAvailable());
    QCOMPARE(m_bluetooth->devices()->rowCount(), 0);
    m_system->tell({u"bluetooth"_s, u"start"_s});
    QTRY_VERIFY(m_bluetooth->isAvailable());
    // The new one has to know who answers its questions.
    QVERIFY(!m_system->next(u"agent"_s).isEmpty());
}

void BluetoothTest::onlyBlueZMayAsk()
{
    begin();
    QDBusConnection stranger = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"stranger"_s);
    QDBusMessage question =
        QDBusMessage::createMethodCall(QDBusConnection::sessionBus().baseService(), u"/org/orla/PairingAgent"_s,
                                       u"org.bluez.Agent1"_s, u"RequestPinCode"_s);
    question.setArguments({QVariant::fromValue(QDBusObjectPath(headphones))});
    const QDBusPendingCall answer = stranger.asyncCall(question);
    QTRY_VERIFY(answer.isFinished());
    QCOMPARE(answer.error().type(), QDBusError::AccessDenied);
    QVERIFY(m_questions->kind().isEmpty());
    QDBusConnection::disconnectFromBus(u"stranger"_s);
}

QTEST_GUILESS_MAIN(BluetoothTest)

#include "tst_bluetooth.moc"
