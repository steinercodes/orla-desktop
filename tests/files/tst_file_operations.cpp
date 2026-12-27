#include "file_operations.h"
#include "folder_model.h"
#include "own_home.h"
#include "places.h"

#include <QGuiApplication>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

using namespace Orla;
using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

// Real copies, moves and deletions, in a home and with a trash of the test.
class FileOperationsTest : public QObject
{
    Q_OBJECT

public:
    explicit FileOperationsTest(const OwnHome &home) : m_home(home) {}

private Q_SLOTS:
    void init()
    {
        for (const char *name : {"de", "para"}) {
            const QString folder = m_home.path(u"home/"_s + QString::fromLatin1(name));
            QFile::setPermissions(folder, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
            QDir(folder).removeRecursively();
            QDir().mkpath(folder);
        }
        m_files = std::make_unique<FileOperations>();
        m_made = std::make_unique<QSignalSpy>(m_files.get(), &FileOperations::made);
        m_failed = std::make_unique<QSignalSpy>(m_files.get(), &FileOperations::failed);
        m_asked = std::make_unique<QSignalSpy>(m_files.get(), &FileOperations::questionChanged);
    }

    void copies()
    {
        m_home.write(u"home/de/nota.txt"_s, "one");
        m_home.write(u"home/de/Pasta/dentro/x.txt"_s, "two");
        QVERIFY(QFile::link(u"nota.txt"_s, m_home.path(u"home/de/ligação"_s)));
        m_files->copy({url("de/nota.txt"), url("de/Pasta"), url("de/ligação")}, url("para"));
        QTRY_COMPARE(m_made->count(), 1);
        QCOMPARE(m_home.names(u"home/para"_s), QStringList({u"ligação"_s, u"nota.txt"_s, u"Pasta"_s}));
        QCOMPARE(m_home.read(u"home/para/nota.txt"_s), "one");
        QCOMPARE(m_home.read(u"home/para/Pasta/dentro/x.txt"_s), "two");
        // The link itself, and not what it leads to.
        QCOMPARE(QFile::symLinkTarget(m_home.path(u"home/para/ligação"_s)), m_home.path(u"home/para/nota.txt"_s));
        // Only what was asked for, to be selected.
        QCOMPARE(
            QSet(m_made->at(0).at(0).value<QList<QUrl>>().cbegin(), m_made->at(0).at(0).value<QList<QUrl>>().cend()),
            QSet({url("para/nota.txt"), url("para/Pasta"), url("para/ligação")}));
        QVERIFY(m_failed->isEmpty());
        QCOMPARE(m_home.names(u"home/de"_s).size(), 3);
    }

    void moves()
    {
        m_home.write(u"home/de/nota.txt"_s, "one");
        m_home.write(u"home/de/Pasta/x.txt"_s, "two");
        m_files->move({url("de/nota.txt"), url("de/Pasta")}, url("para"));
        QTRY_COMPARE(m_made->count(), 1);
        QCOMPARE(m_home.names(u"home/para"_s), QStringList({u"nota.txt"_s, u"Pasta"_s}));
        QVERIFY(m_home.names(u"home/de"_s).isEmpty());
        // To where it already is.
        m_files->move({url("para/nota.txt")}, url("para"));
        QTest::qWait(300);
        QCOMPARE(m_home.names(u"home/para"_s), QStringList({u"nota.txt"_s, u"Pasta"_s}));
        QVERIFY(m_asked->isEmpty());
    }

    void sameFolder()
    {
        m_home.write(u"home/de/nota.txt"_s, "one");
        m_files->copy({url("de/nota.txt")}, url("de"));
        QTRY_COMPARE(m_made->count(), 1);
        m_files->duplicate({url("de/nota.txt")});
        QTRY_COMPARE(m_made->count(), 2);
        QCOMPARE(m_home.names(u"home/de"_s), QStringList({u"nota 2.txt"_s, u"nota 3.txt"_s, u"nota.txt"_s}));
        QCOMPARE(m_made->at(1).at(0).value<QList<QUrl>>(), QList({url("de/nota 3.txt")}));
        QVERIFY(m_asked->isEmpty());
    }

    // Spec 0025, R4.
    void conflict_data()
    {
        QTest::addColumn<bool>("moving");
        QTest::addColumn<QString>("decision");
        QTest::addColumn<QStringList>("there");
        QTest::addColumn<QByteArray>("content");
        for (const bool moving : {false, true}) {
            const auto name = [moving](const char *decision) {
                return QByteArray(moving ? "move " : "copy ") + decision;
            };
            QTest::newRow(name("both").constData())
                << moving << u"both"_s << QStringList{u"nota 2.txt"_s, u"nota.txt"_s} << QByteArray("old");
            QTest::newRow(name("replace").constData())
                << moving << u"replace"_s << QStringList{u"nota.txt"_s} << QByteArray("new");
            QTest::newRow(name("skip").constData())
                << moving << u"skip"_s << QStringList{u"nota.txt"_s} << QByteArray("old");
            QTest::newRow(name("stop").constData())
                << moving << u"stop"_s << QStringList{u"nota.txt"_s} << QByteArray("old");
        }
    }
    void conflict()
    {
        QFETCH(bool, moving);
        QFETCH(QString, decision);
        QFETCH(QStringList, there);
        QFETCH(QByteArray, content);
        m_home.write(u"home/de/nota.txt"_s, "new");
        m_home.write(u"home/de/outra.txt"_s, "other");
        m_home.write(u"home/para/nota.txt"_s, "old");
        const QList<QUrl> files{url("de/nota.txt"), url("de/outra.txt")};
        moving ? m_files->move(files, url("para")) : m_files->copy(files, url("para"));
        QTRY_COMPARE(m_files->question().kind, u"conflict"_s);
        const FileQuestion question = m_files->question();
        QCOMPARE(question.from.url, url("de/nota.txt"));
        QCOMPARE(question.to.url, url("para/nota.txt"));
        QCOMPARE(question.freeName, u"nota 2.txt"_s);
        QVERIFY(question.canReplace && question.canSkip && question.many);
        // Nothing changes while nobody answers.
        QCOMPARE(m_home.read(u"home/para/nota.txt"_s), "old");
        QVERIFY(m_home.has(u"home/de/nota.txt"_s));
        m_files->answer(decision);
        QCOMPARE(m_files->question().kind, QString());
        if (decision != "stop"_L1) {
            there.append(u"outra.txt"_s);
            QTRY_COMPARE(m_home.names(u"home/para"_s), there);
        } else {
            QTest::qWait(300);
        }
        QTRY_COMPARE(m_home.read(u"home/para/nota.txt"_s), content);
        const bool left = moving && (decision == "both"_L1 || decision == "replace"_L1);
        QTRY_COMPARE(m_home.has(u"home/de/nota.txt"_s), !left);
        QVERIFY(m_failed->isEmpty());
    }

    void conflictForAll()
    {
        for (const char *name : {"a.txt", "b.txt", "c.txt"}) {
            m_home.write(u"home/de/"_s + QString::fromLatin1(name), "new");
            m_home.write(u"home/para/"_s + QString::fromLatin1(name), "old");
        }
        m_files->copy({url("de/a.txt"), url("de/b.txt"), url("de/c.txt")}, url("para"));
        QTRY_COMPARE(m_files->question().from.name, u"a.txt"_s);
        m_files->answer(u"skip"_s);
        QTRY_COMPARE(m_files->question().from.name, u"b.txt"_s);
        m_files->answer(u"both"_s, true);
        QTRY_COMPARE(m_made->count(), 1);
        QCOMPARE(m_home.names(u"home/para"_s),
                 QStringList({u"a.txt"_s, u"b 2.txt"_s, u"b.txt"_s, u"c 2.txt"_s, u"c.txt"_s}));
        QCOMPARE(m_home.read(u"home/para/c.txt"_s), "old");
        // Only of that operation.
        m_files->copy({url("de/a.txt")}, url("para"));
        QTRY_COMPARE(m_files->question().from.name, u"a.txt"_s);
        QVERIFY(!m_files->question().many);
        m_files->answer(u"stop"_s);
    }

    void foldersTogether()
    {
        m_home.write(u"home/de/Fotos/nova.png"_s, "new");
        m_home.write(u"home/de/Fotos/igual.png"_s, "new");
        m_home.write(u"home/para/Fotos/antiga.png"_s, "old");
        m_home.write(u"home/para/Fotos/igual.png"_s, "old");
        m_files->copy({url("de/Fotos")}, url("para"));
        QTRY_COMPARE(m_files->question().kind, u"conflict"_s);
        QVERIFY(m_files->question().from.isFolder() && m_files->question().to.isFolder());
        QCOMPARE(m_files->question().freeName, u"Fotos 2"_s);
        m_files->answer(u"replace"_s);
        // What is inside still has its own question.
        QTRY_COMPARE(m_files->question().from.name, u"igual.png"_s);
        m_files->answer(u"skip"_s);
        QTRY_COMPARE(m_made->count(), 1);
        QCOMPARE(m_home.names(u"home/para/Fotos"_s), QStringList({u"antiga.png"_s, u"igual.png"_s, u"nova.png"_s}));
        QCOMPARE(m_home.read(u"home/para/Fotos/igual.png"_s), "old");
    }

    // That folders are joined without another question does not say that the files inside of them can be lost.
    void foldersTogetherForAll()
    {
        for (const QString &folder : {u"Docs"_s, u"Fotos"_s}) {
            m_home.write(u"home/de/%1/nova.png"_s.arg(folder), "new");
            m_home.write(u"home/de/%1/igual.png"_s.arg(folder), "new");
            m_home.write(u"home/para/%1/igual.png"_s.arg(folder), "old");
        }
        m_files->copy({url("de/Docs"), url("de/Fotos")}, url("para"));
        QTRY_VERIFY(m_files->question().from.isFolder());
        m_files->answer(u"replace"_s, true);
        QTRY_COMPARE(m_files->question().from.name, u"igual.png"_s);
        m_files->answer(u"skip"_s, true);
        QTRY_COMPARE(m_made->count(), 1);
        for (const QString &folder : {u"Docs"_s, u"Fotos"_s}) {
            QCOMPARE(m_home.read(u"home/para/%1/igual.png"_s.arg(folder)), "old");
            QCOMPARE(m_home.read(u"home/para/%1/nova.png"_s.arg(folder)), "new");
        }
    }

    void folderAndFile()
    {
        m_home.write(u"home/de/coisa"_s, "file");
        m_home.write(u"home/para/coisa/dentro.txt"_s, "old");
        m_files->copy({url("de/coisa")}, url("para"));
        QTRY_COMPARE(m_files->question().kind, u"conflict"_s);
        QVERIFY(!m_files->question().canReplace);
        m_files->answer(u"both"_s);
        QTRY_COMPARE(m_home.names(u"home/para"_s), QStringList({u"coisa"_s, u"coisa 2"_s}));
        QCOMPARE(m_home.read(u"home/para/coisa/dentro.txt"_s), "old");
    }

    // Spec 0025, R6.
    void intoItself()
    {
        m_home.write(u"home/de/Pasta/x.txt"_s);
        QDir().mkpath(m_home.path(u"home/de/Pasta/dentro"_s));
        QVERIFY(!FileOperations::canPut({url("de/Pasta")}, url("de/Pasta/dentro")));
        QVERIFY(!FileOperations::canPut({url("de/Pasta")}, url("de/Pasta")));
        QVERIFY(FileOperations::canPut({url("de/Pasta")}, url("para")));
        m_files->copy({url("de/Pasta")}, url("de/Pasta/dentro"));
        m_files->move({url("de/Pasta")}, url("de/Pasta/dentro"));
        QCOMPARE(m_failed->count(), 2);
        QCOMPARE(m_failed->at(1).at(0).toString(), u"A folder does not fit inside of itself"_s);
        QCOMPARE(m_home.names(u"home/de/Pasta"_s), QStringList({u"dentro"_s, u"x.txt"_s}));
    }
    void withoutPermission()
    {
        m_home.write(u"home/de/nota.txt"_s, "one");
        QVERIFY(QFile::setPermissions(m_home.path(u"home/para"_s), QFile::ReadOwner | QFile::ExeOwner));
        m_files->move({url("de/nota.txt")}, url("para"));
        QTRY_VERIFY(m_failed->count() == 1 || !m_files->question().kind.isEmpty());
        const QString reason = m_failed->isEmpty() ? m_files->question().reason : m_failed->at(0).at(0).toString();
        QVERIFY2(!reason.isEmpty(), "nothing was said");
        qInfo("%s", qPrintable(reason));
        m_files->answer(u"stop"_s);
        QCOMPARE(m_home.read(u"home/de/nota.txt"_s), "one");
        m_failed->clear();
        m_files->createFolder(url("para"), u"Nova"_s);
        QTRY_COMPARE(m_failed->count(), 1);
        QCOMPARE(m_failed->at(0).at(0).toString(), u"You do not have permission for “Nova”"_s);
    }
    void sourceThatIsGone()
    {
        m_files->copy({url("de/nada.txt")}, url("para"));
        QTRY_VERIFY(m_failed->count() == 1 || !m_files->question().kind.isEmpty());
        if (m_failed->isEmpty()) {
            m_files->answer(u"stop"_s);
        } else {
            QCOMPARE(m_failed->at(0).at(0).toString(), u"“nada.txt” is not there anymore"_s);
        }
        QVERIFY(m_home.names(u"home/para"_s).isEmpty());
    }
    void fullDisc()
    {
        const QUrl small = QUrl::fromLocalFile(u"/mnt"_s);
        m_home.write(u"home/de/grande.bin"_s, QByteArray(qsizetype(8) * 1024 * 1024, 'x'));
        m_files->move({url("de/grande.bin")}, small);
        QTRY_VERIFY_WITH_TIMEOUT(m_failed->count() == 1 || !m_files->question().kind.isEmpty(), 10000);
        const QString reason = m_failed->isEmpty() ? m_files->question().reason : m_failed->at(0).at(0).toString();
        qInfo("%s", qPrintable(reason));
        QCOMPARE(reason, u"There is not enough space on this disc"_s);
        m_files->answer(u"stop"_s);
        QCOMPARE(QFileInfo(m_home.path(u"home/de/grande.bin"_s)).size(), 8 * 1024 * 1024);
        QTRY_VERIFY(QDir(u"/mnt"_s).entryList(QDir::Files | QDir::Hidden).isEmpty());
    }

    // Spec 0025, R7.
    void otherDisc()
    {
        const QUrl other = QUrl::fromLocalFile(u"/mnt"_s);
        struct stat here{};
        struct stat there{};
        QVERIFY(stat("/mnt", &there) == 0 && stat(qPrintable(m_home.path(u"home"_s)), &here) == 0);
        QVERIFY(here.st_dev != there.st_dev);
        m_home.write(u"home/de/Pasta/um.txt"_s, "one");
        m_home.write(u"home/de/Pasta/dois.txt"_s, "two");
        m_files->move({url("de/Pasta")}, other);
        QTRY_COMPARE(m_made->count(), 1);
        QCOMPARE(QDir(u"/mnt/Pasta"_s).entryList(QDir::Files), QStringList({u"dois.txt"_s, u"um.txt"_s}));
        QTRY_VERIFY(!m_home.has(u"home/de/Pasta"_s));
        QVERIFY(QDir(u"/mnt/Pasta"_s).removeRecursively());
    }
    void cancelled()
    {
        const QByteArray large(qsizetype(64) * 1024 * 1024, 'x');
        constexpr int many = 12;
        for (int number = 0; number < many; ++number) {
            m_home.write(u"home/de/Pasta/%1.bin"_s.arg(number), large);
        }
        m_files->setPatience(0ms);
        m_files->move({url("de/Pasta")}, QUrl::fromLocalFile(u"/mnt"_s)); // It is larger than that disc.
        while (!m_files->isBusy()) {
            QCoreApplication::processEvents();
        }
        QCOMPARE(m_files->task(), u"move"_s);
        QVERIFY(m_files->progress() >= -1 && m_files->progress() <= 1);
        m_files->cancel();
        QTRY_VERIFY(!m_files->isBusy());
        QCOMPARE(m_home.names(u"home/de/Pasta"_s).size(), many);
        for (int number = 0; number < many; ++number) {
            QCOMPARE(QFileInfo(m_home.path(u"home/de/Pasta/%1.bin"_s.arg(number))).size(), large.size());
        }
        QVERIFY(m_failed->isEmpty());
        // Nothing that looks whole is not.
        QTRY_VERIFY(QDir(u"/mnt/Pasta"_s).entryList({u"*.bin"_s}, QDir::Files).isEmpty());
        QDir(u"/mnt/Pasta"_s).removeRecursively();
    }
    void cancelledQuestion()
    {
        m_home.write(u"home/de/nota.txt"_s, "new");
        m_home.write(u"home/para/nota.txt"_s, "old");
        m_files->setPatience(0ms);
        m_files->move({url("de/nota.txt")}, url("para"));
        QTRY_COMPARE(m_files->question().kind, u"conflict"_s);
        QTRY_VERIFY(m_files->isBusy());
        m_files->cancel();
        QTRY_COMPARE(m_files->question().kind, QString());
        QVERIFY(!m_files->isBusy());
        m_files->answer(u"replace"_s); // Too late.
        QTest::qWait(200);
        QCOMPARE(m_home.read(u"home/de/nota.txt"_s), "new");
        QCOMPARE(m_home.read(u"home/para/nota.txt"_s), "old");
        QVERIFY(m_failed->isEmpty());
    }

    // As in the results of a search, that have more than one folder.
    void severalFolders()
    {
        m_home.write(u"home/de/nota.txt"_s, "one");
        m_home.write(u"home/para/outra.txt"_s, "two");
        m_files->duplicate({url("de/nota.txt"), url("para/outra.txt")});
        QTRY_COMPARE(m_made->count(), 2);
        QCOMPARE(m_home.names(u"home/de"_s), QStringList({u"nota 2.txt"_s, u"nota.txt"_s}));
        QCOMPARE(m_home.names(u"home/para"_s), QStringList({u"outra 2.txt"_s, u"outra.txt"_s}));
    }

    // A search also finds what is inside of a folder that it found.
    void folderAndWhatIsInside()
    {
        m_home.write(u"home/de/Viagem/Viagem.txt"_s, "one");
        m_files->move({url("de/Viagem"), url("de/Viagem/Viagem.txt")}, url("para"));
        QTRY_COMPARE(m_made->count(), 1);
        QCOMPARE(m_home.names(u"home/para"_s), QStringList{u"Viagem"_s});
        QCOMPARE(m_home.read(u"home/para/Viagem/Viagem.txt"_s), "one");
        QSignalSpy trashed(m_files.get(), &FileOperations::trashed);
        m_files->trash({url("para/Viagem/Viagem.txt"), url("para/Viagem")});
        QTRY_COMPARE(trashed.count(), 1);
        QVERIFY(m_home.names(u"home/para"_s).isEmpty());
        QVERIFY(m_failed->isEmpty());
        QCOMPARE(m_home.read(u"home/.local/share/Trash/files/Viagem/Viagem.txt"_s), "one");
        QSignalSpy erased(m_files.get(), &FileOperations::erased);
        m_files->emptyTrash();
        QTRY_COMPARE(erased.count(), 1);
    }

    // The same folder by another way, and a second name of the same file. Neither may lose what is there.
    void sameByAnotherWay()
    {
        m_home.write(u"home/de/nota.txt"_s, "one");
        const QString way = m_home.path(u"home/caminho"_s);
        QVERIFY(QFile::link(m_home.path(u"home/de"_s), way));
        const auto done = qScopeGuard([&way] { QFile::remove(way); });
        m_files->move({url("caminho/nota.txt")}, url("de"));
        QTest::qWait(300);
        QVERIFY(m_asked->isEmpty() && m_failed->isEmpty());
        QCOMPARE(m_home.names(u"home/de"_s), QStringList{u"nota.txt"_s});
        // A copy gets another name, as in its own folder.
        m_files->copy({url("caminho/nota.txt")}, url("de"));
        QTRY_COMPARE(m_made->count(), 1);
        QVERIFY(m_asked->isEmpty());
        QCOMPARE(m_home.names(u"home/de"_s), QStringList({u"nota 2.txt"_s, u"nota.txt"_s}));
        QCOMPARE(m_home.read(u"home/de/nota.txt"_s), "one");
        // Another name for the same content is not the same name with other capitals.
        QCOMPARE(link(QFile::encodeName(m_home.path(u"home/de/nota.txt"_s)).constData(),
                      QFile::encodeName(m_home.path(u"home/de/igual.txt"_s)).constData()),
                 0);
        m_files->rename(url("de/nota.txt"), u"igual.txt"_s);
        QTRY_COMPARE(m_made->count(), 2);
        QCOMPARE(m_home.names(u"home/de"_s), QStringList({u"igual 2.txt"_s, u"igual.txt"_s, u"nota 2.txt"_s}));
    }

    // A disc of another system, with letters that this one does not have.
    void unreadableName()
    {
        const QByteArray name = QFile::encodeName(m_home.path(u"home/de/"_s)) + "caf\xe9.txt";
        const int file = open(name.constData(), O_CREAT | O_WRONLY | O_CLOEXEC, 0600);
        QVERIFY(file >= 0);
        ::close(file);
        FolderModel model;
        model.setFolder(url("de"));
        QTRY_COMPARE(model.count(), 1);
        const FileEntry entry = model.entry(0);
        QCOMPARE(entry.typeName, u"Name that cannot be read"_s);
        QVERIFY(entry.name.startsWith("caf"_L1) && !entry.writable);
        m_files->trash({entry.url});
        QTRY_COMPARE(m_failed->count(), 1);
        QVERIFY2(m_failed->at(0).at(0).toString().startsWith("Orla cannot read the name"_L1),
                 qPrintable(m_failed->at(0).at(0).toString()));
        QCOMPARE(access(name.constData(), F_OK), 0);
        QCOMPARE(unlink(name.constData()), 0);
    }

    void names()
    {
        QSignalSpy created(m_files.get(), &FileOperations::created);
        m_files->createFolder(url("para"), u"Nova pasta"_s);
        QTRY_COMPARE(created.count(), 1);
        m_files->createFolder(url("para"), u"Nova pasta"_s);
        QTRY_COMPARE(created.count(), 2);
        QCOMPARE(created.at(1).at(0).toUrl(), url("para/Nova pasta 2"));
        m_files->createText(url("para"), u"Novo documento.txt"_s);
        QTRY_COMPARE(created.count(), 3);
        QCOMPARE(m_home.read(u"home/para/Novo documento.txt"_s), "");

        m_files->rename(url("para/Nova pasta"), u"Contas 1/2 "_s);
        QTRY_COMPARE(m_made->count(), 1);
        QVERIFY(m_home.has(u"home/para/Contas 1-2"_s));
        m_files->rename(url("para/Contas 1-2"), u"Nova pasta 2"_s); // Taken.
        QTRY_COMPARE(m_made->count(), 2);
        QVERIFY(m_home.has(u"home/para/Nova pasta 2"_s) && m_home.has(u"home/para/Nova pasta 2 2"_s));
        m_files->rename(url("para/Novo documento.txt"), u"  "_s);
        m_files->rename(url("para/Novo documento.txt"), u"Novo documento.txt"_s);
        m_files->rename(url("para/Novo documento.txt"), u"NOVO documento.txt"_s);
        QTRY_COMPARE(m_made->count(), 3);
        QVERIFY(m_home.has(u"home/para/NOVO documento.txt"_s) && !m_home.has(u"home/para/Novo documento.txt"_s));
        QVERIFY(m_failed->isEmpty());
    }
    void placesStay()
    {
        const Places places;
        const QUrl documents = places.folder(u"documents"_s);
        m_files->rename(documents, u"Papéis"_s);
        m_files->move({documents}, url("para"));
        m_files->trash({documents, Places::home()});
        m_files->erase({documents, Places::trash()});
        QTest::qWait(300);
        QVERIFY(QFileInfo(documents.toLocalFile()).isDir());
        QVERIFY(m_failed->isEmpty());
    }

    // Spec 0025, R5: the trash of freedesktop, which every program of the computer shares.
    void trash()
    {
        m_home.write(u"home/de/Relatório.txt"_s, "draft");
        m_home.write(u"home/de/Pasta/x.txt"_s, "inside");
        QSignalSpy trashed(m_files.get(), &FileOperations::trashed);
        m_files->trash({url("de/Relatório.txt"), url("de/Pasta")});
        QTRY_COMPARE(trashed.count(), 1);
        QCOMPARE(trashed.at(0).at(0).toInt(), 2);
        QVERIFY(m_home.names(u"home/de"_s).isEmpty());
        const QString trash = u"home/.local/share/Trash/"_s;
        QCOMPARE(m_home.names(trash + "files"_L1), QStringList({u"Pasta"_s, u"Relatório.txt"_s}));
        QCOMPARE(m_home.read(trash + u"files/Relatório.txt"_s), "draft");
        QVERIFY(m_home.read(trash + u"info/Relatório.txt.trashinfo"_s)
                    .contains("Path=" + QUrl::toPercentEncoding(m_home.path(u"home/de/Relatório.txt"_s), "/")));

        FolderModel model;
        model.setFolder(Places::trash());
        QTRY_COMPARE(model.count(), 2);
        const FileEntry folder = model.entry(0);
        const FileEntry file = model.entry(1);
        QCOMPARE(folder.name, u"Pasta"_s);
        QVERIFY(folder.isFolder());
        QCOMPARE(file.name, u"Relatório.txt"_s);
        QCOMPARE(file.kind, u"text"_s);
        QCOMPARE(file.path, m_home.path(u"home/de/Relatório.txt"_s));
        QVERIFY(Places::isInTrash(file.url));

        // Back to where it was, beside what took its place.
        m_home.write(u"home/de/Relatório.txt"_s, "another");
        m_files->restore({file});
        QTRY_COMPARE(m_home.names(u"home/de"_s), QStringList({u"Relatório 2.txt"_s, u"Relatório.txt"_s}));
        QCOMPARE(m_home.read(u"home/de/Relatório 2.txt"_s), "draft");
        QTRY_COMPARE(model.count(), 1);

        // Its folder is gone.
        QSignalSpy elsewhere(m_files.get(), &FileOperations::restoredElsewhere);
        QVERIFY(QDir(m_home.path(u"home/de"_s)).removeRecursively());
        m_files->restore({folder});
        QTRY_COMPARE(m_home.read(u"home/Documentos/Pasta/x.txt"_s), "inside");
        QCOMPARE(elsewhere.count(), 1);
        QCOMPARE(elsewhere.at(0).at(0).toString(), u"Documents"_s);
        QTRY_COMPARE(model.count(), 0);
        QVERIFY(!m_home.has(u"home/de"_s));
        QVERIFY(QDir(m_home.path(u"home/Documentos/Pasta"_s)).removeRecursively());
    }
    void trashOfOthers()
    {
        // As a program of GNOME does it.
        FolderModel model;
        model.setFolder(Places::trash());
        QTRY_VERIFY(!model.isLoading());
        QCOMPARE(model.count(), 0);
        m_home.write(u"home/.local/share/Trash/info/foto.png.trashinfo"_s,
                     "[Trash Info]\nPath=" + QUrl::toPercentEncoding(m_home.path(u"home/de/foto.png"_s), "/") +
                         "\nDeletionDate=2026-12-01T10:00:00\n");
        m_home.write(u"home/.local/share/Trash/files/foto.png"_s, "png");
        QTRY_COMPARE_WITH_TIMEOUT(model.count(), 1, 3000);
        QCOMPARE(model.entry(0).name, u"foto.png"_s);

        QSignalSpy erased(m_files.get(), &FileOperations::erased);
        m_files->erase({model.entry(0).url});
        QTRY_COMPARE(erased.count(), 1);
        QTRY_COMPARE(model.count(), 0);
        QVERIFY(!m_home.has(u"home/.local/share/Trash/files/foto.png"_s));
        QVERIFY(!m_home.has(u"home/.local/share/Trash/info/foto.png.trashinfo"_s));
    }
    void emptyTrash()
    {
        m_home.write(u"home/de/a.txt"_s);
        m_home.write(u"home/de/Pasta/b.txt"_s);
        QSignalSpy trashed(m_files.get(), &FileOperations::trashed);
        m_files->trash({url("de/a.txt"), url("de/Pasta")});
        QTRY_COMPARE(trashed.count(), 1);
        QSignalSpy erased(m_files.get(), &FileOperations::erased);
        m_files->emptyTrash();
        QTRY_COMPARE(erased.count(), 1);
        QVERIFY(m_home.names(u"home/.local/share/Trash/files"_s).isEmpty());
    }
    void erases()
    {
        m_home.write(u"home/de/Pasta/b.txt"_s);
        m_home.write(u"home/para/fica.txt"_s, "stays");
        QVERIFY(QFile::link(m_home.path(u"home/para"_s), m_home.path(u"home/de/Pasta/ligação"_s)));
        QSignalSpy erased(m_files.get(), &FileOperations::erased);
        m_files->erase({url("de/Pasta")});
        QTRY_COMPARE(erased.count(), 1);
        QVERIFY(m_home.names(u"home/de"_s).isEmpty());
        // What a link leads to is not touched.
        QCOMPARE(m_home.read(u"home/para/fica.txt"_s), "stays");
    }

    // The window closes, and the program with it, but the copy goes on.
    void survivesTheWindow()
    {
        m_home.write(u"home/de/nota.txt"_s, "one");
        m_files->copy({url("de/nota.txt")}, url("para"));
        m_files.reset();
        QTRY_COMPARE(m_home.read(u"home/para/nota.txt"_s), "one");
    }

private:
    [[nodiscard]] QUrl url(const char *name) const
    {
        return m_home.url(u"home/"_s + QString::fromUtf8(name));
    }

    const OwnHome &m_home;
    std::unique_ptr<FileOperations> m_files;
    std::unique_ptr<QSignalSpy> m_made;
    std::unique_ptr<QSignalSpy> m_failed;
    std::unique_ptr<QSignalSpy> m_asked;
};

int main(int argc, char **argv)
{
    const OwnHome home;
    const QGuiApplication application(argc, argv);
    FileOperationsTest test(home);
    return QTest::qExec(&test, argc, argv);
}

#include "tst_file_operations.moc"
