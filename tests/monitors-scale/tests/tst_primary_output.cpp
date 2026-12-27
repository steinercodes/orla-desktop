#include "primary_output.h"

#include <QTest>

using namespace Qt::StringLiterals;
using orla::proof::OutputState;
using orla::proof::primaryOutput;

class TestPrimaryOutput : public QObject
{
    Q_OBJECT

private slots:
    void lowestPriorityWins()
    {
        QCOMPARE(primaryOutput({{u"A"_s, true, 2}, {u"B"_s, true, 1}}), u"B"_s);
    }

    // KWin numbers new outputs from 0, which libkscreen reads as disabled.
    void priorityZeroIsTheFirst()
    {
        QCOMPARE(primaryOutput({{u"A"_s, true, 1}, {u"B"_s, true, 0}}), u"B"_s);
    }

    void disabledOutputsDoNotCount()
    {
        QCOMPARE(primaryOutput({{u"A"_s, false, 0}, {u"B"_s, true, 3}}), u"B"_s);
        QCOMPARE(primaryOutput({{u"A"_s, false, 1}}), QString());
        QCOMPARE(primaryOutput({}), QString());
    }
};

QTEST_APPLESS_MAIN(TestPrimaryOutput)
#include "tst_primary_output.moc"
