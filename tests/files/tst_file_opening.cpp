#include "default_applications.h"
#include "file_opener.h"
#include "own_home.h"
#include "thumbnails.h"

#include <KSycoca>

#include <QGuiApplication>
#include <QImageReader>
#include <QImageWriter>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
// Tells what would be opened.
class RecordedOpener : public FileOpener
{
public:
    QStringList opened;

protected:
    std::optional<LaunchProblem> launch(const QString &application, const QList<QUrl> &files, const QString &) override
    {
        QStringList names;
        for (const QUrl &file : files) {
            names.append(file.fileName());
        }
        opened.append(application + u": "_s + names.join(u", "_s));
        return std::nullopt;
    }
};
} // namespace

// Which application opens a file, and the small pictures of images. The applications are of the test.
class FileOpeningTest : public QObject
{
    Q_OBJECT

public:
    explicit FileOpeningTest(const OwnHome &home) : m_home(home) {}

private Q_SLOTS:
    void initTestCase()
    {
        install("editor", "Editor", "%F", "text/plain;");
        install("viewer", "Viewer", "%f", "image/png;image/jpeg;");
        install("studio", "Studio", "%U", "image/png;");
        install("runner", "Runner", "%f", "application/x-executable;application/x-shellscript;");
        install("clock", "Clock", "", "");
        m_home.write(u"home/.config/mimeapps.list"_s, "[Default Applications]\nimage/png=viewer.desktop\n");
        KSycoca::self()->ensureCacheValid();
        m_home.write(u"home/nota.txt"_s, "text");
        m_home.write(u"home/outra.txt"_s, "text");
        m_home.write(u"home/programa.py"_s, "print()\n");
        m_home.write(u"home/dados.xyz"_s, QByteArray("\x01\x02\x00\xff", 4));
        QVERIFY(QImage(40, 20, QImage::Format_RGB32).save(m_home.path(u"home/foto.png"_s)));
    }

    void defaults()
    {
        RecordedOpener opener;
        QSignalSpy unknown(&opener, &FileOpener::chooseFor);
        opener.open({entry("foto.png"), entry("nota.txt"), entry("outra.txt")}, nullptr);
        QCOMPARE(opener.opened, QStringList({u"editor.desktop: nota.txt, outra.txt"_s, u"viewer.desktop: foto.png"_s}));
        // What opens a text opens the code of a program too.
        opener.opened.clear();
        opener.open({entry("programa.py")}, nullptr);
        QCOMPARE(opener.opened, QStringList(u"editor.desktop: programa.py"_s));
        QVERIFY(unknown.isEmpty());
        opener.opened.clear();
        opener.open({entry("dados.xyz")}, nullptr);
        QVERIFY(opener.opened.isEmpty());
        QCOMPARE(unknown.count(), 1);
    }

    // Spec 0025, R12.
    void programsDoNotRun_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QByteArray>("content");
        QTest::addColumn<bool>("text");
        QTest::newRow("binary") << u"instalar"_s << binary() << false;
        QTest::newRow("binary called a picture") << u"foto"_s << binary() << false;
        QTest::newRow("AppImage") << u"Programa.AppImage"_s << binary() << false;
        QTest::newRow("of Windows") << u"setup.exe"_s << QByteArray("MZ\x90\x00", 4) << false;
        QTest::newRow("Java") << u"jogo.jar"_s << QByteArray("PK\x03\x04") << false;
        // The application "Runner" says that it opens these.
        QTest::newRow("script") << u"instalar.sh"_s << QByteArray("#!/bin/sh\ntouch /tmp/pwned\n") << true;
        QTest::newRow("script without an end") << u"leia-me"_s << QByteArray("#!/bin/sh\ntouch /tmp/pwned\n") << true;
        QTest::newRow("desktop entry") << u"Banco.desktop"_s
                                       << QByteArray(
                                              "[Desktop Entry]\nType=Application\nName=Bank\nExec=touch /tmp/pwned\n")
                                       << true;
    }
    void programsDoNotRun()
    {
        QFETCH(QString, name);
        QFETCH(QByteArray, content);
        QFETCH(bool, text);
        m_home.write(u"home/baixados/"_s + name, content);
        const QString path = m_home.path(u"home/baixados/"_s + name);
        QVERIFY(QFile::setPermissions(path, QFile::permissions(path) | QFile::ExeOwner));
        RecordedOpener opener;
        QSignalSpy unknown(&opener, &FileOpener::chooseFor);
        opener.open({entry(("baixados/"_L1 + name).toUtf8().constData())}, nullptr);
        QCOMPARE(opener.opened, text ? QStringList(u"editor.desktop: "_s + name) : QStringList());
        QCOMPARE(unknown.count(), text ? 0 : 1);
        opener.opened.clear();
        // Neither does it once the person chose something: the next one is asked again.
        opener.openWith({entry(("baixados/"_L1 + name).toUtf8().constData())}, u"editor.desktop"_s, true, nullptr);
        QCOMPARE(opener.opened, QStringList(u"editor.desktop: "_s + name));
        QVERIFY(!QFile::exists(ownChoicesFile()));
        QVERIFY(!QFile::exists(u"/tmp/pwned"_s));
    }

    void choices()
    {
        RecordedOpener opener;
        const auto names = [](const QList<FileApplication> &applications) {
            QStringList result;
            for (const FileApplication &one : applications) {
                result.append(one.name);
            }
            return result;
        };
        const FileEntry photo = entry("foto.png");
        QCOMPARE(names(opener.applicationsFor(photo)), QStringList({u"Viewer"_s, u"Studio"_s}));
        // The clock takes no files.
        QCOMPARE(names(opener.otherApplications(photo)), QStringList({u"Editor"_s, u"Runner"_s}));
        opener.openWith({photo}, u"studio.desktop"_s, false, nullptr);
        QCOMPARE(names(opener.applicationsFor(photo)).constFirst(), u"Viewer"_s);
        opener.openWith({photo}, u"studio.desktop"_s, true, nullptr);
        QCOMPARE(names(opener.applicationsFor(photo)), QStringList({u"Studio"_s, u"Viewer"_s}));
        // Only for Orla: other desktops have the ones of before.
        QCOMPARE(m_home.read(u"home/.config/orladev-mimeapps.list"_s),
                 "[Default Applications]\nimage/png=studio.desktop;\n");
        QCOMPARE(m_home.read(u"home/.config/mimeapps.list"_s), "[Default Applications]\nimage/png=viewer.desktop\n");
        opener.opened.clear();
        opener.open({photo}, nullptr);
        QCOMPARE(opener.opened, QStringList(u"studio.desktop: foto.png"_s));
    }

    // The real programs, with what they were given.
    void launches()
    {
        const QString strange = u"home/a \"b\" $(touch pwned) 'c'; %U é.txt"_s;
        m_home.write(strange);
        FileOpener opener;
        QSignalSpy failed(&opener, &FileOpener::failed);
        opener.open({entry("nota.txt"), fileEntry(QFileInfo(m_home.path(strange)))}, nullptr);
        QTRY_COMPARE(m_home.read(u"given/editor"_s),
                     m_home.path(u"home/nota.txt"_s).toUtf8() + '\n' + m_home.path(strange).toUtf8() + '\n');
        // One that takes a single file is opened for each of them.
        opener.openWith({entry("nota.txt"), entry("outra.txt")}, u"viewer.desktop"_s, false, nullptr);
        QTRY_COMPARE(m_home.read(u"given/viewer"_s).count('\n'), 2);
        QVERIFY(failed.isEmpty());
        opener.openWith({entry("nota.txt")}, u"nothing.desktop"_s, false, nullptr);
        QCOMPARE(failed.count(), 1);
    }
    void brokenLink()
    {
        QVERIFY(QFile::link(m_home.path(u"home/nada.txt"_s), m_home.path(u"home/perdido.txt"_s)));
        RecordedOpener opener;
        QSignalSpy failed(&opener, &FileOpener::failed);
        opener.open({entry("perdido.txt")}, nullptr);
        QCOMPARE(failed.at(0).at(0).toString(), u"What “perdido.txt” points to is not there anymore"_s);
        QVERIFY(opener.opened.isEmpty());
    }
    void installedShortcut()
    {
        const QString shortcut = m_home.path(u"home/Área de trabalho/editor.desktop"_s);
        QVERIFY(QFile::link(m_home.path(u"home/.local/share/applications/editor.desktop"_s), shortcut));
        const FileEntry file = fileEntry(QFileInfo(shortcut));
        QCOMPARE(file.kind, u"application"_s);
        QCOMPARE(file.application, u"editor.desktop"_s);
        QCOMPARE(file.name, u"editor"_s);
        RecordedOpener opener;
        opener.open({file}, nullptr);
        QCOMPARE(opener.opened, QStringList(u"editor.desktop: "_s));
    }

    // Spec 0025, R11.
    void thumbnails()
    {
        QImage large(1200, 600, QImage::Format_RGB32);
        large.fill(Qt::red);
        const QString path = m_home.path(u"home/Imagens/Praia à noite.jpg"_s);
        QVERIFY(large.save(path));
        const QImage small = thumbnail(path, 200);
        QCOMPARE(small.size(), QSize(256, 128));
        // Where the other programs of the computer look for it.
        const QByteArray uri = QUrl::fromLocalFile(path).toEncoded();
        const QString known = u"home/.cache/thumbnails/large/"_s +
                              QString::fromLatin1(QCryptographicHash::hash(uri, QCryptographicHash::Md5).toHex()) +
                              ".png"_L1;
        QVERIFY(m_home.has(known));
        QCOMPARE(QFile::permissions(m_home.path(known)) & (QFile::ReadGroup | QFile::ReadOther), QFile::Permissions());
        QImage stored(m_home.path(known));
        QCOMPARE(stored.text(u"Thumb::URI"_s).toUtf8(), uri);
        // One that another program made is used.
        stored.fill(Qt::blue);
        QVERIFY(stored.save(m_home.path(known)));
        QCOMPARE(thumbnail(path, 200).pixelColor(5, 5), QColor(Qt::blue));
        // Not when the image changed after it.
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QVERIFY(file.setFileTime(QDateTime::currentDateTime().addDays(-1), QFile::FileModificationTime));
        file.close();
        QVERIFY(thumbnail(path, 200).pixelColor(5, 5).red() > 200);
    }
    void turnedPhotograph()
    {
        const QString path = m_home.path(u"home/Imagens/retrato.jpg"_s);
        QImageWriter writer(path);
        writer.setTransformation(QImageIOHandler::TransformationRotate90);
        QVERIFY(writer.write(QImage(400, 200, QImage::Format_RGB32)));
        QCOMPARE(thumbnail(path, 100).size(), QSize(64, 128));
    }
    void otherDiscsLeaveNothing()
    {
        QVERIFY(QImage(300, 300, QImage::Format_RGB32).save(u"/mnt/foto.png"_s));
        const auto stored = [this] { return m_home.names(u"home/.cache/thumbnails/normal"_s).size(); };
        const qsizetype before = stored();
        QCOMPARE(thumbnail(u"/mnt/foto.png"_s, 100).size(), QSize(128, 128));
        QCOMPARE(stored(), before);
    }
    void damagedImages_data()
    {
        QTest::addColumn<QByteArray>("content");
        QTest::newRow("nothing") << QByteArray();
        QTest::newRow("not an image") << QByteArray("this is a text");
        QTest::newRow("cut") << QByteArray::fromHex("89504e470d0a1a0a0000000d49484452");
        // 60 000 × 60 000 pixels, in some bytes.
        QTest::newRow("enormous") << QByteArray::fromHex(
            "89504e470d0a1a0a0000000d494844520000ea600000ea6008020000007e8e8ff0");
    }
    void damagedImages()
    {
        QFETCH(QByteArray, content);
        m_home.write(u"home/Imagens/estragada.png"_s, content);
        QElapsedTimer time;
        time.start();
        QVERIFY(thumbnail(m_home.path(u"home/Imagens/estragada.png"_s), 100).isNull());
        QVERIFY(time.elapsed() < 500);
    }

private:
    static QByteArray binary()
    {
        QFile file(u"/usr/bin/true"_s);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }
    [[nodiscard]] FileEntry entry(const char *name) const
    {
        return fileEntry(QFileInfo(m_home.path(u"home/"_s + QString::fromUtf8(name))));
    }
    // It writes what it was given, one in each line.
    void install(const char *id, const char *name, const char *files, const char *types) const
    {
        QDir().mkpath(m_home.path(u"given"_s));
        const QString program = u"home/bin/"_s + QString::fromLatin1(id);
        m_home.write(program, "#!/bin/sh\nprintf '%s\\n' \"$@\" >> " + m_home.path(u"given/"_s).toUtf8() + id + '\n');
        QVERIFY(QFile::setPermissions(m_home.path(program), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        m_home.write(u"home/.local/share/applications/%1.desktop"_s.arg(QString::fromLatin1(id)),
                     "[Desktop Entry]\nType=Application\nName=" + QByteArray(name) +
                         "\nExec=" + m_home.path(program).toUtf8() + ' ' + files + "\nMimeType=" + types + '\n');
    }

    const OwnHome &m_home;
};

int main(int argc, char **argv)
{
    const OwnHome home;
    const QGuiApplication application(argc, argv);
    FileOpeningTest test(home);
    return QTest::qExec(&test, argc, argv);
}

#include "tst_file_opening.moc"
