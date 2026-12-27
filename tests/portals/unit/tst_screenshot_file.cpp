#include "screenshot_file.h"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace Orla;

class ScreenshotFileTest : public QObject
{
    Q_OBJECT

    static QVariantMap description(uint width, uint height, uint stride)
    {
        return {{u"type"_s, u"raw"_s},
                {u"width"_s, width},
                {u"height"_s, height},
                {u"stride"_s, stride},
                {u"format"_s, uint(QImage::Format_RGB32)},
                {u"scale"_s, 1.0}};
    }

private Q_SLOTS:
    void readsRowsWithPadding()
    {
        QByteArray pixels(24, '\0');
        pixels[2] = '\xff';      // Red of the first pixel, in little endian order.
        pixels[12 + 4] = '\x7f'; // Blue of the second pixel in the second row.
        const QImage image = imageOfCapture(description(2, 2, 12), pixels);
        QCOMPARE(image.size(), QSize(2, 2));
        QCOMPARE(image.pixelColor(0, 0), QColor(255, 0, 0));
        QCOMPARE(image.pixelColor(1, 1), QColor(0, 0, 127));
    }

    void refusesDescriptionsThatDoNotMatchTheData_data()
    {
        QTest::addColumn<QVariantMap>("details");
        QTest::addColumn<int>("bytes");
        QTest::newRow("short") << description(2, 2, 8) << 15;
        QTest::newRow("no size") << description(0, 2, 8) << 16;
        QTest::newRow("narrow rows") << description(2, 2, 4) << 8;
        QTest::newRow("overflow") << description(0x40000000, 4, 0) << 0;
        QTest::newRow("nothing") << QVariantMap() << 16;
        QVariantMap unknown = description(2, 2, 8);
        unknown[u"format"_s] = 9999U;
        QTest::newRow("unknown format") << unknown << 16;
    }
    void refusesDescriptionsThatDoNotMatchTheData()
    {
        QFETCH(const QVariantMap, details);
        QFETCH(const int, bytes);
        QVERIFY(imageOfCapture(details, QByteArray(bytes, '\0')).isNull());
    }

    void neverOverwrites()
    {
        const QTemporaryDir folder;
        QImage image(2, 2, QImage::Format_RGB32);
        image.fill(Qt::red);
        const QDateTime time(QDate(2026, 12, 22), QTime(18, 5, 9));
        const QString first = saveScreenshot(image, folder.path(), time);
        const QString second = saveScreenshot(image, folder.path(), time);
        QCOMPARE_NE(first, second);
        QCOMPARE(QDir(folder.path()).entryList(QDir::Files).size(), 2);
        QCOMPARE(QImage(second).pixelColor(1, 1), QColor(Qt::red));
        QVERIFY(first.contains("2026-12-22"_L1));
    }

    void reportsAFolderThatCannotBeWritten()
    {
        const QImage image(2, 2, QImage::Format_RGB32);
        QCOMPARE(saveScreenshot(image, u"/nonexistent/folder"_s, QDateTime::currentDateTime()), QString());
    }
};

QTEST_GUILESS_MAIN(ScreenshotFileTest)
#include "tst_screenshot_file.moc"
