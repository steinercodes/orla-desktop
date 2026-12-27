#include "shell_layout.h"

#include <QTest>

using orla::proof::islandsLayout;
using orla::proof::ShellLayout;

class ShellLayoutTest : public QObject
{
    Q_OBJECT

private slots:
    // Expected values come from running O.L() by hand and from capture 03, not from the implementation.
    void matchesPrototype_data()
    {
        QTest::addColumn<QSize>("screen");
        QTest::addColumn<QRect>("middleIsland");
        QTest::addColumn<QRect>("rightIsland");
        QTest::addColumn<QRect>("dock");
        QTest::addColumn<QRect>("workArea");

        QTest::newRow("1440x900") << QSize(1440, 900) << QRect(640, 7, 160, 36) << QRect(1148, 7, 284, 36)
                                  << QRect(428, 824, 584, 66) << QRect(8, 51, 1424, 763);
        QTest::newRow("1280x800") << QSize(1280, 800) << QRect(560, 7, 160, 36) << QRect(988, 7, 284, 36)
                                  << QRect(348, 724, 584, 66) << QRect(8, 51, 1264, 663);
    }

    void matchesPrototype()
    {
        QFETCH(QSize, screen);
        const ShellLayout layout = islandsLayout(screen);
        QCOMPARE(layout.leftIsland, QRect(8, 7, 272, 36));
        QTEST(layout.middleIsland, "middleIsland");
        QTEST(layout.rightIsland, "rightIsland");
        QTEST(layout.dock, "dock");
        QTEST(layout.workArea, "workArea");
    }

    void zonesAddUpToWorkArea()
    {
        const QSize screen(1440, 900);
        const ShellLayout layout = islandsLayout(screen);
        const QRect available = QRect({}, screen)
                                    .adjusted(layout.sideZone, layout.barZone, -layout.sideZone,
                                              -(layout.dockZone + layout.dockEdgeMargin));
        QCOMPARE(available, layout.workArea);
    }
};

QTEST_APPLESS_MAIN(ShellLayoutTest)

#include "tst_shell_layout.moc"
