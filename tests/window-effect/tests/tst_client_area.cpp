#include "client_area.h"

#include <QTest>

using orla::proof::clientAreaInImage;
using orla::proof::lineWidth;

class TestClientArea : public QObject
{
    Q_OBJECT

private slots:
    void placesClientInsideShadowedImage_data()
    {
        QTest::addColumn<qreal>("scale");
        QTest::addColumn<QVector4D>("expected");
        // The reference window, whose shadow reaches 120, 92, 120 and 148 px outside the frame.
        QTest::newRow("1x") << 1.0 << QVector4D(126, 154, 854, 566);
        QTest::newRow("1.5x") << 1.5 << QVector4D(189, 231, 1281, 849);
    }

    void placesClientInsideShadowedImage()
    {
        QFETCH(const qreal, scale);
        QFETCH(const QVector4D, expected);
        QCOMPARE(clientAreaInImage({170, 71, 980, 700}, {290, 163}, {6, 42, 728, 412}, scale), expected);
    }

    // KWin rounds the window and the client inside it to device pixels one after the other.
    void followsTheRoundingOfKWin_data()
    {
        QTest::addColumn<QRectF>("image");
        QTest::addColumn<QPointF>("position");
        QTest::newRow("window on a pixel") << QRectF(-20, -12, 980, 700) << QPointF(100, 80);
        QTest::newRow("window between pixels") << QRectF(-19.2, -12, 980, 700) << QPointF(101, 80);
    }

    void followsTheRoundingOfKWin()
    {
        QFETCH(const QRectF, image);
        QFETCH(const QPointF, position);
        QCOMPARE(clientAreaInImage(image, position, {6, 42, 728, 412}, 1.25), QVector4D(158, 192, 1068, 707));
    }

    // The line of the frame around the client is 1 px in the prototype, drawn like a browser does.
    void lineHasWholeDevicePixels()
    {
        QCOMPARE(lineWidth(1), 1.0f);
        QCOMPARE(lineWidth(1.25), 1.0f);
        QCOMPARE(lineWidth(1.5), 1.0f);
        QCOMPARE(lineWidth(2), 2.0f);
    }
};

QTEST_APPLESS_MAIN(TestClientArea)
#include "tst_client_area.moc"
