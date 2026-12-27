#include "frame_layout.h"

#include <QTest>

using namespace orla::proof;

class FrameLayoutTest : public QObject
{
    Q_OBJECT

private slots:
    void matchesTheApprovedTerminalWindow()
    {
        // referencias/32-app-terminal.jpg: the window is 740 x 460 at 290,163.
        const FrameLayout layout = frameLayout({740, 460});
        QCOMPARE(layout.borders, QMarginsF(6, 42, 6, 6));
        QCOMPARE(layout.titleBar, QRectF(0, 0, 740, 42));
        QCOMPARE(layout.icon, QRectF(13, 10.5, 21, 21));
        QCOMPARE(layout.capsule, QRectF(635, 7, 98, 28));
        QCOMPARE(layout.minimize, QRectF(637, 9, 30, 24));
        QCOMPARE(layout.maximize, QRectF(669, 9, 30, 24));
        QCOMPARE(layout.close, QRectF(701, 9, 30, 24));
        QCOMPARE(layout.caption, QRectF(43, 0, 583, 42));
    }

    void edgesLieOnDevicePixels_data()
    {
        QTest::addColumn<QSizeF>("size");
        QTest::addColumn<qreal>("scale");
        QTest::addColumn<QRectF>("frame");
        QTest::addColumn<QRectF>("content");
        QTest::addColumn<qreal>("line");
        // Expected values in device pixels.
        QTest::newRow("100%") << QSizeF(740, 460) << 1.0 << QRectF(0, 0, 740, 460) << QRectF(6, 42, 728, 412) << 1.0;
        QTest::newRow("125%") << QSizeF(740, 460) << 1.25 << QRectF(0, 0, 925, 575) << QRectF(8, 53, 910, 515) << 1.0;
        QTest::newRow("125%, odd size") << QSizeF(742, 461) << 1.25 << QRectF(0, 0, 928, 576)
                                        << QRectF(8, 53, 913, 516) << 1.0;
        QTest::newRow("150%") << QSizeF(740, 460) << 1.5 << QRectF(0, 0, 1110, 690) << QRectF(9, 63, 1092, 618) << 1.0;
        QTest::newRow("200%") << QSizeF(740, 460) << 2.0 << QRectF(0, 0, 1480, 920) << QRectF(12, 84, 1456, 824) << 2.0;
    }

    void edgesLieOnDevicePixels()
    {
        QFETCH(QSizeF, size);
        QFETCH(qreal, scale);
        QFETCH(QRectF, frame);
        QFETCH(QRectF, content);
        QFETCH(qreal, line);
        const FrameEdges edges = frameEdges(size, scale);
        const auto pixels = [scale](const QRectF &area) { return QRectF(area.topLeft() * scale, area.size() * scale); };
        QCOMPARE(pixels(edges.frame), frame);
        QCOMPARE(pixels(edges.content), content);
        QCOMPARE(edges.line * scale, line);
    }

    void captionNeverGetsNegativeWidth()
    {
        const FrameLayout layout = frameLayout({120, 80});
        QCOMPARE(layout.caption.width(), 0.0);
        QVERIFY(layout.capsule.right() <= 120);
    }
};

QTEST_APPLESS_MAIN(FrameLayoutTest)

#include "tst_frame_layout.moc"
