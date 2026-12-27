#include "input_region.h"

#include <QTest>

using orla::proof::InputRegion;

class InputRegionTest : public QObject
{
    Q_OBJECT

private slots:
    void masksOnlyTheGivenRects()
    {
        QQuickWindow window;
        InputRegion region;
        region.setRects({QRect(0, 0, 10, 10), QRect(50, 0, 10, 10)});
        region.setWindow(&window);

        QVERIFY(window.mask().contains(QPoint(5, 5)));
        QVERIFY(!window.mask().contains(QPoint(30, 5)));
        QVERIFY(window.mask().contains(QPoint(55, 5)));
    }

    void followsRectChanges()
    {
        QQuickWindow window;
        InputRegion region;
        region.setWindow(&window);
        region.setRects({QRect(0, 0, 10, 10)});
        region.setRects({QRect(20, 0, 10, 10)});

        QVERIFY(!window.mask().contains(QPoint(5, 5)));
        QVERIFY(window.mask().contains(QPoint(25, 5)));
    }

    void survivesWindowDestruction()
    {
        InputRegion region;
        {
            QQuickWindow window;
            region.setWindow(&window);
        }
        region.setRects({QRect(0, 0, 10, 10)});
        QCOMPARE(region.window(), nullptr);
    }
};

QTEST_MAIN(InputRegionTest)

#include "tst_input_region.moc"
