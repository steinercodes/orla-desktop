#include "awake_request.h"
#include "favorites.h"
#include "folder_search.h"
#include "gallery_preferences.h"
#include "own_home.h"
#include "picture_file.h"
#include "picture_list.h"
#include "pictures.h"
#include "sample_pictures.h"

#include <KSharedConfig>

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusMessage>
#include <QGuiApplication>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
QStringList namesOf(const QList<FileEntry> &entries)
{
    QStringList result;
    for (const FileEntry &one : entries) {
        result.append(one.name);
    }
    result.sort();
    return result;
}

QStringList namesOf(const FileList &list)
{
    QStringList result;
    for (int row = 0; row < list.count(); ++row) {
        result.append(list.entry(row).name);
    }
    return result;
}

// The one that keeps the screen on, as far as a program knows it.
class FakeScreenSaver : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.ScreenSaver")

public:
    QStringList calls;

public Q_SLOTS:
    Q_SCRIPTABLE uint Inhibit(const QString &program, const QString &reason)
    {
        calls.append(program + u": "_s + reason);
        return 7;
    }
    Q_SCRIPTABLE void UnInhibit(uint number)
    {
        calls.append(u"end %1"_s.arg(number));
    }
};
} // namespace

// Spec 0033: which pictures there are, which are favorite, and the lists that the windows show, over files of the test.
class PicturesTest : public QObject
{
    Q_OBJECT

public:
    explicit PicturesTest(const OwnHome &home) : m_home(home) {}

private Q_SLOTS:
    void init()
    {
        QVERIFY(QDir(m_home.path(u"home/Imagens"_s)).removeRecursively());
        QVERIFY(QDir().mkpath(m_home.path(u"home/Imagens"_s)));
        QFile::remove(marks());
        QFile::remove(marks() + ".damaged"_L1);
    }

    void search()
    {
        write({u"a.png"_s, u"Viagem/b.jpg"_s, u"Viagem/Dia 2/c.JPG"_s, u"texto.txt"_s, u".oculta.png"_s,
               u".pasta/d.png"_s});
        // Nothing behind a link to a folder, which may lead anywhere. A picture behind one is a picture.
        m_home.write(u"home/fora/longe.png"_s);
        QVERIFY(QFile::link(m_home.path(u"home/fora"_s), m_home.path(u"home/Imagens/atalho"_s)));
        QVERIFY(QFile::link(m_home.path(u"home/fora/longe.png"_s), m_home.path(u"home/Imagens/ligada.png"_s)));
        QVERIFY(QFile::link(u"nada.png"_s, m_home.path(u"home/Imagens/quebrada.png"_s)));
        QVERIFY(QDir().mkpath(m_home.path(u"home/Imagens/pasta.png"_s)));

        FolderSearch search(isPictureName);
        QSignalSpy found(&search, &FolderSearch::found);
        search.setFolder(m_home.path(u"home/Imagens"_s), FolderSearch::allFolders);
        QVERIFY(found.wait(5000));
        QCOMPARE(namesOf(found.last().at(0).value<QList<FileEntry>>()),
                 QStringList({u"a.png"_s, u"b.jpg"_s, u"c.JPG"_s, u"ligada.png"_s}));
        QVERIFY(!found.last().at(1).toBool());

        // It notices what changes, also in a folder that was not there.
        const auto now = [&found] { return namesOf(found.last().at(0).value<QList<FileEntry>>()); };
        write({u"Viagem/Dia 2/novo.png"_s});
        QTRY_VERIFY(now().contains(u"novo.png"_s));
        write({u"Outra/Dentro/funda.png"_s});
        QTRY_VERIFY(now().contains(u"funda.png"_s));
        write({u"Outra/Dentro/mais.png"_s});
        QTRY_VERIFY(now().contains(u"mais.png"_s));
        QVERIFY(QFile::remove(m_home.path(u"home/Imagens/a.png"_s)));
        QTRY_VERIFY(!now().contains(u"a.png"_s));
        QVERIFY(QDir(m_home.path(u"home/Imagens/Viagem"_s)).removeRecursively());
        QTRY_COMPARE(now(), QStringList({u"funda.png"_s, u"ligada.png"_s, u"mais.png"_s, u"novo.png"_s})
                                .filter(QRegularExpression(u"funda|ligada|mais"_s)));

        // Only this folder.
        search.setFolder(m_home.path(u"home/Imagens/Outra"_s), 0);
        QTRY_COMPARE(now(), QStringList());
        // Without a folder, nothing is looked for.
        const auto times = found.count();
        search.setFolder({}, 0);
        search.look();
        QTest::qWait(500);
        QCOMPARE(found.count(), times);
    }

    // One that was changed by another program is another picture for who shows it.
    void searchNoticesNewContent()
    {
        const QString path = m_home.path(u"home/Imagens/a.png"_s);
        Samples::save(path, Samples::corners({20, 20}), "png");
        age(path, 100);
        FolderSearch search(isPictureName);
        QSignalSpy found(&search, &FolderSearch::found);
        search.setFolder(m_home.path(u"home/Imagens"_s), FolderSearch::allFolders);
        QVERIFY(found.wait(5000));
        const auto now = [&found] { return found.last().at(0).value<QList<FileEntry>>().value(0); };
        const FileEntry before = now();
        // In its place, and as a new file with the same name.
        Samples::save(path, Samples::corners({40, 40}), "png");
        QTRY_VERIFY(now().modified > before.modified);
        const FileEntry second = now();
        const QString other = m_home.path(u"home/Imagens/a.part"_s);
        Samples::save(other, Samples::corners({80, 80}), "png");
        QVERIFY(QFile::remove(path) && QFile::rename(other, path));
        QTRY_VERIFY(now().size != second.size);
    }

    void searchOfALinkedFolder()
    {
        m_home.write(u"home/disco/Fotos/a.png"_s);
        QVERIFY(QFile::link(m_home.path(u"home/disco/Fotos"_s), m_home.path(u"home/ligadas"_s)));
        FolderSearch search(isPictureName);
        QSignalSpy found(&search, &FolderSearch::found);
        search.setFolder(m_home.path(u"home/ligadas"_s), FolderSearch::allFolders);
        QVERIFY(found.wait(5000));
        QCOMPARE(found.last().at(0).value<QList<FileEntry>>().size(), 1);
    }

    void favoritesFollowTheirFiles()
    {
        write({u"a.png"_s, u"b.png"_s, u"c.png"_s});
        {
            Favorites favorites(marks());
            QVERIFY(favorites.set(picture(u"a.png"_s), true));
            QVERIFY(favorites.set(picture(u"b.png"_s), true));
            QVERIFY(favorites.set(QUrl(u"qrc:/orla/img/dunas-d.jpg"_s), true));
            QVERIFY(favorites.contains(picture(u"a.png"_s)) && !favorites.contains(picture(u"c.png"_s)));
            QVERIFY(favorites.set(picture(u"c.png"_s), false));
        }
        // In the next start.
        Favorites favorites(marks());
        QCOMPARE(favorites.marks().size(), 3);
        QVERIFY(favorites.contains(QUrl(u"qrc:/orla/img/dunas-d.jpg"_s)));
        QCOMPARE(QFileInfo(marks()).permissions() & (QFile::ReadGroup | QFile::ReadOther), QFile::Permissions());

        // Another name and another folder.
        QVERIFY(QDir().mkpath(m_home.path(u"home/Imagens/Viagem"_s)));
        QVERIFY(QFile::rename(m_home.path(u"home/Imagens/a.png"_s), m_home.path(u"home/Imagens/Viagem/z.png"_s)));
        const QDate today(2026, 12, 24);
        Favorites::Followed now = Favorites::follow(favorites.marks(), pictures(), today);
        QCOMPARE(namesOf(now.pictures), QStringList({u"b.png"_s, u"z.png"_s}));
        favorites.take(now.marks);
        QVERIFY(favorites.contains(picture(u"Viagem/z.png"_s)) && !favorites.contains(picture(u"a.png"_s)));

        // In the trash: the mark waits, and is there when the file comes back.
        const QString away = m_home.path(u"home/longe.png"_s);
        QVERIFY(QFile::rename(m_home.path(u"home/Imagens/b.png"_s), away));
        now = Favorites::follow(favorites.marks(), pictures(), today);
        QCOMPARE(namesOf(now.pictures), QStringList{u"z.png"_s});
        QCOMPARE(now.marks.value(Favorites::keyOf(picture(u"b.png"_s))).gone, today);
        QCOMPARE(Favorites::follow(now.marks, pictures(), today.addDays(90)).marks.size(), 3);
        QCOMPARE(Favorites::follow(now.marks, pictures(), today.addDays(91)).marks.size(), 2);
        QVERIFY(QFile::rename(away, m_home.path(u"home/Imagens/b.png"_s)));
        now = Favorites::follow(now.marks, pictures(), today.addDays(3));
        QCOMPARE(namesOf(now.pictures), QStringList({u"b.png"_s, u"z.png"_s}));
        QVERIFY(!now.marks.value(Favorites::keyOf(picture(u"b.png"_s))).gone.isValid());

        // A copy is another picture.
        QVERIFY(QFile::copy(m_home.path(u"home/Imagens/b.png"_s), m_home.path(u"home/Imagens/cópia.png"_s)));
        now = Favorites::follow(now.marks, pictures(), today);
        QCOMPARE(now.pictures.size(), 2);
    }

    void favoritesFromAFile_data()
    {
        QTest::addColumn<QByteArray>("content");
        QTest::addColumn<int>("count");
        QTest::addColumn<bool>("isKept");
        QTest::newRow("empty") << QByteArray() << 0 << false;
        QTest::newRow("damaged") << QByteArray("{\"favorites\": [{\"pa") << 0 << true;
        QTest::newRow("another thing") << QByteArray("[1, 2]") << 0 << true;
        QTest::newRow("strange") << QByteArray(
                                        R"({"favorites": [3, null, {}, {"path": ""}, {"path": "a.png"}, {"path": 5},
            {"path": "http://example.org/a.png"}, {"path": "/ok.png", "file": "x", "size": "y", "gone": "z"}]})")
                                 << 1 << false;
        QTest::newRow("too long") << R"({"favorites": [{"path": "/)" + QByteArray(5000, 'a') + "\"}]}" << 0 << false;
    }
    void favoritesFromAFile()
    {
        QFETCH(QByteArray, content);
        QFETCH(int, count);
        QFETCH(bool, isKept);
        QVERIFY(QDir().mkpath(QFileInfo(marks()).path()));
        Samples::write(marks(), content);
        Favorites favorites(marks());
        QCOMPARE(favorites.marks().size(), count);
        QCOMPARE(QFile::exists(marks() + ".damaged"_L1), isKept);
        QVERIFY(favorites.set(picture(u"a.png"_s), true));
        QCOMPARE(Favorites(marks()).marks().size(), count + 1);
    }

    void favoriteThatCannotBeStored()
    {
        const QString folder = m_home.path(u"home/fechada"_s);
        QVERIFY(QDir().mkpath(folder) && QFile::setPermissions(folder, QFile::ReadOwner | QFile::ExeOwner));
        Favorites favorites(folder + u"/favorites.json"_s);
        QVERIFY(!favorites.set(picture(u"a.png"_s), true));
        QVERIFY(!favorites.contains(picture(u"a.png"_s)));
        QFile::setPermissions(folder, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    }

    void albums()
    {
        write({u"b.png"_s, u"Viagem/a10.png"_s, u"Viagem/a9.png"_s});
        Pictures library(marks());
        QVERIFY(library.isLoading());
        PictureList list;
        QAbstractItemModelTester tester(&list, QAbstractItemModelTester::FailureReportingMode::Fatal);
        list.setAlbum(u"all"_s);
        list.setLibrary(&library);
        library.setWallpapers(wallpapers());
        QTRY_COMPARE(namesOf(list),
                     QStringList({u"a9.png"_s, u"a10.png"_s, u"b.png"_s, u"Dunas à noite"_s, u"Dunas de dia"_s}));
        QTRY_VERIFY(!list.isLoading());
        QCOMPARE(library.countAll(), 5);
        QCOMPARE(library.countOwn(), 3);
        QCOMPARE(library.countFavorites(), 0);

        list.setAlbum(u"favorites"_s);
        QCOMPARE(list.count(), 0);
        library.setFavorite(picture(u"b.png"_s), true);
        library.setFavorite(wallpapers().at(1).url, true);
        QCOMPARE(namesOf(list), QStringList({u"b.png"_s, u"Dunas à noite"_s}));
        QVERIFY(library.isFavorite(picture(u"b.png"_s)));
        library.setFavorite(wallpapers().at(1).url, false);
        QCOMPARE(namesOf(list), QStringList{u"b.png"_s});
        list.setAlbum(u"wallpapers"_s);
        QCOMPARE(list.count(), 2);
        list.setAlbum(u"own"_s);
        QCOMPARE(list.count(), 3);
        list.select(2);
        list.setAlbum(u"something else"_s);
        QCOMPARE(list.count(), 0);
        QCOMPARE(list.current(), -1);
        list.setAlbum(u"own"_s);

        // A favorite follows its file while the window is open.
        QVERIFY(QFile::rename(m_home.path(u"home/Imagens/b.png"_s), m_home.path(u"home/Imagens/Viagem/x.png"_s)));
        QTRY_VERIFY(library.isFavorite(picture(u"Viagem/x.png"_s)));
        QCOMPARE(library.countFavorites(), 1);
        QTRY_COMPARE(namesOf(list), QStringList({u"a9.png"_s, u"a10.png"_s, u"x.png"_s}));
    }

    // Nothing waits for the disc, and what did not go comes back.
    void leaving()
    {
        write({u"a.png"_s, u"b.png"_s, u"c.png"_s});
        Pictures library(marks());
        PictureList list;
        list.setAlbum(u"own"_s);
        list.setLibrary(&library);
        QTRY_COMPARE(list.count(), 3);
        library.setFavorite(picture(u"b.png"_s), true);
        list.select(1, FileList::Only);
        list.leave(picture(u"b.png"_s));
        QCOMPARE(namesOf(list), QStringList({u"a.png"_s, u"c.png"_s}));
        QCOMPARE(list.current(), 1);
        QCOMPARE(namesOf(list.selectedEntries()), QStringList{u"c.png"_s}); // The next one is seen.
        QCOMPARE(library.countFavorites(), 0);
        // Another change before the file is gone does not bring it back.
        write({u"d.png"_s});
        QTRY_COMPARE(namesOf(list), QStringList({u"a.png"_s, u"c.png"_s, u"d.png"_s}));
        list.look();
        QTRY_COMPARE(namesOf(list), QStringList({u"a.png"_s, u"b.png"_s, u"c.png"_s, u"d.png"_s}));
        QTRY_COMPARE(library.countFavorites(), 1);

        // The same in the folder of a picture that was opened from outside.
        PictureList folder;
        folder.setLibrary(&library);
        folder.showFiles({picture(u"c.png"_s)});
        QTRY_COMPARE(folder.count(), 4);
        folder.leave(picture(u"c.png"_s));
        QVERIFY(QFile::remove(m_home.path(u"home/Imagens/c.png"_s)));
        folder.look();
        QTRY_COMPARE(namesOf(list), QStringList({u"a.png"_s, u"b.png"_s, u"d.png"_s}));
        QCOMPARE(folder.count(), 3);
        // From the trash.
        write({u"c.png"_s});
        QTRY_COMPARE(folder.count(), 4);
        QTRY_COMPARE(list.count(), 4);
    }

    void openedFromOutside()
    {
        write({u"a.png"_s, u"b.png"_s, u"Viagem/c.png"_s, u"sem tipo"_s, u".oculta.png"_s});
        Pictures library(marks());
        PictureList list;
        list.setLibrary(&library);
        // One of them is there at once, and then those around it.
        list.showFiles({picture(u"b.png"_s)});
        QCOMPARE(namesOf(list), QStringList{u"b.png"_s});
        QVERIFY(list.isLoading());
        list.select(0, FileList::Only);
        QTRY_COMPARE(namesOf(list), QStringList({u"a.png"_s, u"b.png"_s}));
        QCOMPARE(list.current(), 1);
        QVERIFY(!list.isLoading());
        // It was asked for, whatever its name.
        for (const QString &name : {u"sem tipo"_s, u".oculta.png"_s}) {
            list.showFiles({picture(name)});
            QTRY_COMPARE(list.count(), 3);
            QVERIFY(list.rowOf(picture(name)) >= 0);
        }
        // Many are only them.
        list.showFiles({picture(u"a.png"_s), picture(u"Viagem/c.png"_s)});
        QCOMPARE(namesOf(list), QStringList({u"a.png"_s, u"c.png"_s}));
        QTest::qWait(500);
        QCOMPARE(list.count(), 2);
    }

    void whatTheGalleryTakes()
    {
        write({u"a.png"_s, u"texto.txt"_s});
        const QList<QUrl> all{picture(u"a.png"_s), picture(u"texto.txt"_s), picture(u"nada.png"_s),
                              QUrl(u"https://example.org/a.png"_s)};
        QCOMPARE(Pictures::among(all), QList<QUrl>{all[0]});
        QCOMPARE(Pictures::found(all), all.first(2));
        QVERIFY(Pictures::isHere(all[0]) && !Pictures::isHere(m_home.url(u"home/a.png"_s)) &&
                !Pictures::isHere(m_home.url(u"home/Imagens2/a.png"_s)) && !Pictures::isHere(all[3]));
        QCOMPARE(Pictures::folderForNew(), m_home.url(u"home/Imagens"_s));
        QVERIFY(QDir(m_home.path(u"home/Imagens"_s)).removeRecursively());
        QCOMPARE(Pictures::folderForNew(), m_home.url(u"home/Imagens"_s));
        QVERIFY(QDir(m_home.path(u"home/Imagens"_s)).exists());
        // Only one that says it, and is it.
        QVERIFY(!Pictures::moves(all[0]));
        write({u"falso.gif"_s});
        QVERIFY(!Pictures::moves(picture(u"falso.gif"_s)));
        Samples::write(m_home.path(u"home/Imagens/vivo.gif"_s), "GIF89a\1\0\1\0\0\0\0;");
        QVERIFY(Pictures::moves(picture(u"vivo.gif"_s)));
    }

    // Without a folder for them, the home is not looked through.
    void withoutAFolder()
    {
        const QByteArray before = m_home.read(u"home/.config/user-dirs.dirs"_s);
        m_home.write(u"home/.config/user-dirs.dirs"_s, "XDG_PICTURES_DIR=\"$HOME/\"\n");
        m_home.write(u"home/solta.png"_s);
        {
            Pictures library(marks());
            QVERIFY(!library.isLoading());
            QTest::qWait(300);
            QCOMPARE(library.countOwn(), 0);
            QCOMPARE(Pictures::folderForNew(), QUrl());
        }
        m_home.write(u"home/.config/user-dirs.dirs"_s, before);
    }

    void preferences()
    {
        const auto config = KSharedConfig::openConfig(m_home.path(u"home/.config/provas"_s), KConfig::SimpleConfig);
        GalleryPreferences preferences(config);
        QCOMPARE(preferences.size(), 196);
        for (const auto &[wanted, got] : {std::pair(240, 240), std::pair(5, 130), std::pair(9000, 300)}) {
            preferences.setSize(wanted);
            QCOMPARE(preferences.size(), got);
        }
    }

    // R4: the slideshow keeps the screen on, and only then.
    void staysAwake()
    {
        FakeScreenSaver saver;
        QDBusConnection bus = QDBusConnection::sessionBus();
        AwakeRequest early;
        early.setActive(true); // Nobody is there. It is not an error.
        QTest::qWait(100);
        QVERIFY(bus.registerService(u"org.freedesktop.ScreenSaver"_s));
        QVERIFY(bus.registerObject(u"/ScreenSaver"_s, &saver, QDBusConnection::ExportScriptableSlots));
        {
            AwakeRequest request;
            request.setProperty("reason", u"Slideshow"_s);
            request.setActive(true);
            QTRY_COMPARE(saver.calls, QStringList{QCoreApplication::applicationName() + u": Slideshow"_s});
            request.setActive(false);
            QTRY_COMPARE(saver.calls.value(1), u"end 7"_s);
            // It ends before the answer.
            request.setActive(true);
            request.setActive(false);
            QTRY_COMPARE(saver.calls.value(3), u"end 7"_s);
            request.setActive(true);
            QTRY_COMPARE(saver.calls.size(), 5);
            QTest::qWait(50);
        }
        QTRY_COMPARE(saver.calls.value(5), u"end 7"_s);
        bus.unregisterObject(u"/ScreenSaver"_s);
        bus.unregisterService(u"org.freedesktop.ScreenSaver"_s);
    }

private:
    [[nodiscard]] QString marks() const
    {
        return m_home.path(u"home/.local/share/orla/favorites.json"_s);
    }
    [[nodiscard]] QUrl picture(const QString &name) const
    {
        return m_home.url(u"home/Imagens/"_s + name);
    }
    void write(const QStringList &names) const
    {
        for (const QString &name : names) {
            // Each one has its own size.
            m_home.write(u"home/Imagens/"_s + name, QByteArray(name.size() * 3 + name.at(0).unicode(), 'x'));
        }
    }
    static void age(const QString &path, int seconds)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QVERIFY(file.setFileTime(QDateTime::currentDateTime().addSecs(-seconds), QFileDevice::FileModificationTime));
    }
    [[nodiscard]] QList<FileEntry> pictures() const
    {
        FolderSearch search(isPictureName);
        QSignalSpy found(&search, &FolderSearch::found);
        search.setFolder(m_home.path(u"home/Imagens"_s), FolderSearch::allFolders);
        return found.wait(5000) ? found.last().at(0).value<QList<FileEntry>>() : QList<FileEntry>();
    }
    [[nodiscard]] static QList<FileEntry> wallpapers()
    {
        return {{.url = QUrl(u"qrc:/orla/img/dunas-l.jpg"_s), .name = u"Dunas de dia"_s, .kind = u"image"_s},
                {.url = QUrl(u"qrc:/orla/img/dunas-d.jpg"_s), .name = u"Dunas à noite"_s, .kind = u"image"_s}};
    }

    const OwnHome &m_home;
};

int main(int argc, char **argv)
{
    const OwnHome home;
    const QGuiApplication application(argc, argv);
    PicturesTest test(home);
    return QTest::qExec(&test, argc, argv);
}

#include "tst_pictures.moc"
