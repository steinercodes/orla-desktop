#include "frame_style.h"

#include <QTest>

using namespace orla::proof;

class FrameStyleTest : public QObject
{
    Q_OBJECT

private slots:
    void glassOnlyWhileActiveAndAvailable()
    {
        const QColor active = frameStyle(true, .62).frame;
        QCOMPARE(active.name(), QStringLiteral("#e8f0f0"));
        QVERIFY(std::abs(active.alphaF() - .7148F) < .005F);
        QVERIFY(std::abs(frameStyle(false, .62).frame.alphaF() - .97F) < .005F);
        QCOMPARE(frameStyle(true, 0).frame, QColor(0xe6, 0xee, 0xee));
        QCOMPARE(frameStyle(false, 0).frame, QColor(0xe6, 0xee, 0xee));
    }

    void captionFadesWhenInactive()
    {
        QCOMPARE(frameStyle(true, .62).caption, QColor(0x10, 0x27, 0x2c));
        QCOMPARE(frameStyle(false, .62).caption, QColor(0x5a, 0x6f, 0x74));
    }
};

QTEST_APPLESS_MAIN(FrameStyleTest)

#include "tst_frame_style.moc"
