#include "frame_shadow.h"

#include <QTest>

using namespace orla::proof;

class FrameShadowTest : public QObject
{
    Q_OBJECT

private slots:
    void isAValidNinePatch_data()
    {
        QTest::addColumn<bool>("active");
        QTest::newRow("active") << true;
        QTest::newRow("inactive") << false;
    }

    void isAValidNinePatch()
    {
        QFETCH(bool, active);
        const FrameShadow shadow = frameShadow(active);
        const QRect window = shadow.image.rect().marginsRemoved(shadow.padding.toMargins());
        QVERIFY(QRectF(window).contains(shadow.stretchable));

        // Nothing under the window, which is translucent.
        QCOMPARE(shadow.image.pixelColor(window.center()).alpha(), 0);
        QCOMPARE(shadow.image.pixelColor(window.center().x(), window.top()).alpha(), 0);
        QCOMPARE(shadow.image.pixelColor(window.left() + 6, window.top() + 6).alpha(), 0);

        // Fades out before the image ends, and is stronger below because of the offset.
        for (const QPoint corner : {shadow.image.rect().topLeft(), shadow.image.rect().bottomRight()}) {
            QCOMPARE(shadow.image.pixelColor(corner).alpha(), 0);
        }
        QVERIFY(shadow.image.pixelColor(window.center().x(), 0).alpha() <= 1);
        QVERIFY(shadow.image.pixelColor(0, window.center().y()).alpha() <= 1);
        const int below = shadow.image.pixelColor(window.center().x(), window.bottom() + 12).alpha();
        const int above = shadow.image.pixelColor(window.center().x(), window.top() - 12).alpha();
        QVERIFY2(below > above, qPrintable(QStringLiteral("%1 <= %2").arg(below).arg(above)));

        // Stretching repeats the middle, so its neighbours must be equal.
        const int middle = window.center().x();
        for (const int y : {window.top() - 5, window.bottom() + 5}) {
            QVERIFY(std::abs(shadow.image.pixelColor(middle, y).alpha() - shadow.image.pixelColor(middle + 8, y).alpha()) <= 1);
        }
    }
};

QTEST_APPLESS_MAIN(FrameShadowTest)

#include "tst_frame_shadow.moc"
