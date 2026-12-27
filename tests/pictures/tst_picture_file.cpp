#include "own_home.h"
#include "own_wallpaper.h"
#include "own_wallpapers.h"
#include "picture_answer.h"
#include "picture_file.h"
#include "sample_pictures.h"
#include "stored_values.h"
#include "thumbnails.h"

#include <QBuffer>
#include <QGuiApplication>
#include <QImageReader>
#include <QThread>

#include <sys/stat.h>

#include <atomic>
#include <functional>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
QStringList asTaken()
{
    return {u"red"_s, u"green"_s, u"blue"_s, u"yellow"_s};
}
QStringList turned()
{
    return {u"blue"_s, u"red"_s, u"yellow"_s, u"green"_s};
}

void put32(QByteArray &data, quint32 value)
{
    char bytes[4];
    qToBigEndian(value, bytes);
    data.append(bytes, 4);
}

quint32 crcOf(const QByteArray &data)
{
    quint32 crc = 0xffffffff;
    for (const char byte : data) {
        crc ^= quint8(byte);
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1U) ^ ((crc & 1U) != 0 ? 0xedb88320U : 0U);
        }
    }
    return crc ^ 0xffffffff;
}

// One that says that it is that large, and has almost nothing in it.
QByteArray emptyPng(quint32 width, quint32 height)
{
    QByteArray head = "IHDR";
    put32(head, width);
    put32(head, height);
    head += QByteArrayLiteral("\x08\x02\0\0\0");
    QByteArray result = QByteArrayLiteral("\x89PNG\r\n\x1a\n");
    put32(result, 13);
    result += head;
    put32(result, crcOf(head));
    return result;
}
} // namespace

// Spec 0033, R9: what is in a picture is not trusted.
class PictureFileTest : public QObject
{
    Q_OBJECT

public:
    explicit PictureFileTest(const OwnHome &home) : m_home(home) {}

private Q_SLOTS:
    void types()
    {
        QVERIFY(pictureTypes().contains(u"image/jpeg"_s) && pictureTypes().contains(u"image/png"_s));
        // Readers that nobody looks after, or that start other programs.
        for (const QString &type : {u"image/x-tga"_s, u"image/x-xcf"_s, u"image/x-eps"_s, u"image/x-dds"_s,
                                    u"image/vnd.adobe.photoshop"_s, u"image/x-portable-pixmap"_s}) {
            QVERIFY2(!pictureTypes().contains(type), qPrintable(type));
        }
        for (const QString &name : {u"a.jpg"_s, u"a.JPEG"_s, u"a.b.png"_s, u"gráfico.svg"_s, u"a.gif"_s}) {
            QVERIFY2(isPictureName(name), qPrintable(name));
        }
        for (const QString &name : {u"a.txt"_s, u"jpg"_s, u".jpg"_s, u"a.jpg.exe"_s, u"a."_s, u"a.xcf"_s, QString()}) {
            QVERIFY2(!isPictureName(name), qPrintable(name));
        }
    }

    void size_data()
    {
        QTest::addColumn<QSize>("picture");
        QTest::addColumn<QSize>("place");
        QTest::addColumn<bool>("covers");
        QTest::addColumn<QSize>("wanted");
        QTest::newRow("smaller") << QSize(800, 400) << QSize(200, 200) << false << QSize(200, 100);
        QTest::newRow("covering") << QSize(800, 400) << QSize(200, 200) << true << QSize(400, 200);
        // It is never larger than it is.
        QTest::newRow("already small") << QSize(80, 40) << QSize(200, 200) << false << QSize(80, 40);
        QTest::newRow("small and covering") << QSize(80, 40) << QSize(200, 200) << true << QSize(80, 40);
        QTest::newRow("a line") << QSize(3000, 2) << QSize(100, 100) << false << QSize(100, 1);
    }
    void size()
    {
        QFETCH(QSize, picture);
        QFETCH(QSize, place);
        QFETCH(bool, covers);
        QFETCH(QSize, wanted);
        const QString path = m_home.path(u"home/size.png"_s);
        Samples::save(path, Samples::corners(picture), "png");
        const QImage image = readPicture(path, place, covers ? PictureFit::Covering : PictureFit::Inside);
        QCOMPARE(image.size(), wanted);
    }

    void formats_data()
    {
        QTest::addColumn<QByteArray>("format");
        QTest::addColumn<bool>("canWrite");
        const QList<QByteArray> writes = QImageWriter::supportedImageFormats();
        for (const char *format : {"jpg", "png", "bmp", "avif", "jxl", "heif"}) {
            QTest::newRow(format) << QByteArray(format) << writes.contains(format);
        }
    }
    void formats()
    {
        QFETCH(QByteArray, format);
        QFETCH(bool, canWrite);
        if (!canWrite) {
            QSKIP("This computer cannot write one");
        }
        const QString path = m_home.path(u"home/one."_s + QString::fromLatin1(format));
        Samples::save(path, Samples::corners({320, 200}), format.constData());
        const QImage image = readPicture(path, {160, 160});
        QCOMPARE(image.size(), QSize(160, 100));
        QCOMPARE(Samples::cornersOf(image), asTaken());
    }

    // As its camera was held, and the place is for the picture as it is seen.
    void orientation()
    {
        const QString path = m_home.path(u"home/side.jpg"_s);
        Samples::saveOnItsSide(path, {800, 400});
        const QImage image = readPicture(path, {200, 100});
        QCOMPARE(image.size(), QSize(50, 100));
        QCOMPARE(Samples::cornersOf(image), turned());
        QCOMPARE(readPicture(path, {4000, 4000}).size(), QSize(400, 800));
        QCOMPARE(readPicture(path, {200, 200}, PictureFit::Covering).size(), QSize(200, 400));
        QCOMPARE(Samples::cornersOf(thumbnail(path, 128)), turned());
    }

    void drawing()
    {
        // It asks for a file and for something of the network, and gets none of them.
        const QByteArray content =
            "<svg xmlns='http://www.w3.org/2000/svg' xmlns:xlink='http://www.w3.org/1999/xlink' width='40' height='20'>"
            "<rect width='40' height='20' fill='#ff0000'/>"
            "<image width='40' height='20' xlink:href='file:///etc/hostname'/>"
            "<image width='40' height='20' xlink:href='http://127.0.0.1:9/x.png'/></svg>";
        const QString path = m_home.path(u"home/drawing.svg"_s);
        Samples::write(path, content);
        // It has no pixels, so it is as large as it is asked for.
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"."_s));
        const QImage image = readPicture(path, {400, 400});
        QCOMPARE(image.size(), QSize(400, 200));
        QCOMPARE(Samples::colorAt(image, .5, .5), u"red"_s);
    }

    // What it is, and not what its name says.
    void contentDecides()
    {
        const QString path = m_home.path(u"home/liar.jpg"_s);
        Samples::save(path, Samples::corners({40, 40}), "png");
        QCOMPARE(pictureFormat(path), "png");
        QCOMPARE(readPicture(path, {40, 40}).size(), QSize(40, 40));
        // A format that only some program would open. Nothing starts.
        for (const QByteArray &content :
             {QByteArray("%!PS-Adobe-3.0 EPSF-3.0\n%%BoundingBox: 0 0 10 10\nshowpage\n"),
              QByteArray("P6 2 2 255\n0123456789ab"), QByteArray("gimp xcf file\0\0\0\0", 18),
              QByteArray("[Desktop Entry]\nType=Application\nExec=true\n"), QByteArray("not a picture"),
              QByteArray(1000, '\0')}) {
            Samples::write(path, content);
            QCOMPARE(pictureFormat(path), QByteArray());
            QVERIFY(readPicture(path, {40, 40}).isNull());
        }
    }

    void damaged()
    {
        const QString path = m_home.path(u"home/damaged.jpg"_s);
        for (const char *format : {"jpg", "png", "bmp", "gif", "avif", "jxl", "heif"}) {
            QByteArray whole;
            if (qstrcmp(format, "gif") == 0) {
                whole = QByteArrayLiteral(
                    "GIF89a\xff\xff\xff\xff\x80\0\0\0\0\0\xff\xff\xff\x2c\0\0\0\0\xff\xff\xff\xff\0\x02");
            } else {
                if (!QImageWriter::supportedImageFormats().contains(format)) {
                    continue;
                }
                Samples::save(path, Samples::corners({300, 200}), format);
                whole = Samples::read(path);
            }
            // Cut at any place, and with other bytes in it: it may give a picture or not, but it always ends.
            for (int part = 0; part < 24; ++part) {
                Samples::write(path, whole.first(whole.size() * part / 24));
                (void)readPicture(path, {100, 100});
                QByteArray other = whole;
                for (qsizetype place = part + 1; place < other.size(); place += 97) {
                    other[place] = char(quint8(other.at(place)) ^ quint8(0x55 + part));
                }
                Samples::write(path, other);
                (void)readPicture(path, {100, 100});
            }
        }
        Samples::write(path, {});
        QVERIFY(readPicture(path, {100, 100}).isNull());
    }

    void tooLarge()
    {
        const QString path = m_home.path(u"home/bomb.png"_s);
        for (const auto &[width, height] :
             {std::pair(60000U, 60000U), std::pair(200000U, 900U), std::pair(0x7fffffffU, 1U)}) {
            Samples::write(path, emptyPng(width, height));
            QElapsedTimer time;
            time.start();
            QVERIFY(readPicture(path, {100, 100}).isNull());
            QVERIFY(time.elapsed() < 500);
        }
        // A file that is too large is not even looked at. This one has no blocks on the disc.
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadWrite) && file.resize(qint64{300} * 1024 * 1024));
        file.close();
        QVERIFY(readPicture(path, {100, 100}).isNull());
        QFile::remove(path);
    }

    // Nobody waits for something that never ends.
    void notAFile()
    {
        const QString pipe = m_home.path(u"home/pipe.png"_s);
        QCOMPARE(::mkfifo(QFile::encodeName(pipe).constData(), 0600), 0);
        QVERIFY(readPicture(pipe, {40, 40}).isNull());
        QCOMPARE(pictureFormat(pipe), QByteArray());
        QVERIFY(readPicture(m_home.path(u"home"_s), {40, 40}).isNull());
        QVERIFY(readPicture(m_home.path(u"home/nothing.png"_s), {40, 40}).isNull());
        QVERIFY(readPicture(u"/dev/zero"_s, {40, 40}).isNull());
    }

    void ownWallpaper()
    {
        OwnWallpapers wallpapers;
        QSignalSpy made(&wallpapers, &OwnWallpapers::made);
        QSignalSpy failed(&wallpapers, &OwnWallpapers::failed);
        const QString path = m_home.path(u"home/Imagens/Ver\u00e3o.jpg"_s);
        Samples::saveOnItsSide(path, {4000, 3000});
        QVERIFY(OwnWallpapers::takes(QUrl::fromLocalFile(path)));
        QVERIFY(!OwnWallpapers::takes(QUrl(u"https://example.org/a.jpg"_s)));
        QVERIFY(!OwnWallpapers::takes(QUrl::fromLocalFile(m_home.path(u"home/a.txt"_s))));

        wallpapers.make(QUrl::fromLocalFile(path), Qt::white);
        QVERIFY(made.wait(10000));
        const QString id = made.at(0).at(0).toString();
        QVERIFY(isOwnWallpaper(id));
        const QString copy = ownWallpaperFile(id);
        QVERIFY(copy.startsWith(m_home.path(u"home/.local/share/orla/wallpapers/"_s)));
        QCOMPARE(QFileInfo(copy).permissions() & (QFile::ReadGroup | QFile::ReadOther), QFile::Permissions());
        // It fills the largest monitor, and is as its camera was held.
        const QImage image(copy);
        const QSize needed = OwnWallpapers::neededSize();
        QVERIFY(image.width() >= needed.width() || image.height() >= needed.height());
        QVERIFY(image.width() >= qMin(needed.width(), 3000) && image.width() <= 3000);
        QCOMPARE(Samples::cornersOf(image), turned());
        // Only its pixels.
        QVERIFY(!Samples::read(copy).contains("Exif"));

        // The last one that was asked for is the one that counts.
        Samples::save(m_home.path(u"home/b.png"_s), Samples::corners({64, 64}), "png");
        wallpapers.make(QUrl::fromLocalFile(path), Qt::white);
        wallpapers.make(m_home.url(u"home/b.png"_s), Qt::white);
        QVERIFY(made.wait(10000));
        QTest::qWait(500);
        QCOMPARE(made.count(), 2);
        QCOMPARE(QImage(ownWallpaperFile(made.at(1).at(0).toString())).size(), QSize(64, 64));

        QCOMPARE(failed.count(), 0);
        Samples::write(m_home.path(u"home/c.png"_s), "not a picture");
        wallpapers.make(m_home.url(u"home/c.png"_s), Qt::white);
        QVERIFY(failed.wait(10000));
        QCOMPARE(made.count(), 2);
    }

    // What nobody sees through is the color that the person chose.
    void transparentWallpaper()
    {
        QImage image(64, 64, QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        Samples::save(m_home.path(u"home/clear.png"_s), image, "png");
        OwnWallpapers wallpapers;
        QSignalSpy made(&wallpapers, &OwnWallpapers::made);
        wallpapers.make(m_home.url(u"home/clear.png"_s), Qt::yellow);
        QVERIFY(made.wait(10000));
        QCOMPARE(Samples::colorAt(QImage(ownWallpaperFile(made.at(0).at(0).toString())), .5, .5), u"yellow"_s);
    }

    void unusedCopiesGo()
    {
        const QDir folder(ownWallpaperFolder());
        QVERIFY(QDir(folder.path()).removeRecursively() && QDir().mkpath(folder.path()));
        const auto place = [&folder](const QString &name, int secondsAgo) {
            const QString path = folder.filePath(name);
            Samples::write(path, "x");
            QFile file(path);
            QVERIFY(file.open(QIODevice::ReadWrite));
            QVERIFY(
                file.setFileTime(QDateTime::currentDateTime().addSecs(-secondsAgo), QFileDevice::FileModificationTime));
        };
        place(u"own-0000000000000001.jpg"_s, 600); // In use.
        place(u"own-0000000000000002.jpg"_s, 600); // Not anymore.
        place(u"own-0000000000000003.jpg"_s, 5);   // Somebody is about to use it.
        place(u"own-minha.jpg"_s, 600);            // Not one of these.
        place(u"foto.jpg"_s, 600);
        OwnWallpapers::keepOnly({u"own-0000000000000001"_s, u"dunas"_s});
        QCOMPARE(folder.entryList(QDir::Files), QStringList({u"foto.jpg"_s, u"own-0000000000000001.jpg"_s,
                                                             u"own-0000000000000003.jpg"_s, u"own-minha.jpg"_s}));
        // The name never leads to another place.
        for (const QString &id : {u"own-../../../etc/passwd"_s, u"own-000000000000000"_s, u"own-000000000000000G"_s,
                                  u"own-00000000000000010"_s, u"OWN-0000000000000001"_s, QString()}) {
            QVERIFY2(!isOwnWallpaper(id), qPrintable(id));
        }
    }

    // As a window asks for one.
    void provider()
    {
        const QString path = m_home.path(u"home/Imagens/Praia #1 100%.png"_s);
        Samples::save(path, Samples::corners({400, 200}), "png");
        PictureProvider provider;
        const QString id = u"123/"_s + QString::fromUtf8(QUrl::toPercentEncoding(path));
        const std::unique_ptr<QQuickImageResponse> response(provider.requestImageResponse(id, {100, 100}));
        QSignalSpy finished(response.get(), &QQuickImageResponse::finished);
        QVERIFY(finished.count() > 0 || finished.wait(5000));
        const std::unique_ptr<QQuickTextureFactory> texture(response->textureFactory());
        QCOMPARE(texture->textureSize(), QSize(100, 50));
        const std::unique_ptr<QQuickImageResponse> nothing(
            provider.requestImageResponse(u"123/%2Fnothing.png"_s, {100, 100}));
        QSignalSpy ended(nothing.get(), &QQuickImageResponse::finished);
        QVERIFY(ended.count() > 0 || ended.wait(5000));
        QVERIFY(!nothing->errorString().isEmpty());
    }

    // As Qt Quick does: the answer lives in a thread of its own, which deletes it as soon as it hears of the end, and
    // some are given up before that. The thread that read the picture may then still be busy with the signal.
    void answersEndInAnotherThread()
    {
        constexpr int many = 50000;
        constexpr int together = 8;
        QThread reader;
        QThreadPool threads;
        auto *there = new QObject;
        there->moveToThread(&reader);
        connect(&reader, &QThread::finished, there, &QObject::deleteLater);
        std::atomic_int ended = 0;
        int begun = 0; // Only of that thread.
        std::function<void()> ask = [&] {
            if (begun == many) {
                return;
            }
            QQuickImageResponse *answer = answerWith(threads, [] { return QImage(1, 1, QImage::Format_RGB32); });
            const auto end = [&, answer] {
                delete answer;
                ++ended;
                ask();
            };
            connect(answer, &QQuickImageResponse::finished, there, end, Qt::QueuedConnection);
            if (++begun % 3 == 0) {
                answer->cancel();
            }
        };
        reader.start();
        QMetaObject::invokeMethod(there, [&] {
            for (int i = 0; i < together; ++i) {
                ask();
            }
        });
        const bool isWhole = QTest::qWaitFor([&] { return ended == many; }, 30000);
        reader.quit();
        QVERIFY(reader.wait());
        QVERIFY2(isWhole, qPrintable(u"%1 of %2"_s.arg(ended.load()).arg(many)));
    }

    // The last one, because the preferences of the program are the ones of the safe mode from here on. It does not know
    // which ones the person uses.
    void safeModeKeepsEveryCopy()
    {
        const QString path = ownWallpaperFile(u"own-0000000000000009"_s);
        Samples::write(path, "x");
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QVERIFY(file.setFileTime(QDateTime::currentDateTime().addSecs(-600), QFileDevice::FileModificationTime));
        useDefaultPreferences();
        OwnWallpapers::keepOnly({u"corrente"_s});
        QVERIFY(QFile::exists(path));
    }

private:
    const OwnHome &m_home;
};

int main(int argc, char **argv)
{
    const OwnHome home;
    const QGuiApplication application(argc, argv);
    PictureFileTest test(home);
    return QTest::qExec(&test, argc, argv);
}

#include "tst_picture_file.moc"
