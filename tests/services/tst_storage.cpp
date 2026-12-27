#include "storage.h"

#include <QtTest>

#include <sys/stat.h>
#include <unistd.h>

#include <numeric>

using namespace Orla;
using namespace Qt::StringLiterals;

// Spec 0020: what takes the space of a folder. All of them are of the test.
class StorageTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void kinds_data();
    void kinds();
    void countsOnce();
    void leavesOut();
    void deepFolder();
    void stops();
    void keepsWhatItKnew();
    void otherDiscs();
    void places();
    void texts_data();
    void texts();

private:
    void write(const QString &name, qint64 size) const
    {
        const QString path = m_folder->filePath(name);
        QVERIFY(QDir().mkpath(QFileInfo(path).path()));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QVERIFY(file.write(QByteArray(size, 'x')) == size);
    }
    [[nodiscard]] FileSizes measure() const
    {
        return measureFiles(m_folder->path(), {});
    }

    std::unique_ptr<QTemporaryDir> m_folder;
};

void StorageTest::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
}

void StorageTest::kinds_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<int>("kind");
    const auto add = [](const char *name, FileSizes::Kind kind) {
        QTest::newRow(name) << QString::fromUtf8(name) << int(kind);
    };
    add("praia.jpg", FileSizes::Images);
    add("PRAIA.PNG", FileSizes::Images);
    add("desenho.svg", FileSizes::Images);
    add("notas.txt", FileSizes::Texts);
    add("contrato.pdf", FileSizes::Texts);
    add("planilha.ods", FileSizes::Texts);
    add("carta.docx", FileSizes::Texts);
    add("programa.py", FileSizes::Texts);
    add("onda.mp3", FileSizes::Music);
    add("onda.flac", FileSizes::Music);
    add("viagem.mp4", FileSizes::Videos);
    add("viagem.mkv", FileSizes::Videos);
    add("cópia.zip", FileSizes::Others);
    add("sem extensão", FileSizes::Others);
}

void StorageTest::kinds()
{
    QFETCH(const QString, name);
    QFETCH(const int, kind);
    write(name, 5000);
    const FileSizes sizes = measure();
    QCOMPARE(sizes.bytes.at(kind), 5000);
    QCOMPARE(std::accumulate(sizes.bytes.begin(), sizes.bytes.end(), qint64{0}), 5000);
    QCOMPARE(sizes.count, 1);
}

void StorageTest::countsOnce()
{
    write(u"Fotos/a.jpg"_s, 8192);
    QCOMPARE(link(qPrintable(m_folder->filePath(u"Fotos/a.jpg"_s)), qPrintable(m_folder->filePath(u"b.jpg"_s))), 0);
    QCOMPARE(measure().bytes.at(FileSizes::Images), 8192);
}

void StorageTest::leavesOut()
{
    const QTemporaryDir other;
    QFile outside(other.filePath(u"grande.jpg"_s));
    QVERIFY(outside.open(QIODevice::WriteOnly));
    outside.write(QByteArray(9000, 'x'));
    outside.close();
    write(u"a.jpg"_s, 1000);
    write(u".escondida/b.jpg"_s, 1000);
    write(u".c.jpg"_s, 1000);
    QVERIFY(QFile::link(other.path(), m_folder->filePath(u"atalho"_s)));
    QVERIFY(QFile::link(outside.fileName(), m_folder->filePath(u"d.jpg"_s)));
    QVERIFY(QFile::link(m_folder->path(), m_folder->filePath(u"volta"_s)));
    QCOMPARE(mkfifo(qPrintable(m_folder->filePath(u"cano.jpg"_s)), 0600), 0);
    write(u"Fechada/e.jpg"_s, 1000);
    const QString closed = m_folder->filePath(u"Fechada"_s);
    QVERIFY(QFile::setPermissions(closed, {}));
    const FileSizes sizes = measure();
    QVERIFY(QFile::setPermissions(closed, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    QCOMPARE(sizes.bytes.at(FileSizes::Images), 1000);
    QCOMPARE(sizes.count, 2); // The file and the folder that is closed.
    QCOMPARE(measureFiles(u"/not there"_s, {}), FileSizes());
}

void StorageTest::deepFolder()
{
    write(QString(u"a/"_s).repeated(400) + u"fim.txt"_s, 100);
    QCOMPARE(measure().count, 401);
}

void StorageTest::stops()
{
    for (int i = 0; i < 50; ++i) {
        write(u"%1.txt"_s.arg(i), 10);
    }
    std::stop_source stop;
    stop.request_stop();
    QCOMPARE(measureFiles(m_folder->path(), stop.get_token()), FileSizes());

    Storage storage(m_folder->path(), [] { return QList<StoragePlace>(); });
    storage.measure();
    QVERIFY(storage.isMeasuring());
    storage.stop();
    QVERIFY(!storage.isMeasuring());
    QTest::qWait(100);
    QCOMPARE(storage.count(), 0); // Nothing of it arrives later.
    storage.measure();
    storage.measure();
    QTRY_VERIFY(!storage.isMeasuring());
    QCOMPARE(storage.count(), 50);
    QCOMPARE(storage.bytes(), 500);
}

void StorageTest::keepsWhatItKnew()
{
    write(u"a.txt"_s, 100);
    write(u"b.txt"_s, 100);
    Storage storage(m_folder->path(), [] { return QList<StoragePlace>(); });
    storage.measure();
    QTRY_COMPARE(storage.texts(), 200);
    storage.measure();
    QCOMPARE(storage.texts(), 200);
    QVERIFY(QFile::remove(m_folder->filePath(u"b.txt"_s)));
    QTRY_COMPARE(storage.texts(), 100);
}

// Without asking any of them.
void StorageTest::otherDiscs()
{
    const QHash<QByteArray, QByteArray> all = mountedFolders();
    QVERIFY(all.contains("/") && all.contains("/proc") && all.contains("/dev"));
    // Nothing inside of a folder where something else opens is counted. This one always has some.
    QCOMPARE(measureFiles(u"/dev"_s, {}, {}, true).bytes, FileSizes().bytes);
}

void StorageTest::places()
{
    QList<StoragePlace> found = Storage::fixedPlaces();
    QVERIFY(!found.isEmpty());
    QVERIFY(found.constFirst().system);
    QVERIFY(found.constFirst().size > 0);
    QVERIFY(found.constFirst().free <= found.constFirst().size);
    QSet<QString> folders;
    for (const StoragePlace &one : std::as_const(found)) {
        folders.insert(one.folder);
        QVERIFY(!one.folder.startsWith("/boot"_L1) && !one.folder.startsWith("/run"_L1));
    }
    QCOMPARE(folders.size(), found.size());

    Storage storage(m_folder->path(), [&found] { return found; });
    QSignalSpy changed(&storage, &Storage::changed);
    storage.look();
    // At once, when the other thread was faster.
    QTRY_COMPARE(changed.count(), 1);
    QCOMPARE(storage.places(), found);
}

void StorageTest::texts_data()
{
    QTest::addColumn<qint64>("bytes");
    QTest::addColumn<QString>("text");
    // As fmtSize of the prototype.
    QTest::newRow("bytes") << 1000LL << u"1000 B"_s;
    QTest::newRow("a little") << 2048LL << u"2,0 KB"_s;
    QTest::newRow("kilobytes") << 20'480LL << u"20 KB"_s;
    QTest::newRow("megabytes") << 2'516'582LL << u"2,4 MB"_s;
    QTest::newRow("many megabytes") << 1'073'000'000LL << u"1023,3 MB"_s;
    // And what a real computer has.
    QTest::newRow("gigabytes") << 442'381'631'488LL << u"412,0 GB"_s;
    QTest::newRow("terabytes") << 2'199'023'255'552LL << u"2,0 TB"_s;
}

void StorageTest::texts()
{
    QLocale::setDefault(QLocale(QLocale::Portuguese, QLocale::Brazil));
    QFETCH(const qint64, bytes);
    QTEST(Storage::text(bytes), "text");
}

QTEST_GUILESS_MAIN(StorageTest)
#include "tst_storage.moc"
