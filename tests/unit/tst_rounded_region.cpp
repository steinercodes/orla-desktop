#include "rounded_region.h"

#include <QTest>

#include <algorithm>
#include <cmath>

using Orla::roundedRegion;

class RoundedRegionTest : public QObject
{
    Q_OBJECT

private slots:
    void nothingWithoutShapes()
    {
        QVERIFY(roundedRegion({}, 13).isEmpty());
        QVERIFY(roundedRegion({QRect()}, 13).isEmpty());
    }

    void zeroRadiusIsTheRectangle()
    {
        QCOMPARE(roundedRegion({{3, 4, 50, 20}}, 0), QRegion(3, 4, 50, 20));
    }

    void containsExactlyThePixelsWithCentersInside_data()
    {
        QTest::addColumn<QRect>("shape");
        QTest::addColumn<int>("radius");
        QTest::addColumn<int>("effectiveRadius");
        QTest::addColumn<double>("scale");
        QTest::newRow("island") << QRect(8, 7, 272, 36) << 13 << 13 << 1.0;
        QTest::newRow("dock") << QRect(0, 0, 584, 66) << 22 << 22 << 1.0;
        QTest::newRow("radius larger than the shape") << QRect(5, 5, 60, 20) << 40 << 10 << 1.0;
        QTest::newRow("odd height") << QRect(0, 0, 41, 21) << 40 << 10 << 1.0;
        QTest::newRow("island at 125%") << QRect(8, 7, 272, 36) << 13 << 13 << 1.25;
        QTest::newRow("dock at 150%") << QRect(0, 0, 584, 66) << 22 << 22 << 1.5;
        QTest::newRow("dock at 200%") << QRect(0, 0, 584, 66) << 22 << 22 << 2.0;
    }

    void containsExactlyThePixelsWithCentersInside()
    {
        QFETCH(QRect, shape);
        QFETCH(int, radius);
        QFETCH(int, effectiveRadius);
        QFETCH(double, scale);
        const QRegion region = roundedRegion({shape}, radius, scale);
        // Half a device pixel inside the outer corner of each logical pixel.
        const double sample = 0.5 - 0.5 / scale;
        const QRectF bounds(shape);
        const double r = effectiveRadius;
        for (int y = shape.top() - 2; y <= shape.bottom() + 2; ++y) {
            for (int x = shape.left() - 2; x <= shape.right() + 2; ++x) {
                const QPointF center(x + 0.5, y + 0.5);
                const double dx = std::max(bounds.left() + r - center.x(), center.x() - (bounds.right() - r));
                const double dy = std::max(bounds.top() + r - center.y(), center.y() - (bounds.bottom() - r));
                const bool inside =
                    bounds.contains(center) && (dx <= 0 || dy <= 0 || std::hypot(dx + sample, dy + sample) <= r);
                if (region.contains(QPoint(x, y)) != inside) {
                    QFAIL(qPrintable(QStringLiteral("Wrong pixel %1,%2").arg(x).arg(y)));
                }
            }
        }
    }

    void rejectsScalesThatMakeNoSense()
    {
        // A window without a screen may report anything; the region must stay the one of 100%.
        QCOMPARE(roundedRegion({{0, 0, 60, 40}}, 13, 0), roundedRegion({{0, 0, 60, 40}}, 13, 1));
    }

    void separateShapesStaySeparate()
    {
        const QRegion region = roundedRegion({{8, 7, 100, 36}, {200, 7, 100, 36}}, 13);
        QVERIFY(region.contains(QPoint(50, 20)));
        QVERIFY(region.contains(QPoint(250, 20)));
        QVERIFY(!region.intersects(QRect(108, 0, 92, 50)));
    }
};

QTEST_APPLESS_MAIN(RoundedRegionTest)

#include "tst_rounded_region.moc"
