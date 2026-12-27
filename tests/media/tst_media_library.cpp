#include "library.h"
#include "own_home.h"
#include "track.h"

#include <QCoreApplication>
#include <QSignalSpy>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
QString samples()
{
    return QStringLiteral(ORLA_MEDIA_SAMPLES);
}

FileEntry entryOf(const QString &path)
{
    return fileEntry(QFileInfo(path));
}

QStringList titlesOf(const Library &library)
{
    QStringList result;
    for (int row = 0; row < library.count(); ++row) {
        result.append(library.track(row).title);
    }
    return result;
}

// The one that was written for this type.
QString sampleOf(const QString &type)
{
    const QDir folder(samples() + u"/types/"_s + type);
    return folder.filePath(folder.entryList(QDir::Files).value(0));
}
} // namespace

// Spec 0034: what Orla takes for music and for videos, what it reads from them, and the list of the person.
class MediaLibraryTest : public QObject
{
    Q_OBJECT

public:
    explicit MediaLibraryTest(const OwnHome &home) : m_home(home) {}

private Q_SLOTS:
    void init()
    {
        for (const QString &folder : {u"home/Música"_s, u"home/Vídeos"_s, u"home/Downloads"_s}) {
            QVERIFY(QDir(m_home.path(folder)).removeRecursively());
            QVERIFY(QDir().mkpath(m_home.path(folder)));
        }
    }

    void everyTypeIsKnown_data()
    {
        QTest::addColumn<QString>("type");
        for (const QString &type : trackTypes()) {
            QTest::newRow(qPrintable(type)) << type;
        }
    }
    void everyTypeIsKnown()
    {
        QFETCH(const QString, type);

        const QString path = sampleOf(type);
        QVERIFY2(QFileInfo(path).isFile(), qPrintable(path));
        QVERIFY(isTrackName(QFileInfo(path).fileName()));
        QVERIFY(isTrack(path));
        QCOMPARE(isVideoName(path), type.startsWith("video/"_L1));
        QCOMPARE(audioTypes().contains(type), type.startsWith("audio/"_L1));
        // What the library does not read is learned when it plays.
        const Track track = readTrack(entryOf(path));
        QCOMPARE(track.video, type.startsWith("video/"_L1));
        QVERIFY(!track.title.isEmpty());
        QVERIFY2(track.length == 0 || qAbs(track.length - 1000) < 200, qPrintable(QString::number(track.length)));
    }

    // The desktop entry offers exactly what the program plays.
    void desktopEntry()
    {
        QFile file(QStringLiteral(ORLA_PLAYER_ENTRY));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QStringList types;
        for (const QByteArrayList lines = file.readAll().split('\n'); const QByteArray &line : lines) {
            if (line.startsWith("MimeType=")) {
                types = QString::fromUtf8(line.mid(9)).split(u';', Qt::SkipEmptyParts);
            }
        }
        QCOMPARE(types, trackTypes());
    }

    void whatIsNotOne_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QByteArray>("content");

        QTest::newRow("a text") << u"a.txt"_s << "Um texto\n"_ba;
        QTest::newRow("a text with another name") << u"a.mp3"_s << "Um texto\n"_ba;
        QTest::newRow("a list of addresses") << u"a.m3u8"_s << "#EXTM3U\nhttp://127.0.0.1:9/a.ts\n"_ba;
        QTest::newRow("such a list with another name") << u"a.mp4"_s << "#EXTM3U\nhttp://127.0.0.1:9/a.ts\n"_ba;
        QTest::newRow("a page") << u"a.ogg"_s << "<!DOCTYPE html><html></html>"_ba;
        QTest::newRow("a program") << u"a.mp3"_s << "#!/bin/sh\necho\n"_ba;
        QTest::newRow("empty") << u"a.mp3"_s << QByteArray();
    }
    void whatIsNotOne()
    {
        QFETCH(const QString, name);
        QFETCH(const QByteArray, content);

        m_home.write(u"home/Downloads/"_s + name, content);
        QVERIFY(!isTrack(m_home.path(u"home/Downloads/"_s + name)));
        QVERIFY(!isTrack(m_home.path(u"home/Downloads"_s)));
        QVERIFY(!isTrack(m_home.path(u"home/Downloads/nada.mp3"_s)));
    }

    void tags()
    {
        const Track whole = readTrack(entryOf(samples() + u"/damaged/whole.ogg"_s));
        QCOMPARE(whole.title, u"Inteira"_s);
        QCOMPARE(whole.by, u"Orla Sintetizador"_s);
        QVERIFY(qAbs(whole.length - 2000) < 100);
        // Without a title, the name of the file without its type.
        const FileEntry plain = entryOf(sampleOf(u"audio/aac"_s));
        QCOMPARE(readTrack(plain).title, u"a"_s);
        QCOMPARE(plainTrack({.name = u"01. Um nome.com ponto.mp3"_s}).title, u"01. Um nome.com ponto"_s);
        // A long one, with lines, is one short line.
        QFile::copy(samples() + u"/damaged/whole.ogg"_s, m_home.path(u"home/Downloads/longa.ogg"_s));
        writeTitle(m_home.path(u"home/Downloads/longa.ogg"_s), u"Uma\nlinha\t "_s + QString(5000, u'x'));
        const QString title = readTrack(entryOf(m_home.path(u"home/Downloads/longa.ogg"_s))).title;
        QCOMPARE(title.size(), 300);
        QVERIFY(title.startsWith("Uma linha xxx"_L1));
    }

    void damagedOnesAreOnlyFiles_data()
    {
        QTest::addColumn<QString>("name");
        for (const QString &name : QDir(samples() + u"/damaged"_s).entryList(QDir::Files)) {
            QTest::newRow(qPrintable(name)) << name;
        }
    }
    void damagedOnesAreOnlyFiles()
    {
        QFETCH(const QString, name);

        const Track track = readTrack(entryOf(samples() + u"/damaged/"_s + name));
        QVERIFY(!track.title.isEmpty());
        QVERIFY(track.length >= 0);
        QVERIFY(!track.video);
    }

    void listOfThePerson()
    {
        copy(u"audio/mpeg"_s, u"Música/faixa 10.mp3"_s);
        copy(u"audio/flac"_s, u"Música/Disco/Faixa 9.flac"_s);
        copy(u"video/mp4"_s, u"Música/Um filme.mp4"_s);
        copy(u"video/webm"_s, u"Vídeos/Alto.webm"_s);
        copy(u"audio/aac"_s, u"Vídeos/Zunido.aac"_s);
        copy(u"audio/aac"_s, u"Música/.oculta.aac"_s);
        m_home.write(u"home/Música/capa.jpg"_s);
        writeTitle(m_home.path(u"home/Música/faixa 10.mp3"_s), u"faixa 10"_s);
        writeTitle(m_home.path(u"home/Música/Disco/Faixa 9.flac"_s), u"Faixa 9"_s);

        Library library;
        QVERIFY(library.isLoading());
        QTRY_VERIFY(!library.isLoading());
        // The music first, wherever it is, and by the number in the title.
        const QStringList titles = titlesOf(library);
        QCOMPARE(titles.first(3), QStringList({u"Faixa 9"_s, u"faixa 10"_s, u"Zunido"_s}));
        QCOMPARE(library.count(), 5);
        QCOMPARE(library.countVideos(), 2);
        for (int row = 0; row < library.count(); ++row) {
            const Track track = library.track(row);
            QCOMPARE(library.rowOf(track.url), row);
            QCOMPARE(library.all().at(row), track.url);
            QCOMPARE(library.find(track.url).title, track.title);
            QCOMPARE(library.data(library.index(row), Library::Kind).toString(), track.video ? u"video"_s : u"audio"_s);
        }
        QCOMPARE(library.track(-1), Track());
        QCOMPARE(library.track(5), Track());
        QCOMPARE(library.rowOf(QUrl(u"file:///nada.mp3"_s)), -1);
    }

    void listFollowsTheFolder()
    {
        copy(u"audio/aac"_s, u"Música/b.aac"_s);
        Library library;
        QTRY_VERIFY(!library.isLoading());
        QCOMPARE(titlesOf(library), QStringList{u"b"_s});

        copy(u"audio/aac"_s, u"Música/Nova/a.aac"_s);
        QTRY_COMPARE(titlesOf(library), QStringList({u"a"_s, u"b"_s}));
        // Another title in the same file takes it to another place.
        QSignalSpy changed(&library, &Library::trackChanged);
        const QUrl moved = m_home.url(u"home/Música/c.ogg"_s);
        copy(u"audio/ogg"_s, u"Música/c.ogg"_s);
        writeTitle(moved.toLocalFile(), u"c"_s);
        QTRY_COMPARE(titlesOf(library), QStringList({u"a"_s, u"b"_s, u"c"_s}));
        writeTitle(moved.toLocalFile(), u"Aa"_s);
        QTRY_COMPARE(titlesOf(library), QStringList({u"a"_s, u"Aa"_s, u"b"_s}));
        QVERIFY(changed.contains(QVariantList{moved}));

        QVERIFY(QFile::remove(moved.toLocalFile()));
        QTRY_COMPARE(titlesOf(library), QStringList({u"a"_s, u"b"_s}));
        // Who still plays it knows its name.
        QCOMPARE(library.find(moved).title, u"c"_s);
        QVERIFY(QDir(m_home.path(u"home/Música/Nova"_s)).removeRecursively());
        QTRY_COMPARE(titlesOf(library), QStringList{u"b"_s});
    }

    // Many at once make the list again, and the result is the same.
    void manyAtOnce()
    {
        copy(u"audio/aac"_s, u"Música/000.aac"_s);
        Library library;
        QTRY_VERIFY(!library.isLoading());
        QStringList names{u"000"_s};
        for (int i = 1; i <= 300; ++i) {
            names.append(u"%1"_s.arg(i, 3, 10, u'0'));
            copy(u"audio/aac"_s, u"Música/"_s + names.last() + u".aac"_s);
        }
        QTRY_COMPARE_WITH_TIMEOUT(library.count(), 301, 20000);
        QCOMPARE(titlesOf(library), names);
        for (int i = 1; i <= 300; ++i) {
            QVERIFY(QFile::remove(m_home.path(u"home/Música/%1.aac"_s.arg(names[i]))));
        }
        QTRY_COMPARE_WITH_TIMEOUT(library.count(), 1, 20000);
        QCOMPARE(titlesOf(library), QStringList{u"000"_s});
    }

    void guests()
    {
        copy(u"audio/aac"_s, u"Música/b.aac"_s);
        copy(u"audio/aac"_s, u"Downloads/a.aac"_s);
        const QUrl guest = m_home.url(u"home/Downloads/a.aac"_s);
        Library library;
        QTRY_VERIFY(!library.isLoading());
        library.welcome({guest, m_home.url(u"home/Música/b.aac"_s)});
        QTRY_COMPARE(titlesOf(library), QStringList({u"a"_s, u"b"_s}));
        // A new search of the folders leaves it there.
        copy(u"audio/aac"_s, u"Música/c.aac"_s);
        QTRY_COMPARE(titlesOf(library), QStringList({u"a"_s, u"b"_s, u"c"_s}));

        QVERIFY(!Library::isHome(guest));
        QVERIFY(Library::isHome(m_home.url(u"home/Música/b.aac"_s)));
        // A video is at home in the other folder.
        QVERIFY(!Library::isHome(m_home.url(u"home/Música/b.mp4"_s)));
        QVERIFY(Library::isHome(m_home.url(u"home/Vídeos/b.mp4"_s)));
        QCOMPARE(Library::folderForNew(false), m_home.url(u"home/Música"_s));
        QCOMPARE(Library::folderForNew(true), m_home.url(u"home/Vídeos"_s));
    }

    void onlyFilesOfThisComputer()
    {
        copy(u"audio/aac"_s, u"Downloads/a.aac"_s);
        const QUrl good = m_home.url(u"home/Downloads/a.aac"_s);
        m_home.write(u"home/Downloads/b.aac"_s, "Um texto\n");
        QCOMPARE(Library::among({QUrl(u"http://127.0.0.1:9/a.mp3"_s), good, m_home.url(u"home/Downloads/b.aac"_s),
                                 QUrl(), m_home.url(u"home/Downloads"_s)}),
                 QList<QUrl>{good});
    }

    void learnsTheLength()
    {
        copy(u"video/mpeg"_s, u"Vídeos/a.mpg"_s);
        Library library;
        QTRY_VERIFY(!library.isLoading());
        const QUrl file = m_home.url(u"home/Vídeos/a.mpg"_s);
        QCOMPARE(library.find(file).length, 0);
        QSignalSpy changed(&library, &Library::trackChanged);
        library.learnLength(file, 1000);
        QCOMPARE(library.find(file).length, 1000);
        QCOMPARE(library.track(0).length, 1000);
        QCOMPARE(changed.count(), 1);
        library.learnLength(QUrl(u"file:///nada.mpg"_s), 5);
        QCOMPARE(changed.count(), 1);
    }

private:
    void copy(const QString &type, const QString &name) const
    {
        const QString to = m_home.path(u"home/"_s + name);
        QDir().mkpath(QFileInfo(to).path());
        if (!QFile::copy(sampleOf(type), to)) {
            qFatal("%s was not copied", qPrintable(to));
        }
    }
    static void writeTitle(const QString &path, const QString &title);

    const OwnHome &m_home;
};

#include <taglib/fileref.h>
#include <taglib/tag.h>

void MediaLibraryTest::writeTitle(const QString &path, const QString &title)
{
    TagLib::FileRef file(QFile::encodeName(path).constData());
    if (file.isNull()) {
        qFatal("%s has no tags", qPrintable(path));
    }
    file.tag()->setTitle(TagLib::String(title.toStdWString()));
    file.save();
}

int main(int argc, char **argv)
{
    const OwnHome home;
    const QCoreApplication application(argc, argv);
    MediaLibraryTest test(home);
    return QTest::qExec(&test, argc, argv);
}

#include "tst_media_library.moc"
