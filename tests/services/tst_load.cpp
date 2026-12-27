#include "computer_load.h"

#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0039: how much of the computer is in use. The files are of the test, with the shape of those of the kernel.
class LoadTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void processorAndMemory();
    void brokenFiles_data();
    void brokenFiles();
    void amdCard();
    void nvidiaCard();
    void sleepingCard_data();
    void sleepingCard();
    void withoutUsage();
    void temperatures();
    void discIsAskedLessOften();
    void onlyWhileActive();
    void slowReader();
    void thisComputer();

private:
    void write(const QString &name, const QByteArray &text) const
    {
        const QString path = m_root->path() + name;
        QVERIFY(QDir().mkpath(QFileInfo(path).path()));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QVERIFY(file.write(text) == text.size());
    }
    // A card as in /sys, whose folder is a link to the one of its device.
    void addCard(const QString &name, const QString &address, const QByteArray &vendor, bool first) const
    {
        const QString device = "/sys/devices/pci0000:00/"_L1 + address;
        write(device + "/vendor"_L1, vendor + '\n');
        write(device + "/boot_vga"_L1, first ? "1\n" : "0\n");
        write(device + "/power/control"_L1, "auto\n");
        QVERIFY(QDir().mkpath(m_root->path() + "/sys/class/drm/"_L1 + name));
        QVERIFY(QFile::link(m_root->path() + device, m_root->path() + "/sys/class/drm/"_L1 + name + "/device"_L1));
    }
    void addSensor(int number, const QByteArray &driver, const QByteArray &degrees) const
    {
        const QString folder = u"/sys/class/hwmon/hwmon%1/"_s.arg(number);
        write(folder + "name"_L1, driver + '\n');
        write(folder + "temp1_input"_L1, degrees + '\n');
    }
    [[nodiscard]] LoadReader reader(LoadReader::ReadNvidia nvidia = {}) const
    {
        return LoadReader(m_root->path(), std::move(nvidia));
    }

    std::unique_ptr<QTemporaryDir> m_root;
};

void LoadTest::init()
{
    m_root = std::make_unique<QTemporaryDir>();
    write(u"/proc/stat"_s, "cpu  100 0 100 700 100 0 0 0 0 0\ncpu0 1 1 1 1 1 1 1 1 1 1\n");
    write(u"/proc/meminfo"_s, "MemTotal:       32000 kB\nMemFree:         1000 kB\nMemAvailable:   20000 kB\n");
}

void LoadTest::processorAndMemory()
{
    LoadReader reader = this->reader();
    LoadValues values = reader.read();
    QCOMPARE(values.processor, -1); // Since when?
    QCOMPARE(values.memory, 38);
    QCOMPARE(values.graphics, -1);
    QVERIFY(values.temperatures.isEmpty());
    // 200 more, of which 40 idle and 10 for the disc. The guests are already in the first ones.
    write(u"/proc/stat"_s, "cpu  200 10 120 740 110 5 5 10 50 0\n");
    QCOMPARE(reader.read().processor, 75);
    // No time has gone by.
    QCOMPARE(reader.read().processor, -1);
    // What waited for the disc can go back.
    write(u"/proc/stat"_s, "cpu  200 10 120 840 100 5 5 10 50 0\n");
    QCOMPARE(reader.read().processor, 0);
}

void LoadTest::brokenFiles_data()
{
    QTest::addColumn<QByteArray>("stat");
    QTest::addColumn<QByteArray>("memory");
    QTest::newRow("empty") << QByteArray() << QByteArray();
    QTest::newRow("other") << QByteArray("intr 1 2 3 4 5 6\n") << QByteArray("MemTotal: x kB\nMemAvailable: 3 kB\n");
    QTest::newRow("short") << QByteArray("cpu 1 2\n") << QByteArray("MemTotal: 32000 kB\n");
    QTest::newRow("zero") << QByteArray("cpu 0 0 0 0 0 0 0 0\n") << QByteArray("MemTotal: 0 kB\nMemAvailable: 0 kB\n");
}

void LoadTest::brokenFiles()
{
    QFETCH(const QByteArray, stat);
    QFETCH(const QByteArray, memory);
    write(u"/proc/stat"_s, stat);
    write(u"/proc/meminfo"_s, memory);
    LoadReader reader = this->reader();
    for (int i = 0; i < 2; ++i) {
        QCOMPARE(reader.read(), LoadValues());
    }
    // Without any file at all.
    LoadReader nowhere(m_root->path() + "/nothing"_L1);
    QCOMPARE(nowhere.read(), LoadValues());
}

void LoadTest::amdCard()
{
    addCard(u"card1"_s, u"0000:03:00.0"_s, "0x1002", true);
    write(u"/sys/devices/pci0000:00/0000:03:00.0/gpu_busy_percent"_s, "42\n");
    write(u"/sys/devices/pci0000:00/0000:03:00.0/hwmon/hwmon7/temp1_input"_s, "55600\n");
    const LoadValues values = reader().read();
    QCOMPARE(values.graphics, 42);
    QCOMPARE(values.temperatures, (QList<PartTemperature>{{.part = u"graphics"_s, .degrees = 56}}));
}

void LoadTest::nvidiaCard()
{
    addCard(u"card0"_s, u"0000:01:00.0"_s, "0x10de", true);
    QStringList asked;
    LoadReader reader = this->reader([&asked](const QString &address) {
        asked.append(address);
        return GraphicsValues{.usage = 7, .degrees = 41};
    });
    const LoadValues values = reader.read();
    QCOMPARE(asked, QStringList{u"0000:01:00.0"_s});
    QCOMPARE(values.graphics, 7);
    QCOMPARE(values.temperatures, (QList<PartTemperature>{{.part = u"graphics"_s, .degrees = 41}}));
}

void LoadTest::sleepingCard_data()
{
    QTest::addColumn<QByteArray>("control");
    QTest::addColumn<QByteArray>("screen");
    QTest::addColumn<int>("usage");
    QTest::newRow("may sleep") << QByteArray("auto\n") << QByteArray("disconnected\n") << -1;
    QTest::newRow("has a screen") << QByteArray("auto\n") << QByteArray("connected\n") << 90;
    QTest::newRow("never sleeps") << QByteArray("on\n") << QByteArray("disconnected\n") << 90;
}

void LoadTest::sleepingCard()
{
    QFETCH(const QByteArray, control);
    QFETCH(const QByteArray, screen);
    QFETCH(const int, usage);
    // As in a laptop: the first one is of Intel, which tells no usage.
    addCard(u"card0"_s, u"0000:00:02.0"_s, "0x8086", true);
    addCard(u"card1"_s, u"0000:01:00.0"_s, "0x10de", false);
    write(u"/sys/devices/pci0000:00/0000:01:00.0/power/control"_s, control);
    write(u"/sys/class/drm/card1-HDMI-A-1/status"_s, screen);
    int asked = 0;
    LoadReader reader = this->reader([&asked](const QString &) {
        ++asked;
        return GraphicsValues{.usage = 90, .degrees = 70};
    });
    QCOMPARE(reader.read().graphics, usage);
    QCOMPARE(asked, usage < 0 ? 0 : 1);
}

void LoadTest::withoutUsage()
{
    // The driver of NVIDIA is not there, and its temperature still is.
    addCard(u"card0"_s, u"0000:01:00.0"_s, "0x10de", true);
    write(u"/sys/devices/pci0000:00/0000:01:00.0/hwmon/hwmon2/temp1_input"_s, "61000\n");
    const LoadValues values = reader([](const QString &) { return GraphicsValues(); }).read();
    QCOMPARE(values.graphics, -1);
    QCOMPARE(values.temperatures, (QList<PartTemperature>{{.part = u"graphics"_s, .degrees = 61}}));
}

void LoadTest::temperatures()
{
    addSensor(0, "acpitz", "27800");
    addSensor(1, "nvme", "32850");
    addSensor(2, "iwlwifi_1", "38000");
    addSensor(3, "coretemp", "67000");
    using All = QList<PartTemperature>;
    QCOMPARE(reader().read().temperatures, (All{{.part = u"processor"_s, .degrees = 67},
                                                {.part = u"disc"_s, .degrees = 33},
                                                {.part = u"board"_s, .degrees = 28}}));
    // Three at most, and the ones that matter most.
    addCard(u"card1"_s, u"0000:03:00.0"_s, "0x1002", true);
    write(u"/sys/devices/pci0000:00/0000:03:00.0/hwmon/hwmon4/temp1_input"_s, "50000\n");
    QCOMPARE(reader().read().temperatures, (All{{.part = u"processor"_s, .degrees = 67},
                                                {.part = u"graphics"_s, .degrees = 50},
                                                {.part = u"disc"_s, .degrees = 33}}));
    // A sensor that is not connected.
    addSensor(3, "k10temp", "-128000");
    addSensor(1, "nvme", "65261850");
    addSensor(0, "acpitz", "hot");
    QCOMPARE(reader().read().temperatures, (All{{.part = u"graphics"_s, .degrees = 50}}));
}

void LoadTest::discIsAskedLessOften()
{
    addSensor(0, "nvme", "30000");
    LoadReader reader = this->reader();
    const auto degrees = [&reader] { return reader.read().temperatures.value(0).degrees; };
    QCOMPARE(degrees(), 30);
    addSensor(0, "nvme", "40000");
    for (int i = 1; i < LoadReader::discPace; ++i) {
        QCOMPARE(degrees(), 30);
    }
    QCOMPARE(degrees(), 40);
}

void LoadTest::onlyWhileActive()
{
    int made = 0;
    ComputerLoad load([this, &made] {
        ++made;
        return std::make_shared<LoadReader>(m_root->path());
    });
    QSignalSpy changed(&load, &ComputerLoad::changed);
    QCOMPARE(made, 0);
    QVERIFY(!load.isKnown());
    load.setActive(true);
    load.setActive(true);
    QTRY_VERIFY(load.isKnown());
    QCOMPARE(made, 1);
    QCOMPARE(load.memory(), 38);
    QCOMPARE(changed.count(), 1);
    // The same values say nothing, and new ones do.
    write(u"/proc/meminfo"_s, "MemTotal: 100 kB\nMemAvailable: 20 kB\n");
    QTRY_COMPARE_WITH_TIMEOUT(load.memory(), 80, 4000);
    QCOMPARE(changed.count(), 2);
    // What was known stays, and nothing else arrives.
    load.setActive(false);
    write(u"/proc/meminfo"_s, "MemTotal: 100 kB\nMemAvailable: 50 kB\n");
    QTest::qWait(ComputerLoad::usualPace.count() + 500);
    QCOMPARE(load.memory(), 80);
    QCOMPARE(changed.count(), 2);
    load.setActive(true);
    QTRY_COMPARE(load.memory(), 50);
    QCOMPARE(made, 2);
}

void LoadTest::slowReader()
{
    // A driver that takes long holds neither the interface nor a second question.
    addCard(u"card0"_s, u"0000:01:00.0"_s, "0x10de", true);
    std::atomic<int> asked = 0;
    ComputerLoad load([this, &asked] {
        return std::make_shared<LoadReader>(m_root->path(), [&asked](const QString &) {
            ++asked;
            QThread::msleep(700);
            return GraphicsValues{.usage = 5};
        });
    });
    QElapsedTimer time;
    time.start();
    load.setActive(true);
    QVERIFY(time.elapsed() < 200);
    QTest::qWait(500);
    QCOMPARE(asked, 1);
    load.setActive(false);
    load.setActive(true);
    QTRY_COMPARE(load.graphics(), 5);
}

void LoadTest::thisComputer()
{
    // The real one, whatever it has: every value is possible, or is said to be unknown.
    const std::unique_ptr<ComputerLoad> load(ComputerLoad::create(nullptr, nullptr));
    load->setActive(true);
    QTRY_VERIFY(load->isKnown());
    QVERIFY(load->memory() > 0);
    QVERIFY(load->processor() >= 0 && load->processor() <= 100);
    QVERIFY(load->graphics() >= -1 && load->graphics() <= 100);
    QVERIFY(load->temperatures().size() <= LoadReader::mostTemperatures);
    for (const PartTemperature &one : load->temperatures()) {
        QVERIFY(one.degrees > 0 && one.degrees < 150);
        qInfo() << one.part << one.degrees;
    }
    qInfo() << load->processor() << load->memory() << load->graphics();
}

QTEST_GUILESS_MAIN(LoadTest)
#include "tst_load.moc"
