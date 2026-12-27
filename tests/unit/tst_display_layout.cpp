#include "display_layout.h"

#include <QRandomGenerator>
#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

class DisplayLayoutTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void keepsWhatFits();
    void closesGapsAndSeparates();
    void givesWayToAnotherSize();
    void placesBeside_data();
    void placesBeside();
    void goesBetweenTwo();
    void tellsTheRelation();
    void manyMonitors();
    void withoutMonitors();

private:
    static QRect areaOf(const QList<DisplayPlace> &places, const QString &id)
    {
        return std::ranges::find(places, id, &DisplayPlace::id)->area;
    }
};

void DisplayLayoutTest::keepsWhatFits()
{
    const QList<DisplayPlace> places{{.id = u"A"_s, .area = {0, 0, 1920, 1080}},
                                     {.id = u"B"_s, .area = {1920, 200, 1280, 720}}};
    QCOMPARE(gathered(places), places);
}

void DisplayLayoutTest::closesGapsAndSeparates()
{
    const QList<DisplayPlace> apart{{.id = u"A"_s, .area = {100, 50, 1920, 1080}},
                                    {.id = u"B"_s, .area = {2500, 50, 1280, 720}}};
    QCOMPARE(areaOf(gathered(apart), u"A"_s), QRect(0, 0, 1920, 1080));
    QCOMPARE(areaOf(gathered(apart), u"B"_s), QRect(1920, 0, 1280, 720));

    // Two in the same place, as after a monitor arrives.
    const QList<DisplayPlace> together{{.id = u"A"_s, .area = {0, 0, 1920, 1080}},
                                       {.id = u"B"_s, .area = {0, 0, 1280, 720}}};
    QVERIFY(!areaOf(gathered(together), u"A"_s).intersects(areaOf(gathered(together), u"B"_s)));
}

void DisplayLayoutTest::givesWayToAnotherSize()
{
    const QList<DisplayPlace> places{{.id = u"A"_s, .area = {0, 0, 3840, 2160}},
                                     {.id = u"B"_s, .area = {3840, 0, 1920, 1080}},
                                     {.id = u"C"_s, .area = {5760, 0, 1920, 1080}}};
    const QList<DisplayPlace> next = resized(places, u"A"_s, {1920, 1080});
    QCOMPARE(areaOf(next, u"A"_s), QRect(0, 0, 1920, 1080));
    QCOMPARE(areaOf(next, u"B"_s), QRect(1920, 0, 1920, 1080));
    QCOMPARE(areaOf(next, u"C"_s), QRect(3840, 0, 1920, 1080));
    QCOMPARE(resized(places, u"Z"_s, {1, 1}), places);
}

void DisplayLayoutTest::placesBeside_data()
{
    QTest::addColumn<int>("side");
    QTest::addColumn<QRect>("moved");
    QTest::addColumn<QRect>("other");
    QTest::newRow("right") << int(DisplaySide::Right) << QRect(1920, 0, 1280, 720) << QRect(0, 0, 1920, 1080);
    QTest::newRow("left") << int(DisplaySide::Left) << QRect(0, 0, 1280, 720) << QRect(1280, 0, 1920, 1080);
    QTest::newRow("above") << int(DisplaySide::Above) << QRect(0, 0, 1280, 720) << QRect(0, 720, 1920, 1080);
    QTest::newRow("below") << int(DisplaySide::Below) << QRect(0, 1080, 1280, 720) << QRect(0, 0, 1920, 1080);
}

void DisplayLayoutTest::placesBeside()
{
    QFETCH(int, side);
    QFETCH(QRect, moved);
    QFETCH(QRect, other);
    for (const QPoint before : {QPoint(1920, 300), QPoint(-1280, 0), QPoint(500, 1080)}) {
        const QList<DisplayPlace> places{{.id = u"A"_s, .area = {0, 0, 1920, 1080}},
                                         {.id = u"B"_s, .area = {before, QSize(1280, 720)}}};
        const QList<DisplayPlace> next = placedBeside(places, u"B"_s, u"A"_s, DisplaySide(side));
        QCOMPARE(areaOf(next, u"B"_s), moved);
        QCOMPARE(areaOf(next, u"A"_s), other);
        QCOMPARE(relationOf(next, u"B"_s), (DisplayRelation{.other = u"A"_s, .side = DisplaySide(side)}));
    }
}

void DisplayLayoutTest::goesBetweenTwo()
{
    const QList<DisplayPlace> places{{.id = u"A"_s, .area = {0, 0, 1000, 1000}},
                                     {.id = u"B"_s, .area = {1000, 0, 1000, 1000}},
                                     {.id = u"C"_s, .area = {2000, 0, 1000, 1000}}};
    const QList<DisplayPlace> next = placedBeside(places, u"C"_s, u"A"_s, DisplaySide::Right);
    QCOMPARE(areaOf(next, u"A"_s).x(), 0);
    QCOMPARE(areaOf(next, u"C"_s).x(), 1000);
    QCOMPARE(areaOf(next, u"B"_s).x(), 2000);
}

void DisplayLayoutTest::tellsTheRelation()
{
    const QList<DisplayPlace> places{{.id = u"A"_s, .area = {0, 0, 1920, 1080}},
                                     {.id = u"B"_s, .area = {1920, 0, 1920, 1080}},
                                     {.id = u"C"_s, .area = {1800, 1080, 1920, 1080}}};
    QCOMPARE(relationOf(places, u"A"_s), (DisplayRelation{.other = u"B"_s, .side = DisplaySide::Left}));
    // It touches both, and B more.
    QCOMPARE(relationOf(places, u"C"_s), (DisplayRelation{.other = u"B"_s, .side = DisplaySide::Below}));
    QCOMPARE(relationOf({places.first()}, u"A"_s).other, QString());
    QCOMPARE(relationOf(places, u"Z"_s).other, QString());
}

// Whatever the person does, the pointer reaches every monitor and no two are at the same place.
void DisplayLayoutTest::manyMonitors()
{
    QRandomGenerator random(20'261'223);
    const QList<QSize> sizes{{1920, 1080}, {1080, 1920}, {2560, 1440}, {1280, 720}, {3072, 1728}, {1536, 864}};
    for (int round = 0; round < 400; ++round) {
        QList<DisplayPlace> places;
        const int count = random.bounded(1, 6);
        for (int i = 0; i < count; ++i) {
            const QPoint corner(random.bounded(-4000, 4000), random.bounded(-4000, 4000));
            places.append({.id = QString::number(i), .area = {corner, sizes[random.bounded(sizes.size())]}});
        }
        places = gathered(places);
        for (int step = 0; step < 4; ++step) {
            const QString one = QString::number(random.bounded(count));
            const QString other = QString::number(random.bounded(count));
            places = random.bounded(2) ? resized(places, one, sizes[random.bounded(sizes.size())])
                                       : placedBeside(places, one, other, DisplaySide(random.bounded(4)));
            QRect all;
            QSet<qsizetype> reached{0};
            for (qsizetype turn = 0; turn < places.size(); ++turn) {
                all |= places[turn].area;
                for (qsizetype i = 0; i < places.size(); ++i) {
                    for (qsizetype j = 0; j < places.size(); ++j) {
                        QVERIFY(i == j || !places[i].area.intersects(places[j].area));
                        if (reached.contains(i) &&
                            relationOf({places[i], places[j]}, places[j].id).other == places[i].id) {
                            reached.insert(j);
                        }
                    }
                }
            }
            QCOMPARE(reached.size(), places.size());
            QCOMPARE(all.topLeft(), QPoint(0, 0));
        }
    }
}

void DisplayLayoutTest::withoutMonitors()
{
    QCOMPARE(gathered({}), QList<DisplayPlace>());
}

QTEST_GUILESS_MAIN(DisplayLayoutTest)

#include "tst_display_layout.moc"
