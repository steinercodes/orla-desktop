#include "window_place.h"

#include <QTest>

using namespace std::chrono_literals;
using namespace Qt::StringLiterals;

namespace Orla
{
// Spec 0015: what the effect inside of the compositor accepts.
class WindowPlaceTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void reads();
    void refuses_data();
    void refuses();
    void smoothsSmallWindows();
};

void WindowPlaceTest::reads()
{
    const QUuid id = QUuid::createUuid();
    const auto read =
        readWindowPlaces(uR"({"duration": 340, "windows": {"%1": [-12.5, 40, 0.25]}})"_s.arg(id.toString()));
    QVERIFY(read.has_value());
    const WindowPlaces places = read.value_or(WindowPlaces{});
    QCOMPARE(places.duration, 340ms);
    QCOMPARE(places.places.size(), 1);
    QCOMPARE(places.places.value(id), (WindowPlace{.center = {-12.5, 40}, .scale = 0.25}));
    // An overview without windows.
    const auto empty = readWindowPlaces(uR"({"duration": 0, "windows": {}})"_s);
    QVERIFY(empty && empty->places.isEmpty());
}

void WindowPlaceTest::refuses_data()
{
    QTest::addColumn<QString>("text");
    const QString one = uR"({"duration": 0, "windows": {"{00000000-0000-0000-0000-000000000001}": %1}})"_s;
    QTest::newRow("nothing") << QString();
    QTest::newRow("not an object") << u"[]"_s;
    QTest::newRow("no windows") << uR"({"duration": 0})"_s;
    QTest::newRow("no duration") << uR"({"windows": {}})"_s;
    QTest::newRow("negative duration") << uR"({"duration": -1, "windows": {}})"_s;
    QTest::newRow("endless") << uR"({"duration": 2001, "windows": {}})"_s;
    QTest::newRow("unknown id") << uR"({"duration": 0, "windows": {"first": [1, 1, 1]}})"_s;
    QTest::newRow("two numbers") << one.arg(u"[1, 1]"_s);
    QTest::newRow("text") << one.arg(uR"([1, "1", 1])"_s);
    QTest::newRow("too far") << one.arg(u"[1, 1e9, 1]"_s);
    QTest::newRow("too small") << one.arg(u"[1, 1, 0]"_s);
    QTest::newRow("bigger than the window") << one.arg(u"[1, 1, 1.5]"_s);
    QTest::newRow("too long") << one.arg(QString(300'000, u' ') + u"[1, 1, 1]"_s);
}

void WindowPlaceTest::refuses()
{
    QFETCH(const QString, text);
    QVERIFY(!readWindowPlaces(text));
}

void WindowPlaceTest::smoothsSmallWindows()
{
    QCOMPARE(samplesFor(1), 1);
    QCOMPARE(samplesFor(0.5), 1);
    QCOMPARE(samplesFor(0.28), 2);
    QCOMPARE(samplesFor(0.2), 3);
    // Never without a limit, because this is for each pixel.
    QCOMPARE(samplesFor(0.01), 6);
}
} // namespace Orla

QTEST_APPLESS_MAIN(Orla::WindowPlaceTest)

#include "tst_window_place.moc"
