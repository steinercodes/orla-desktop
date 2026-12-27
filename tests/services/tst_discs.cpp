#include "discs.h"
#include "fake_system.h"

#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0020, with an invented UDisks2 and discs that are folders.
class DiscsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void cleanup();
    void withoutTheService();
    void onlyWhatThePersonBrings_data();
    void onlyWhatThePersonBrings();
    void arrivesOnce();
    void manyParts();
    void withoutAFormat();
    void opens();
    void openedByAnotherProgram();
    void ejects_data();
    void ejects();
    void busy();
    void refused();
    void onlyToRead();
    void damaged();
    void takenOutTooEarly();
    void password();
    void givesUpThePassword();
    void names_data();
    void names();
    void freeSpace();
    void serviceComesBack();

private:
    void tell(const QStringList &order)
    {
        m_system->tell(QStringList{u"discs"_s} + order);
    }
    [[nodiscard]] bool settled() const
    {
        return QTest::qWaitFor([this] { return m_discs->isAvailable(); });
    }
    // The only one that there is, once it has arrived.
    [[nodiscard]] Disc put(const QStringList &order)
    {
        QSignalSpy arrived(m_discs.get(), &Discs::arrived);
        tell(QStringList{u"put"_s} + order);
        return arrived.wait() ? arrived.at(0).at(1).value<QList<Disc>>().value(0) : Disc();
    }

    std::unique_ptr<FakeSystem> m_system;
    std::unique_ptr<Discs> m_discs;
};

void DiscsTest::init()
{
    m_system = std::make_unique<FakeSystem>(QStringList{u"discs"_s});
    m_discs = std::make_unique<Discs>(QDBusConnection::sessionBus());
    QVERIFY(settled());
}

void DiscsTest::cleanup()
{
    m_discs.reset();
    m_system.reset();
}

void DiscsTest::withoutTheService()
{
    m_system.reset();
    QTRY_VERIFY(!m_discs->isAvailable());
    QVERIFY(m_discs->all().isEmpty());
    m_discs->open(u"/nothing"_s);
    m_discs->eject(u"/nothing"_s);
    m_discs->unlock(u"nothing"_s);
}

void DiscsTest::onlyWhatThePersonBrings_data()
{
    QTest::addColumn<QStringList>("order");
    QTest::addColumn<QStringList>("names");
    QTest::newRow("a stick") << QStringList{u"stick"_s, u"32000000000"_s, u"ORLA"_s} << QStringList{u"ORLA"_s};
    QTest::newRow("the disc of the computer")
        << QStringList{u"fixed"_s, u"1000000000000"_s, u"RAIZ"_s} << QStringList();
    QTest::newRow("a part that is hidden")
        << QStringList{u"stick"_s, u"32000000000"_s, u"hidden:EFI"_s, u"FOTOS"_s} << QStringList{u"FOTOS"_s};
    QTest::newRow("a reader without a card") << QStringList{u"card"_s, u"0"_s} << QStringList();
}

void DiscsTest::onlyWhatThePersonBrings()
{
    QFETCH(const QStringList, order);
    QFETCH(const QStringList, names);
    tell(QStringList{u"put"_s, u"sdz"_s} + order);
    QTest::qWait(1200);
    QStringList found;
    for (const Disc &one : m_discs->all()) {
        found.append(one.name);
    }
    QCOMPARE(found, names);
}

void DiscsTest::arrivesOnce()
{
    QSignalSpy arrived(m_discs.get(), &Discs::arrived);
    const Disc disc = put({u"sda"_s, u"stick"_s, u"32000000000"_s, u"ORLA"_s});
    QCOMPARE(disc.name, u"ORLA"_s);
    QCOMPARE(disc.kind, u"disc"_s);
    QCOMPARE(disc.state, u"closed"_s);
    QCOMPARE(disc.size, 32'000'000'000);
    // What happens to it later is not another arrival.
    tell({u"open"_s, u"sda1"_s});
    QTRY_COMPARE(m_discs->disc(disc.id).state, u"open"_s);
    QTest::qWait(900);
    QCOMPARE(arrived.count(), 1);

    // One that was there before Orla is not news.
    const Discs later(QDBusConnection::sessionBus());
    const QSignalSpy again(&later, &Discs::arrived);
    QTRY_COMPARE(later.all().size(), 1);
    QTest::qWait(900);
    QCOMPARE(again.count(), 0);
}

void DiscsTest::manyParts()
{
    QSignalSpy arrived(m_discs.get(), &Discs::arrived);
    tell({u"put"_s, u"sda"_s, u"usb"_s, u"64000000000"_s, u"FOTOS"_s, u"MÚSICA"_s});
    QVERIFY(arrived.wait());
    QTest::qWait(900);
    QCOMPARE(arrived.count(), 1);
    QCOMPARE(arrived.at(0).at(1).value<QList<Disc>>().size(), 2);

    // They leave together, after both are closed.
    tell({u"open"_s, u"sda1"_s});
    tell({u"open"_s, u"sda2"_s});
    QTRY_VERIFY(std::ranges::all_of(m_discs->all(), [](const Disc &one) { return one.state == "open"_L1; }));
    QSignalSpy ejected(m_discs.get(), &Discs::ejected);
    m_discs->eject(m_discs->all().constLast().id);
    QVERIFY(ejected.wait());
    QCOMPARE(m_system->next(u"unmount"_s).at(2), u"sda1"_s);
    QCOMPARE(m_system->next(u"unmount"_s).at(2), u"sda2"_s);
    QCOMPARE(m_system->next(u"power-off"_s).at(2), u"sda"_s);
    QTRY_VERIFY(m_discs->all().isEmpty());
}

void DiscsTest::withoutAFormat()
{
    const Disc disc = put({u"sda"_s, u"stick"_s, u"8000000000"_s, u"raw:"_s});
    QCOMPARE(disc.state, u"unknown"_s);
    QCOMPARE(disc.name, u"Disc of 8 GB"_s);
    // There is nothing to open, and it can still leave.
    const QSignalSpy opened(m_discs.get(), &Discs::opened);
    m_discs->open(disc.id);
    QSignalSpy ejected(m_discs.get(), &Discs::ejected);
    m_discs->eject(disc.id);
    QVERIFY(ejected.wait());
    QCOMPARE(opened.count(), 0);
}

void DiscsTest::opens()
{
    const Disc disc = put({u"sda"_s, u"stick"_s, u"32000000000"_s, u"ORLA"_s});
    QSignalSpy opened(m_discs.get(), &Discs::opened);
    tell({u"slow"_s, u"0.3"_s});
    m_discs->open(disc.id);
    QCOMPARE(m_discs->disc(disc.id).step, u"opening"_s);
    m_discs->open(disc.id); // Twice is the same as once.
    QVERIFY(opened.wait());
    QCOMPARE(opened.at(0).at(0), u"ORLA"_s);
    QVERIFY(QFileInfo(opened.at(0).at(1).toString()).isDir());
    QCOMPARE(m_system->next(u"mount"_s).at(2), u"sda1"_s);
    QTRY_COMPARE(m_discs->disc(disc.id).folder, opened.at(0).at(1).toString());
    QVERIFY(m_discs->disc(disc.id).step.isEmpty());
    // Already open: only the folder again.
    m_discs->open(disc.id);
    QCOMPARE(opened.count(), 2);
    QVERIFY(m_system->read(300).isEmpty());
}

void DiscsTest::openedByAnotherProgram()
{
    const Disc disc = put({u"sda"_s, u"stick"_s, u"32000000000"_s, u"ORLA"_s});
    const QSignalSpy opened(m_discs.get(), &Discs::opened);
    QSignalSpy left(m_discs.get(), &Discs::left);
    tell({u"open"_s, u"sda1"_s});
    QTRY_COMPARE(m_discs->disc(disc.id).state, u"open"_s);
    // That program closes it before the person takes it out, so nothing is lost.
    tell({u"close"_s, u"sda1"_s});
    QTRY_COMPARE(m_discs->disc(disc.id).state, u"closed"_s);
    tell({u"pull"_s, u"sda"_s});
    QVERIFY(left.wait());
    QCOMPARE(left.at(0).at(2), false);
    QCOMPARE(opened.count(), 0);
}

void DiscsTest::ejects_data()
{
    QTest::addColumn<QString>("kind");
    QTest::addColumn<QString>("way");
    QTest::newRow("stick") << u"stick"_s << u"power-off"_s;
    QTest::newRow("disc") << u"usb"_s << u"power-off"_s;
    // Its reader stays, for the next one.
    QTest::newRow("card") << u"card"_s << u"eject"_s;
    QTest::newRow("optical") << u"optical"_s << u"eject"_s;
}

void DiscsTest::ejects()
{
    QFETCH(const QString, kind);
    QFETCH(const QString, way);
    const Disc disc = put({u"sda"_s, kind, u"4000000000"_s, u"ORLA"_s});
    m_discs->open(disc.id);
    QTRY_COMPARE(m_discs->disc(disc.id).state, u"open"_s);
    const QSignalSpy left(m_discs.get(), &Discs::left);
    QSignalSpy ejected(m_discs.get(), &Discs::ejected);
    tell({u"slow"_s, u"0.4"_s});
    m_discs->eject(disc.id);
    QCOMPARE(m_discs->disc(disc.id).step, u"ejecting"_s);
    // Not before everything is written.
    QTest::qWait(200);
    QCOMPARE(ejected.count(), 0);
    QVERIFY(ejected.wait());
    QCOMPARE(ejected.at(0).at(1), u"ORLA"_s);
    QCOMPARE(m_system->next(u"unmount"_s).at(2), u"sda1"_s);
    QCOMPARE(m_system->next(way).at(2), u"sda"_s);
    QTRY_VERIFY(m_discs->all().isEmpty());
    QCOMPARE(left.count(), 0);
}

void DiscsTest::busy()
{
    const Disc disc = put({u"sda"_s, u"stick"_s, u"32000000000"_s, u"ORLA"_s});
    m_discs->open(disc.id);
    QTRY_COMPARE(m_discs->disc(disc.id).state, u"open"_s);
    // This test is who uses it, and not the application that somebody ran it from.
    const QByteArray data = qgetenv("XDG_DATA_DIRS");
    qputenv("XDG_DATA_DIRS", "/nonexistent");
    const auto restore =
        qScopeGuard([&data] { data.isNull() ? qunsetenv("XDG_DATA_DIRS") : qputenv("XDG_DATA_DIRS", data); });
    QFile file(m_discs->disc(disc.id).folder + u"/open"_s);
    QVERIFY(file.open(QIODevice::WriteOnly));
    tell({u"busy"_s, u"sda1"_s});
    QSignalSpy failed(m_discs.get(), &Discs::failed);
    const QSignalSpy ejected(m_discs.get(), &Discs::ejected);
    m_discs->eject(disc.id);
    QVERIFY(failed.wait());
    QCOMPARE(failed.at(0).at(0), u"ORLA"_s);
    QCOMPARE(failed.at(0).at(1), u"busy"_s);
    QCOMPARE(failed.at(0).at(2), u"tst_discs"_s);
    QCOMPARE(m_discs->disc(disc.id).state, u"open"_s);
    QVERIFY(m_discs->disc(disc.id).step.isEmpty());
    QCOMPARE(ejected.count(), 0);

    // And then it can.
    file.close();
    tell({u"free"_s, u"sda1"_s});
    m_discs->eject(disc.id);
    QTRY_COMPARE(ejected.count(), 1);
}

void DiscsTest::refused()
{
    const Disc disc = put({u"sda"_s, u"stick"_s, u"32000000000"_s, u"ORLA"_s});
    tell({u"refuse"_s});
    const QSignalSpy failed(m_discs.get(), &Discs::failed);
    m_discs->open(disc.id);
    QCOMPARE(m_system->next(u"mount"_s).at(2), u"sda1"_s);
    // The person said no to the question of the system, and knows that.
    QTRY_VERIFY(m_discs->disc(disc.id).step.isEmpty());
    QCOMPARE(failed.count(), 0);
    QCOMPARE(m_discs->disc(disc.id).state, u"closed"_s);
}

// A disc of Windows that was not closed (found in the virtual machine, spec 0037).
void DiscsTest::onlyToRead()
{
    const Disc disc = put({u"sda"_s, u"stick"_s, u"32000000000"_s, u"ORLA"_s});
    tell({u"dirty"_s, u"sda1"_s});
    const QSignalSpy opened(m_discs.get(), &Discs::opened);
    const QSignalSpy toRead(m_discs.get(), &Discs::openedToRead);
    const QSignalSpy failed(m_discs.get(), &Discs::failed);
    m_discs->open(disc.id);
    QCOMPARE(m_system->next(u"mount"_s).at(2), u"sda1"_s);
    QCOMPARE(m_system->next(u"mount to read"_s).at(2), u"sda1"_s);
    QTRY_COMPARE(toRead.count(), 1);
    QCOMPARE(toRead.at(0).at(0), u"ORLA"_s);
    QCOMPARE(opened.count(), 1);
    QCOMPARE(failed.count(), 0);
    QTRY_COMPARE(m_discs->disc(disc.id).state, u"open"_s);
    QVERIFY(m_discs->disc(disc.id).step.isEmpty());
}

void DiscsTest::damaged()
{
    const Disc disc = put({u"sda"_s, u"stick"_s, u"32000000000"_s, u"ORLA"_s});
    tell({u"damaged"_s, u"sda1"_s});
    const QSignalSpy toRead(m_discs.get(), &Discs::openedToRead);
    const QSignalSpy failed(m_discs.get(), &Discs::failed);
    m_discs->open(disc.id);
    QTRY_COMPARE(failed.count(), 1);
    QCOMPARE(failed.at(0).at(1), u"unreadable"_s);
    QCOMPARE(toRead.count(), 0);
    QCOMPARE(m_discs->disc(disc.id).state, u"closed"_s);
    QVERIFY(m_discs->disc(disc.id).step.isEmpty());
}

void DiscsTest::takenOutTooEarly()
{
    const Disc disc = put({u"sda"_s, u"stick"_s, u"32000000000"_s, u"ORLA"_s});
    QSignalSpy left(m_discs.get(), &Discs::left);
    tell({u"pull"_s, u"sda"_s});
    QVERIFY(left.wait());
    QCOMPARE(left.at(0).at(2), false); // It was closed.

    const Disc again = put({u"sda"_s, u"stick"_s, u"32000000000"_s, u"ORLA"_s});
    m_discs->open(again.id);
    QTRY_COMPARE(m_discs->disc(again.id).state, u"open"_s);
    tell({u"pull"_s, u"sda"_s});
    QTRY_COMPARE(left.count(), 2);
    QCOMPARE(left.at(1).at(1), u"ORLA"_s);
    QCOMPARE(left.at(1).at(2), true);
    QVERIFY(m_discs->all().isEmpty());
}

void DiscsTest::password()
{
    const Disc disc = put({u"sda"_s, u"stick"_s, u"32000000000"_s, u"encrypted:COFRE"_s});
    QCOMPARE(disc.state, u"locked"_s);
    QCOMPARE(disc.name, u"Disc of 32 GB"_s); // Its label is inside.
    QSignalSpy opened(m_discs.get(), &Discs::opened);
    m_discs->open(disc.id);
    QCOMPARE(m_discs->locked(), disc.id);
    QCOMPARE(m_discs->lockedName(), disc.name);
    QVERIFY(!m_discs->isWrong());
    QVERIFY(m_system->read(200).isEmpty()); // Nothing before there is a password.

    m_discs->unlock(u"errada"_s);
    QVERIFY(m_discs->isChecking());
    QTRY_VERIFY(m_discs->isWrong());
    QVERIFY(!m_discs->isChecking());
    QCOMPARE(m_discs->locked(), disc.id);
    QCOMPARE(m_system->next(u"unlock"_s), QJsonArray({u"discs"_s, u"unlock"_s, u"sda1"_s}));

    m_discs->unlock(u"mar-aberto"_s);
    QVERIFY(opened.wait());
    QVERIFY(m_discs->locked().isEmpty());
    QCOMPARE(opened.at(0).at(0), u"COFRE"_s);
    QCOMPARE(m_discs->all().size(), 1);
    QCOMPARE(m_discs->disc(disc.id).name, u"COFRE"_s);

    // It is locked again before it leaves.
    QTRY_COMPARE(m_discs->disc(disc.id).state, u"open"_s);
    QSignalSpy ejected(m_discs.get(), &Discs::ejected);
    m_discs->eject(disc.id);
    QVERIFY(ejected.wait());
    QCOMPARE(m_system->next(u"unmount"_s).at(2), u"sda1clear"_s);
    QCOMPARE(m_system->next(u"lock"_s).at(2), u"sda1"_s);
    QCOMPARE(m_system->next(u"power-off"_s).at(2), u"sda"_s);
}

void DiscsTest::givesUpThePassword()
{
    const Disc disc = put({u"sda"_s, u"stick"_s, u"32000000000"_s, u"encrypted:COFRE"_s});
    const QSignalSpy opened(m_discs.get(), &Discs::opened);
    m_discs->open(disc.id);
    m_discs->giveUp();
    QVERIFY(m_discs->locked().isEmpty());
    m_discs->unlock(u"mar-aberto"_s);
    QVERIFY(m_system->read(200).isEmpty());
    // While the service was at it.
    m_discs->open(disc.id);
    m_discs->unlock(u"mar-aberto"_s);
    m_discs->giveUp();
    QCOMPARE(m_system->next(u"lock"_s).at(2), u"sda1"_s);
    QTRY_COMPARE(m_discs->disc(disc.id).state, u"locked"_s);
    QCOMPARE(opened.count(), 0);
    // It was taken out while the question was on the screen.
    m_discs->open(disc.id);
    tell({u"pull"_s, u"sda"_s});
    QTRY_VERIFY(m_discs->locked().isEmpty());
}

void DiscsTest::names_data()
{
    QTest::addColumn<QString>("label");
    QTest::addColumn<QString>("kind");
    QTest::addColumn<qint64>("size");
    QTest::addColumn<QString>("name");
    QTest::newRow("label") << u"  Férias\n2026 "_s << u"disc"_s << 1LL << u"Férias 2026"_s;
    QTest::newRow("marks") << u"a\u202Eb"_s << u"disc"_s << 1LL << u"ab"_s;
    QTest::newRow("long") << QString(500, u'x') << u"disc"_s << 1LL << QString(40, u'x');
    QTest::newRow("gigabytes") << QString() << u"disc"_s << 31'914'983'424LL << u"Disc of 32 GB"_s;
    QTest::newRow("megabytes") << QString() << u"card"_s << 512'000'000LL << u"Card of 512 MB"_s;
    QTest::newRow("terabytes") << QString() << u"disc"_s << 2'000'398'934'016LL << u"Disc of 2 TB"_s;
    QTest::newRow("optical") << QString() << u"optical"_s << 700'000'000LL << u"CD or DVD"_s;
}

void DiscsTest::names()
{
    QFETCH(const QString, label);
    QFETCH(const QString, kind);
    QFETCH(const qint64, size);
    QTEST(Discs::nameOf(label, kind, size), "name");
}

void DiscsTest::freeSpace()
{
    const Disc disc = put({u"sda"_s, u"stick"_s, u"32000000000"_s, u"ORLA"_s});
    m_discs->measure(); // Nothing is open.
    QCOMPARE(m_discs->disc(disc.id).free, -1);
    m_discs->open(disc.id);
    QTRY_VERIFY(m_discs->disc(disc.id).free > 0);
    m_discs->eject(disc.id);
    QTRY_VERIFY(m_discs->all().isEmpty());
}

void DiscsTest::serviceComesBack()
{
    const Disc disc = put({u"sda"_s, u"stick"_s, u"32000000000"_s, u"ORLA"_s});
    m_discs->open(disc.id);
    QTRY_COMPARE(m_discs->disc(disc.id).state, u"open"_s);
    const QSignalSpy left(m_discs.get(), &Discs::left);
    tell({u"stop"_s});
    QTRY_VERIFY(m_discs->all().isEmpty());
    tell({u"start"_s});
    QTRY_VERIFY(m_discs->isAvailable());
    // Without a word about the disc: nobody knows where it is.
    QCOMPARE(left.count(), 0);
}

QTEST_GUILESS_MAIN(DiscsTest)
#include "tst_discs.moc"
