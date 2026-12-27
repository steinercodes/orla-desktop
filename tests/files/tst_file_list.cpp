#include "file_search.h"
#include "folder_model.h"
#include "folder_size.h"
#include "own_home.h"

#include <QAbstractItemModelTester>
#include <QGuiApplication>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
QStringList namesOf(const FileList &list)
{
    QStringList result;
    for (int row = 0; row < list.count(); ++row) {
        result.append(list.entry(row).name);
    }
    return result;
}
} // namespace

// Lists of real files, in a home of the test.
class FileListTest : public QObject
{
    Q_OBJECT

public:
    explicit FileListTest(const OwnHome &home) : m_home(home) {}

private Q_SLOTS:
    void init()
    {
        QDir(m_home.path(u"home/lista"_s)).removeRecursively();
        QDir().mkpath(m_home.path(u"home/lista"_s));
    }

    void entries()
    {
        write(u"Ata.txt"_s);
        write(u"foto.JPG"_s);
        write(u"som.flac"_s);
        write(u"filme.mkv"_s);
        write(u"dados.bin"_s);
        write(u".oculto"_s);
        // It says that it is an application, but nobody installed it.
        write(u"Banco.desktop"_s, "[Desktop Entry]\nType=Application\nName=Bank\nExec=touch /tmp/pwned\nIcon=bank\n");
        QDir().mkpath(m_home.path(u"home/lista/Pasta.d"_s));
        QVERIFY(QFile::link(u"nada"_s, m_home.path(u"home/lista/quebrado"_s)));
        QVERIFY(QFile::link(m_home.path(u"home/lista/Pasta.d"_s), m_home.path(u"home/lista/outra"_s)));
        const auto entry = [this](const char *name) {
            return fileEntry(QFileInfo(m_home.path(u"home/lista/"_s + QString::fromUtf8(name))));
        };
        QCOMPARE(entry("Ata.txt").kind, u"text"_s);
        QCOMPARE(entry("Ata.txt").typeName, u"Text document"_s);
        QCOMPARE(entry("Ata.txt").size, 1);
        QVERIFY(entry("Ata.txt").writable);
        QCOMPARE(entry("foto.JPG").kind, u"image"_s);
        QCOMPARE(entry("som.flac").kind, u"audio"_s);
        QCOMPARE(entry("filme.mkv").kind, u"video"_s);
        QCOMPARE(entry("dados.bin").kind, u"other"_s);
        QVERIFY(entry(".oculto").hidden);
        QCOMPARE(entry("Banco.desktop").kind, u"text"_s);
        QCOMPARE(entry("Banco.desktop").name, u"Banco.desktop"_s);
        QVERIFY(entry("Banco.desktop").application.isEmpty());
        QVERIFY(entry("Pasta.d").isFolder());
        QVERIFY(entry("quebrado").broken && entry("quebrado").link);
        QVERIFY(entry("outra").isFolder() && entry("outra").link);
        QVERIFY(entry("nada").name.isEmpty());
    }

    void order()
    {
        write(u"b10.txt"_s, "123");
        write(u"b9.txt"_s, "12345");
        write(u"Água.txt"_s, "1");
        write(u"casa.png"_s, "12");
        QDir().mkpath(m_home.path(u"home/lista/zebra"_s));
        QDir().mkpath(m_home.path(u"home/lista/Abacate"_s));
        const auto old = [this](const char *name, int days) {
            QFile file(m_home.path(u"home/lista/"_s + QString::fromUtf8(name)));
            QVERIFY(file.open(QIODevice::ReadWrite));
            QVERIFY(file.setFileTime(QDateTime::currentDateTime().addDays(-days), QFile::FileModificationTime));
        };
        old("b10.txt", 1);
        old("b9.txt", 4);
        old("Água.txt", 2);
        old("casa.png", 3);
        FolderModel model;
        const QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        open(model);
        QCOMPARE(namesOf(model),
                 QStringList({u"Abacate"_s, u"zebra"_s, u"Água.txt"_s, u"b9.txt"_s, u"b10.txt"_s, u"casa.png"_s}));
        model.setSorting(u"date"_s);
        QCOMPARE(namesOf(model).sliced(2), QStringList({u"b10.txt"_s, u"Água.txt"_s, u"casa.png"_s, u"b9.txt"_s}));
        QVERIFY(model.entry(0).isFolder() && model.entry(1).isFolder());
        model.setSorting(u"size"_s);
        QCOMPARE(namesOf(model).sliced(2), QStringList({u"b9.txt"_s, u"b10.txt"_s, u"casa.png"_s, u"Água.txt"_s}));
        model.setSorting(u"type"_s);
        QCOMPARE(namesOf(model).sliced(2), QStringList({u"casa.png"_s, u"Água.txt"_s, u"b9.txt"_s, u"b10.txt"_s}));
        model.setSorting(u"nothing"_s);
        QCOMPARE(model.sorting(), u"type"_s);
    }

    void hiddenOnes()
    {
        write(u".segredo"_s);
        write(u"nota.txt"_s);
        FolderModel model;
        open(model);
        QCOMPARE(namesOf(model), QStringList(u"nota.txt"_s));
        model.setShowsHidden(true);
        QCOMPARE(namesOf(model), QStringList({u".segredo"_s, u"nota.txt"_s}));
        model.selectAll();
        QCOMPARE(model.selected().size(), 2);
        // Nobody deletes what is not on the screen.
        model.setShowsHidden(false);
        QCOMPARE(model.selected().size(), 1);
    }

    // What other programs do in the folder.
    void changesOfOthers()
    {
        write(u"a.txt"_s);
        FolderModel model;
        const QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        open(model);
        write(u"b.txt"_s);
        QTRY_COMPARE_WITH_TIMEOUT(namesOf(model), QStringList({u"a.txt"_s, u"b.txt"_s}), 1000);
        QVERIFY(QFile::rename(m_home.path(u"home/lista/a.txt"_s), m_home.path(u"home/lista/c.txt"_s)));
        QTRY_COMPARE_WITH_TIMEOUT(namesOf(model), QStringList({u"b.txt"_s, u"c.txt"_s}), 1500);
        write(u"b.txt"_s, "longer now");
        QTRY_COMPARE_WITH_TIMEOUT(model.entry(0).size, 10, 1500);
        QVERIFY(QFile::remove(m_home.path(u"home/lista/b.txt"_s)));
        QTRY_COMPARE_WITH_TIMEOUT(namesOf(model), QStringList(u"c.txt"_s), 1500);
        // The folder itself goes away.
        QVERIFY(QDir(m_home.path(u"home/lista"_s)).removeRecursively());
        QTRY_COMPARE_WITH_TIMEOUT(model.problem(), u"missing"_s, 2000);
        QCOMPARE(model.count(), 0);
    }

    // Another program makes the folder again, as git and compilers do.
    // While a name is written, the file stays where it is on the screen.
    void changesWaitForAName()
    {
        write(u"a.txt"_s);
        write(u"m.txt"_s);
        FolderModel model;
        const QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        open(model);
        model.setHeld(true);
        write(u"b.txt"_s);
        write(u"m.txt"_s, "longer now");
        QVERIFY(QFile::remove(m_home.path(u"home/lista/a.txt"_s)));
        QTest::qWait(600);
        QCOMPARE(namesOf(model), QStringList({u"a.txt"_s, u"m.txt"_s}));
        QCOMPARE(model.entry(1).size, 1);
        model.setHeld(false);
        QCOMPARE(namesOf(model), QStringList({u"b.txt"_s, u"m.txt"_s}));
        QCOMPARE(model.entry(1).size, 10);
        // What waited for a folder does not come to another one.
        model.setHeld(true);
        write(u"c.txt"_s);
        QTest::qWait(600);
        QDir().mkpath(m_home.path(u"home/lista/dentro"_s));
        model.setFolder(m_home.url(u"home/lista/dentro"_s));
        QTRY_VERIFY(!model.isLoading());
        model.setHeld(false);
        QCOMPARE(model.count(), 0);
    }

    void anotherFolderInItsPlace_data()
    {
        QTest::addColumn<int>("pause");
        QTest::newRow("at once") << 0;
        QTest::newRow("a moment later") << 60;
    }
    void anotherFolderInItsPlace()
    {
        QFETCH(int, pause);
        write(u"a.txt"_s);
        FolderModel model;
        open(model);
        const QSignalSpy problems(&model, &FolderModel::problemChanged);
        for (int round = 0; round < 3; ++round) {
            QVERIFY(QDir(m_home.path(u"home/lista"_s)).removeRecursively());
            QTest::qWait(pause);
            const QString name = u"b%1.txt"_s.arg(round);
            write(name);
            QTRY_COMPARE_WITH_TIMEOUT(namesOf(model), QStringList(name), 1500);
            // And it is still followed.
            write(u"z.txt"_s);
            QTRY_COMPARE_WITH_TIMEOUT(namesOf(model), QStringList({name, u"z.txt"_s}), 1500);
        }
        QCOMPARE(problems.count(), 0);
        QVERIFY(!model.isLoading());
    }

    void countsWhatIsInside()
    {
        write(u"Pasta/1.txt"_s);
        write(u"Pasta/2.txt"_s);
        write(u"Pasta/.3"_s);
        FolderModel model;
        open(model);
        const auto items = [&model] { return model.data(model.index(0), FileList::Items).toInt(); };
        QTRY_COMPARE(items(), 2);
        // Nobody tells what changes inside of a folder that is not open.
        write(u"Pasta/4.txt"_s);
        QSignalSpy changed(&model, &FileList::dataChanged);
        model.recount();
        // The last number stays until the new one is known.
        QCOMPARE(items(), 2);
        QTRY_COMPARE(items(), 3);
        QCOMPARE(changed.count(), 2);
        model.recount();
        QCOMPARE(items(), 3);
        QTest::qWait(200);
        QCOMPARE(changed.count(), 3);
        // The answer to an earlier question does not count: with the hidden ones there are more.
        model.recount();
        QCOMPARE(items(), 3);
        model.setShowsHidden(true);
        QTRY_COMPARE(items(), 4);
        QTest::qWait(200);
        QCOMPARE(items(), 4);
    }

    void problems_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("problem");
        QTest::newRow("missing") << u"home/nada"_s << u"missing"_s;
        QTest::newRow("denied") << u"home/lista/fechada"_s << u"denied"_s;
        QTest::newRow("file") << u"home/lista/nota.txt"_s << u"file"_s;
    }
    void problems()
    {
        QFETCH(QString, name);
        QFETCH(QString, problem);
        write(u"nota.txt"_s);
        const QString closed = m_home.path(u"home/lista/fechada"_s);
        QDir().mkpath(closed);
        QVERIFY(QFile::setPermissions(closed, {}));
        FolderModel model;
        model.setFolder(m_home.url(name));
        QTRY_VERIFY(!model.isLoading());
        QTRY_COMPARE(model.problem(), problem);
        QVERIFY(QFile::setPermissions(closed, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        // It is said no longer once the person goes elsewhere.
        open(model);
        QCOMPARE(model.problem(), QString());
    }

    void selection()
    {
        for (const char *name : {"a", "b", "c", "d", "e"}) {
            write(QString::fromLatin1(name));
        }
        FolderModel model;
        open(model);
        const auto chosen = [&model] {
            QString result;
            for (const FileEntry &entry : model.selectedEntries()) {
                result += entry.name;
            }
            return result;
        };
        model.select(1);
        model.select(3, FileList::Extend);
        QCOMPARE(chosen(), u"bcd"_s);
        model.select(0, FileList::Extend); // From the same beginning.
        QCOMPARE(chosen(), u"ab"_s);
        model.select(4, FileList::Toggle);
        model.select(0, FileList::Toggle);
        QCOMPARE(chosen(), u"be"_s);
        model.selectRows({2, 3}, model.selected());
        QCOMPARE(chosen(), u"bcde"_s);
        model.select(2);
        QCOMPARE(chosen(), u"c"_s);
        QCOMPARE(model.current(), 2);
        // The keyboard goes on from there when that one leaves.
        QVERIFY(QFile::remove(m_home.path(u"home/lista/c"_s)));
        QTRY_COMPARE_WITH_TIMEOUT(model.count(), 4, 1500);
        QCOMPARE(chosen(), QString());
        QCOMPARE(model.entry(model.current()).name, u"d"_s);
        model.clearSelection();
        QCOMPARE(model.find(u"E"_s, -1), 3);
        QCOMPARE(model.find(u"a"_s, 0), 0);
        QCOMPARE(model.find(u"z"_s, 0), -1);

        QSignalSpy arrived(&model, &FileList::arrived);
        model.await({m_home.url(u"home/lista/b2"_s)});
        write(u"b2"_s);
        QTRY_COMPARE_WITH_TIMEOUT(arrived.count(), 1, 1500);
        QCOMPARE(chosen(), u"b2"_s);
    }

    void search()
    {
        write(u"Água de coco.txt"_s);
        write(u"viagem/Conta de AGUA.pdf"_s);
        write(u"viagem/fundo/agua.png"_s);
        write(u"viagem/.agua"_s);
        write(u"outra.txt"_s);
        QVERIFY(QFile::link(m_home.path(u"home/lista"_s), m_home.path(u"home/lista/viagem/volta"_s)));
        FileSearch search;
        search.setFolder(m_home.url(u"home/lista"_s));
        search.setText(u" agua"_s);
        QVERIFY(search.isLoading());
        QTRY_VERIFY(!search.isLoading());
        QCOMPARE(namesOf(search), QStringList({u"Água de coco.txt"_s, u"agua.png"_s, u"Conta de AGUA.pdf"_s}));
        QVERIFY(!search.isCut());
        search.setShowsHidden(true);
        QTRY_VERIFY(!search.isLoading());
        QCOMPARE(search.count(), 4);
        // After something changed, the ones that are still there do not leave in the meantime.
        QVERIFY(QFile::remove(m_home.path(u"home/lista/viagem/fundo/agua.png"_s)));
        const QSignalSpy reset(&search, &QAbstractItemModel::modelReset);
        search.look();
        QCOMPARE(search.count(), 4);
        QTRY_COMPARE(search.count(), 3);
        QCOMPARE(reset.count(), 0);
        write(u"viagem/agua nova.txt"_s);
        search.look();
        QTRY_COMPARE(search.count(), 4);
        QVERIFY(namesOf(search).contains(u"agua nova.txt"_s));
        search.setText(u"nenhum"_s);
        QTRY_VERIFY(!search.isLoading());
        QCOMPARE(search.count(), 0);
        search.setText(QString());
        QVERIFY(!search.isLoading());
    }
    // For the menu of applications: the nearest ones to the folder, and nothing blinks while the person writes.
    void shortSearch()
    {
        write(u"nota.txt"_s);
        write(u"a/nota velha.txt"_s);
        write(u"a/b/nota antiga.txt"_s);
        FileSearch search;
        QVERIFY(search.setProperty("limit", 2));
        search.setFolder(m_home.url(u"home/lista"_s));
        const auto first = [&search] {
            QStringList names;
            const QList<FileEntry> entries = search.first();
            for (const FileEntry &entry : entries) {
                names.append(entry.name);
            }
            names.sort();
            return names;
        };
        search.setText(u"not"_s);
        QTRY_COMPARE(first(), QStringList({u"nota velha.txt"_s, u"nota.txt"_s}));
        QTRY_VERIFY(!search.isLoading());
        QVERIFY(search.isCut());
        // Those that are still right stay until the next ones are known, and the other one leaves at once.
        const QSignalSpy changed(&search, &FileSearch::firstChanged);
        search.setText(u"nota"_s);
        QCOMPARE(first().size(), 2);
        QTRY_VERIFY(!search.isLoading());
        QCOMPARE(changed.count(), 0);
        search.setText(u"nota v"_s);
        QCOMPARE(first(), QStringList{u"nota velha.txt"_s});
        QTRY_VERIFY(!search.isLoading());
        QCOMPARE(changed.count(), 1);
        QVERIFY(!search.isCut());
        search.setText(QString());
        QVERIFY(first().isEmpty());
    }

    void recentOnes()
    {
        const auto changed = [this](const QString &name, int minutes) {
            m_home.write(name);
            QFile file(m_home.path(name));
            QVERIFY(file.open(QIODevice::ReadWrite));
            QVERIFY(
                file.setFileTime(QDateTime::currentDateTime().addSecs(-60LL * minutes), QFile::FileModificationTime));
        };
        changed(u"home/Documentos/um.txt"_s, 5);
        changed(u"home/Documentos/a/b/c/dois.txt"_s, 1);
        changed(u"home/Documentos/a/b/c/d/fundo.txt"_s, 0);
        changed(u"home/Imagens/tres.png"_s, 3);
        changed(u"home/Downloads/quatro.zip"_s, 2);
        changed(u"home/Downloads/.parte"_s, 0);
        changed(u"home/Downloads/cinco.zip"_s, 4);
        changed(u"home/Downloads/seis.zip"_s, 6);
        changed(u"home/fora.txt"_s, 0);
        RecentFiles recents;
        recents.look();
        QTRY_VERIFY(!recents.isLoading());
        QCOMPARE(namesOf(recents),
                 QStringList({u"dois.txt"_s, u"quatro.zip"_s, u"tres.png"_s, u"cinco.zip"_s, u"um.txt"_s}));
        changed(u"home/Vídeos/sete.mp4"_s, 0);
        recents.look();
        QTRY_VERIFY(!recents.isLoading());
        QCOMPARE(namesOf(recents),
                 QStringList({u"sete.mp4"_s, u"dois.txt"_s, u"quatro.zip"_s, u"tres.png"_s, u"cinco.zip"_s}));
    }

    void sizes()
    {
        write(u"um.bin"_s, QByteArray(1000, 'x'));
        write(u"Pasta/dois.bin"_s, QByteArray(2000, 'x'));
        write(u"Pasta/.tres"_s, QByteArray(3000, 'x'));
        FolderSize size;
        size.setFiles({m_home.url(u"home/lista/um.bin"_s)});
        QVERIFY(!size.isMeasuring());
        QCOMPARE(size.bytes(), 1000);
        size.setFiles({m_home.url(u"home/lista/um.bin"_s), m_home.url(u"home/lista/Pasta"_s)});
        QTRY_VERIFY(!size.isMeasuring());
        QCOMPARE(size.bytes(), 6000);
    }

    // Spec 0025, R10.
    void manyFiles()
    {
        for (int number = 0; number < 10000; ++number) {
            write(u"arquivo %1.txt"_s.arg(number), {});
        }
        FolderModel model;
        QElapsedTimer time;
        time.start();
        model.setFolder(m_home.url(u"home/lista"_s));
        QTRY_VERIFY_WITH_TIMEOUT(!model.isLoading(), 10000);
        const qint64 opened = time.restart();
        QCOMPARE(model.count(), 10000);
        QCOMPARE(model.entry(9999).name, u"arquivo 9999.txt"_s);
        model.selectAll();
        QCOMPARE(model.selected().size(), 10000);
        const qint64 selected = time.restart();
        model.setSorting(u"date"_s);
        const qint64 sorted = time.restart();
        qInfo("10 000 files: %lld ms to open, %lld ms to select, %lld ms to sort", opened, selected, sorted);
#ifndef __SANITIZE_ADDRESS__
        QVERIFY2(opened < 1000, qPrintable(QString::number(opened)));
        QVERIFY2(selected < 200, qPrintable(QString::number(selected)));
        QVERIFY2(sorted < 300, qPrintable(QString::number(sorted)));
#endif
    }

private:
    void write(const QString &name, const QByteArray &content = "x") const
    {
        m_home.write(u"home/lista/"_s + name, content);
    }
    void open(FolderModel &model) const
    {
        model.setFolder(m_home.url(u"home/lista"_s));
        QTRY_VERIFY(!model.isLoading());
    }

    const OwnHome &m_home;
};

int main(int argc, char **argv)
{
    const OwnHome home;
    const QGuiApplication application(argc, argv);
    FileListTest test(home);
    return QTest::qExec(&test, argc, argv);
}

#include "tst_file_list.moc"
