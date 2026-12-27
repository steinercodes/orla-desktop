#include "fake_system.h"
#include "own_notices.h"

#include <QtTest>

#include <memory>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0018, R10: what Orla itself tells, with invented services.
class OwnNoticesTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void cleanup();

    void lowBattery();
    void batteryOfTheComputer();
    void severalDevices();
    void page();
    void openPage();
    void openNetwork();
    void addressOfThePage();
    void places();
    void olderThanTheCompositor();
    void discs();
    void discWithAPassword();
    void discOfManyParts();
    void discThatNobodyKnows();

private:
    [[nodiscard]] QStringList buttons() const
    {
        QStringList names;
        for (const NoticeAction &action : last().actions) {
            names.append(action.name);
        }
        return names;
    }
    void join(const QString &name);
    [[nodiscard]] QList<Notice> all() const
    {
        return m_notices->all()->items();
    }
    [[nodiscard]] Notice last() const
    {
        const QList<Notice> notices = all();
        return notices.isEmpty() ? Notice() : notices.first();
    }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<FakeSystem> m_system;
    std::unique_ptr<NoticePreferences> m_preferences;
    std::unique_ptr<Notices> m_notices;
    std::unique_ptr<Network> m_network;
    std::unique_ptr<Bluetooth> m_bluetooth;
    std::unique_ptr<Battery> m_battery;
    std::unique_ptr<Discs> m_discs;
    std::unique_ptr<OwnNotices> m_own;
    std::unique_ptr<QSignalSpy> m_appeared;
};

void OwnNoticesTest::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_system = std::make_unique<FakeSystem>(QStringList{u"network"_s, u"bluetooth"_s, u"power"_s, u"discs"_s});
    m_system->tell({u"network"_s, u"pace"_s, u"5"_s});
    m_preferences = std::make_unique<NoticePreferences>(
        KSharedConfig::openConfig(m_folder->filePath(u"noticesrc"_s), KConfig::SimpleConfig));
    m_notices = std::make_unique<Notices>(QDBusConnection::sessionBus(), m_preferences.get(), QString());
    m_network = std::make_unique<Network>(QDBusConnection::sessionBus());
    m_bluetooth = std::make_unique<Bluetooth>(QDBusConnection::sessionBus());
    m_battery = std::make_unique<Battery>(QDBusConnection::sessionBus());
    m_discs = std::make_unique<Discs>(QDBusConnection::sessionBus());
    m_own = std::make_unique<OwnNotices>(m_notices.get(), m_network.get(), m_bluetooth.get(), m_battery.get(),
                                         m_discs.get());
    m_appeared = std::make_unique<QSignalSpy>(m_notices.get(), &Notices::appeared);
    QTRY_VERIFY(m_network->isAvailable());
    QTRY_VERIFY(m_bluetooth->isAvailable());
    QTRY_VERIFY(m_battery->isPresent());
    QTRY_VERIFY(m_discs->isAvailable());
}

void OwnNoticesTest::cleanup()
{
    m_appeared.reset();
    m_own.reset();
    m_battery.reset();
    m_discs.reset();
    m_bluetooth.reset();
    m_network.reset();
    m_notices.reset();
    m_preferences.reset();
    m_system.reset();
}

void OwnNoticesTest::join(const QString &name)
{
    m_system->tell({u"network"_s, u"join"_s, name});
    QTRY_COMPARE(m_network->current().name, name);
}

void OwnNoticesTest::lowBattery()
{
    const auto level = [this](int percent) {
        m_system->tell({u"bluetooth"_s, u"battery"_s, u"fone"_s, QString::number(percent)});
        QTRY_COMPARE(m_bluetooth->deviceList().value(0).battery, percent);
    };
    m_system->tell({u"bluetooth"_s, u"put"_s, u"fone"_s});
    m_system->tell({u"bluetooth"_s, u"connect"_s, u"fone"_s});
    QTRY_COMPARE(m_bluetooth->deviceList().value(0).battery, 82);
    level(20);
    QCOMPARE(all().size(), 0);
    level(19);
    QCOMPARE(all().size(), 1);
    QCOMPARE(last().title, u"Low battery"_s);
    QCOMPARE(last().body, u"Fone Concha is at 19%."_s);
    // While it goes on falling, and when it goes up and down a little, once is enough.
    level(18);
    level(24);
    level(12);
    QCOMPARE(m_appeared->count(), 1);
    level(30);
    level(15);
    QCOMPARE(m_appeared->count(), 2);
    // The same place, with the new number.
    QCOMPARE(all().size(), 1);
    QCOMPARE(last().body, u"Fone Concha is at 15%."_s);
}

// Spec 0019, R4.
void OwnNoticesTest::batteryOfTheComputer()
{
    const auto level = [this](const QString &state, int percent) {
        m_system->tell({u"power"_s, u"battery"_s, state, QString::number(percent)});
        QTRY_COMPARE(m_battery->percent(), percent);
    };
    level(u"discharging"_s, 21);
    QCOMPARE(all().size(), 0);
    level(u"discharging"_s, 20);
    QCOMPARE(last().title, u"Low battery"_s);
    QCOMPARE(last().body, u"The computer is at 20%. Plug it in soon."_s);
    QVERIFY(!last().urgent);
    QCOMPARE(m_own->placeOf(last().id), (QStringList{u"power"_s, QString()}));
    level(u"discharging"_s, 12);
    level(u"discharging"_s, 22);
    level(u"discharging"_s, 19);
    QCOMPARE(m_appeared->count(), 1);
    // The work of the person may be lost now, so this one also passes "do not disturb".
    level(u"discharging"_s, 5);
    level(u"discharging"_s, 4);
    QCOMPARE(m_appeared->count(), 2);
    QVERIFY(last().urgent);
    QCOMPARE(last().body, u"Only 5%. Plug the computer in now, or save your work."_s);
    level(u"charging"_s, 6);
    QCOMPARE(all().size(), 0);
    // Another trip without a plug, which begins low.
    level(u"discharging"_s, 3);
    QCOMPARE(all().size(), 1);
    QVERIFY(last().urgent);
}

void OwnNoticesTest::severalDevices()
{
    // One that is already low when it connects, and one with a name that looks like a place for something else.
    for (const QString &key : {u"controle"_s, u"fone"_s}) {
        m_system->tell({u"bluetooth"_s, u"put"_s, key});
        m_system->tell({u"bluetooth"_s, u"connect"_s, key});
    }
    m_system->tell({u"bluetooth"_s, u"battery"_s, u"fone"_s, u"9"_s});
    QTRY_COMPARE(all().size(), 2);
    QStringList bodies;
    for (const Notice &notice : all()) {
        bodies.append(notice.body);
    }
    bodies.sort();
    QCOMPARE(bodies, (QStringList{u"Controle Maré is at 14%."_s, u"Fone Concha is at 9%."_s}));
}

void OwnNoticesTest::page()
{
    m_system->tell({u"network"_s, u"page"_s});
    m_system->tell({u"network"_s, u"save"_s, u"Convidados"_s, u"WPA2"_s});
    join(u"Convidados"_s);
    QTRY_COMPARE(all().size(), 1);
    QCOMPARE(last().title, u"Enter the network"_s);
    QCOMPARE(last().body, u"Convidados asks you to enter on a page of the browser."_s);
    // It says so again and again until the person enters, and then there is nothing left to do.
    m_system->tell({u"network"_s, u"page"_s});
    const int level = m_network->current().level;
    m_system->tell({u"network"_s, u"strength"_s, u"Convidados"_s, u"95"_s});
    QTRY_VERIFY(m_network->current().level > level);
    QCOMPARE(m_appeared->count(), 1);
    m_system->tell({u"network"_s, u"entered"_s});
    QTRY_VERIFY(all().isEmpty());
    // Another time it is a new question.
    m_system->tell({u"network"_s, u"page"_s});
    QTRY_COMPARE(m_appeared->count(), 2);
}

void OwnNoticesTest::openPage()
{
    m_system->tell({u"network"_s, u"page"_s});
    m_system->tell({u"network"_s, u"save"_s, u"Café do Porto"_s, u"open"_s});
    join(u"Café do Porto"_s);
    QTRY_COMPARE(all().size(), 1);
    QCOMPARE(last().title, u"Enter the network"_s);
    QCOMPARE(last().body, u"Café do Porto asks you to enter on a page of the browser. It has no password. Do not enter "
                          "important accounts through it."_s);
}

void OwnNoticesTest::openNetwork()
{
    m_system->tell({u"network"_s, u"save"_s, u"Café do Porto"_s, u"open"_s});
    // Only when the person joins it here, and not each time that the computer finds it again.
    join(u"Café do Porto"_s);
    QTest::qWait(100);
    QCOMPARE(all().size(), 0);
    m_system->tell({u"network"_s, u"leave"_s});
    QTRY_VERIFY(m_network->current().name.isEmpty());
    m_network->join(QString::fromLatin1(u"Café do Porto"_s.toUtf8().toHex()));
    QTRY_COMPARE(all().size(), 1);
    QCOMPARE(last().title, u"Open network"_s);
    QCOMPARE(last().body, u"Café do Porto has no password. Do not enter important accounts through it."_s);
}

void OwnNoticesTest::addressOfThePage()
{
    QTRY_COMPARE(m_network->entryAddress(), u"http://check.example/"_s);
    // Only a page of the web. The service of the system would never say anything else.
    for (const QString &address :
         {u"file:///etc/passwd"_s, u"javascript:alert(1)"_s, u"--profile"_s, u"http://"_s, u""_s}) {
        m_system->tell({u"network"_s, u"check"_s, address});
        QTRY_COMPARE(m_network->entryAddress(), QString());
        m_system->tell({u"network"_s, u"check"_s, u"https://check.example/a?b=c"_s});
        QTRY_COMPARE(m_network->entryAddress(), u"https://check.example/a?b=c"_s);
    }
}

void OwnNoticesTest::places()
{
    QCOMPARE(m_own->placeOf(u"orla-network"_s), (QStringList{u"net"_s, QString()}));
    QCOMPARE(m_own->placeOf(u"orla-battery-/org/bluez/hci0/dev_1"_s),
             (QStringList{u"bt"_s, u"/org/bluez/hci0/dev_1"_s}));
    QCOMPARE(m_own->placeOf(u"orla-disc-sda"_s), (QStringList{u"store"_s, QString()}));
    for (const QString &other : {u"orla-test"_s, u"network"_s, u"disc-sda"_s, u"7"_s, u""_s}) {
        QCOMPARE(m_own->placeOf(other), (QStringList{QString(), QString()}));
        QVERIFY(!m_own->act(other));
    }
}

// Spec 0035, R7. A second look at the same session does not repeat it.
void OwnNoticesTest::olderThanTheCompositor()
{
    m_own->tellOfParts();
    m_own->tellOfParts();
    QCOMPARE(all().size(), 1);
    QCOMPARE(m_own->placeOf(last().id), (QStringList{u"about"_s, QString()}));
    QVERIFY(!m_own->act(last().id));
}

// Spec 0020, R2, R4 and R5.
void OwnNoticesTest::discs()
{
    m_system->tell({u"discs"_s, u"put"_s, u"sda"_s, u"stick"_s, u"32000000000"_s, u"ORLA"_s});
    QTRY_COMPARE(all().size(), 1);
    QCOMPARE(last().title, u"ORLA"_s);
    QCOMPARE(last().body, u"It is ready to be opened."_s);
    QCOMPARE(buttons(), (QStringList{u"Open"_s, u"Eject"_s}));

    // The notice itself does what its first button does, and has done its part.
    QSignalSpy opened(m_discs.get(), &Discs::opened);
    const QString notice = last().id;
    QVERIFY(m_own->act(notice));
    QVERIFY(opened.wait());
    QCOMPARE(last().id, notice);
    QVERIFY(last().read);

    m_discs->eject(m_discs->all().constFirst().id);
    QTRY_COMPARE(last().title, u"You can take it out"_s);
    QCOMPARE(last().body, u"Everything is saved on ORLA."_s);
    QCOMPARE(all().size(), 1);
    QVERIFY(last().actions.isEmpty());
    // Nothing is left to do with it. It only leads to the settings.
    QVERIFY(!m_own->act(last().id));

    // Taken out without a word, closed and then open.
    m_system->tell({u"discs"_s, u"put"_s, u"sdb"_s, u"stick"_s, u"32000000000"_s, u"AREIA"_s});
    QTRY_COMPARE(last().title, u"AREIA"_s);
    m_system->tell({u"discs"_s, u"pull"_s, u"sdb"_s});
    QTRY_COMPARE(all().size(), 1);
    m_system->tell({u"discs"_s, u"put"_s, u"sdc"_s, u"stick"_s, u"32000000000"_s, u"DUNA"_s});
    QTRY_COMPARE(last().title, u"DUNA"_s);
    QVERIFY(m_own->act(last().id, last().actions.constFirst().id));
    QTRY_COMPARE(opened.count(), 2);
    m_system->tell({u"discs"_s, u"pull"_s, u"sdc"_s});
    QTRY_COMPARE(last().title, u"Disc taken out too early"_s);
    QCOMPARE(last().body, u"Something may be missing on DUNA. Next time, choose Eject first."_s);
}

void OwnNoticesTest::discWithAPassword()
{
    m_system->tell({u"discs"_s, u"put"_s, u"sda"_s, u"stick"_s, u"32000000000"_s, u"encrypted:COFRE"_s});
    QTRY_COMPARE(all().size(), 1);
    QCOMPARE(last().title, u"Disc of 32 GB"_s);
    QCOMPARE(last().body, u"It opens with a password."_s);
    QVERIFY(m_own->act(last().id));
    QVERIFY(!m_discs->locked().isEmpty());
}

void OwnNoticesTest::discOfManyParts()
{
    m_system->tell(
        {u"discs"_s, u"put"_s, u"sda"_s, u"usb"_s, u"64000000000"_s, u"FOTOS"_s, u"DADOS"_s, u"C"_s, u"D"_s});
    QTRY_COMPARE(all().size(), 1);
    QCOMPARE(last().body, u"FOTOS, DADOS, C, D"_s);
    QCOMPARE(buttons(), (QStringList{u"Open FOTOS"_s, u"Open DADOS"_s, u"Open C"_s, u"Eject"_s}));
    QSignalSpy opened(m_discs.get(), &Discs::opened);
    QVERIFY(m_own->act(last().id, last().actions.value(1).id));
    QVERIFY(opened.wait());
    QCOMPARE(opened.at(0).at(0), u"DADOS"_s);
}

void OwnNoticesTest::discThatNobodyKnows()
{
    m_system->tell({u"discs"_s, u"put"_s, u"sda"_s, u"stick"_s, u"8000000000"_s, u"raw:"_s});
    QTRY_COMPARE(all().size(), 1);
    QCOMPARE(last().body, u"Orla does not know its format."_s);
    QCOMPARE(buttons(), QStringList{u"Eject"_s});
    QVERIFY(!m_own->act(last().id)); // Not what the person would expect of a click.
    QSignalSpy ejected(m_discs.get(), &Discs::ejected);
    QVERIFY(m_own->act(last().id, last().actions.constFirst().id));
    QVERIFY(ejected.wait());
}

QTEST_GUILESS_MAIN(OwnNoticesTest)
#include "tst_own_notices.moc"
