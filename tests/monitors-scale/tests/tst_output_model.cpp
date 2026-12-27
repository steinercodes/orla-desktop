#include "output_model.h"

#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;
using orla::proof::OutputModel;

class TestOutputModel : public QObject
{
    Q_OBJECT

private slots:
    void followsOutputsWithoutTouchingTheOthers()
    {
        OutputModel model;
        QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);
        QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);
        QSignalSpy reset(&model, &QAbstractItemModel::modelReset);

        model.setOutputs({u"A"_s, u"B"_s});
        QCOMPARE(names(model), QStringList({u"A"_s, u"B"_s}));
        QCOMPARE(inserted.size(), 2);

        // A surface set that is rebuilt would blink on a screen that did not change.
        model.setOutputs({u"B"_s});
        QCOMPARE(names(model), QStringList({u"B"_s}));
        QCOMPARE(inserted.size(), 2);
        QCOMPARE(removed.size(), 1);

        model.setOutputs({u"B"_s, u"A"_s});
        QCOMPARE(names(model), QStringList({u"B"_s, u"A"_s}));
        model.setOutputs({u"A"_s, u"B"_s});
        QCOMPARE(inserted.size(), 3);
        QCOMPARE(removed.size(), 1);
        QCOMPARE(reset.size(), 0);
    }

    // Qt keeps a nameless screen while no output exists.
    void ignoresThePlaceholderScreen()
    {
        OutputModel model;
        model.setOutputs({QString()});
        QCOMPARE(model.rowCount(), 0);
    }

    void onlyOneOutputIsPrimary()
    {
        OutputModel model;
        model.setOutputs({u"A"_s, u"B"_s});
        QCOMPARE(primaries(model), QStringList());
        model.setPrimary(u"B"_s);
        QCOMPARE(primaries(model), QStringList({u"B"_s}));
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        model.setPrimary(u"B"_s);
        QCOMPARE(changed.size(), 0);
        model.setPrimary(u"A"_s);
        QCOMPARE(primaries(model), QStringList({u"A"_s}));
    }

    // The primary may be announced before its screen exists, or after the old one left.
    void primaryMayArriveBeforeItsOutput()
    {
        OutputModel model;
        model.setPrimary(u"B"_s);
        model.setOutputs({u"A"_s});
        QCOMPARE(primaries(model), QStringList());
        model.setOutputs({u"A"_s, u"B"_s});
        QCOMPARE(primaries(model), QStringList({u"B"_s}));
    }

private:
    static QStringList names(const OutputModel &model)
    {
        QStringList result;
        for (int row = 0; row < model.rowCount(); ++row) {
            result.append(model.index(row).data(OutputModel::NameRole).toString());
        }
        return result;
    }

    static QStringList primaries(const OutputModel &model)
    {
        QStringList result;
        for (int row = 0; row < model.rowCount(); ++row) {
            if (model.index(row).data(OutputModel::PrimaryRole).toBool()) {
                result.append(model.index(row).data(OutputModel::NameRole).toString());
            }
        }
        return result;
    }
};

QTEST_GUILESS_MAIN(TestOutputModel)
#include "tst_output_model.moc"
