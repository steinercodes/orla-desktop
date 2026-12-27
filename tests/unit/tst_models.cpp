#include "clock.h"
#include "item_model.h"
#include "output_model.h"

#include <QAbstractItemModelTester>
#include <QRandomGenerator>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;
using Orla::Output;

namespace
{
struct Item {
    QString id{};
    int value = 0;

    bool operator==(const Item &) const = default;
};
} // namespace

Q_DECLARE_METATYPE(Item)

// The lists behind the monitors, the dock and the virtual desktops, and the clock.
class ModelsTest : public QObject
{
    Q_OBJECT

private slots:
    void listReachesAnyOther()
    {
        Orla::ItemModel<Item> model;
        const QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QRandomGenerator random(1);
        for (int turn = 0; turn < 500; ++turn) {
            QList<Item> next;
            for (int number = 0; number < 8; ++number) {
                if (random.bounded(2) == 0) {
                    next.insert(random.bounded(next.size() + 1), {QString::number(number), random.bounded(3)});
                }
            }
            model.setItems(next);
            QCOMPARE(model.items(), next);
        }
    }
    void listOnlyTouchesWhatChanged()
    {
        Orla::ItemModel<Item> model;
        model.setItems({{u"a"_s, 1}, {u"b"_s, 1}, {u"c"_s, 1}});
        const QSignalSpy added(&model, &QAbstractItemModel::rowsInserted);
        const QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);
        const QSignalSpy moved(&model, &QAbstractItemModel::rowsMoved);
        const QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        model.setItems(model.items());
        QCOMPARE(added.count() + removed.count() + moved.count() + changed.count(), 0);
        model.setItems({{u"a"_s, 1}, {u"b"_s, 2}, {u"c"_s, 1}});
        QCOMPARE(changed.count(), 1);
        QCOMPARE(changed.at(0).at(0).toModelIndex().row(), 1);
        model.setItems({{u"b"_s, 2}, {u"c"_s, 1}, {u"d"_s, 1}});
        QCOMPARE(removed.count(), 1);
        QCOMPARE(added.count(), 1);
        QCOMPARE(moved.count() + changed.count(), 1);
    }

    void monitorsStayWhileOthersComeAndGo()
    {
        Orla::OutputModel model;
        const QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        const Output first{u"DP-1"_s, {0, 0, 1920, 1080}};
        const Output second{u"HDMI-1"_s, {1920, 0, 1440, 900}};
        model.setOutputs({first, second, {QString(), {}}});
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(primary(model), QStringList{u"DP-1"_s}); // Until the compositor tells it.
        model.setPrimary(u"HDMI-1"_s);
        QCOMPARE(primary(model), QStringList{u"HDMI-1"_s});

        const QSignalSpy reset(&model, &QAbstractItemModel::modelReset);
        const QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);
        model.setOutputs({first});
        QCOMPARE(removed.count(), 1);
        QCOMPARE(primary(model), QStringList{u"DP-1"_s});
        model.setOutputs({});
        QCOMPARE(model.rowCount(), 0);
        // The primary one is still known when it comes back.
        model.setOutputs({first, second});
        QCOMPARE(primary(model), QStringList{u"HDMI-1"_s});
        QCOMPARE(model.data(model.index(1), Orla::OutputModel::Geometry).toRect(), second.geometry);
        QCOMPARE(reset.count(), 0);
    }

    void clockWritesLikeTheDesign()
    {
        Orla::Clock clock;
        clock.setNow(QDateTime(QDate(2026, 12, 22), QTime(9, 41, 5)));
        QCOMPARE(clock.time(), u"09:41"_s);
        QCOMPARE(clock.weekday(), u"Terça-feira"_s);
        QCOMPARE(clock.longDate(), u"22 de dezembro de 2026"_s);
        QCOMPARE(clock.shortDate(), u"ter, 22 de dez"_s);
        QCOMPARE(clock.tinyDate(), u"22/12"_s);
        clock.setSeconds(true);
        QCOMPARE(clock.time(), u"09:41:05"_s);
        QVERIFY(clock.setProperty("hours24", false));
        QCOMPARE(clock.time(), u"9:41:05 AM"_s);
        clock.setSeconds(false);
        QCOMPARE(clock.time(), u"9:41 AM"_s);
        clock.setNow(QDateTime(QDate(2026, 3, 1), QTime(0, 5)));
        QCOMPARE(clock.time(), u"12:05 AM"_s);
        QCOMPARE(clock.shortDate(), u"dom, 1 de mar"_s);
        QCOMPARE(clock.weekday(), u"Domingo"_s);
    }
    void clockWakesUpWithEachSecond()
    {
        Orla::Clock clock;
        clock.setSeconds(true);
        QSignalSpy changed(&clock, &Orla::Clock::changed);
        QVERIFY(changed.wait(1500));
        QVERIFY(changed.wait(1500));
        // Right after the second starts, and not at any point of it.
        QVERIFY2(QTime::currentTime().msec() < 100, qPrintable(QTime::currentTime().toString(u"ss.zzz"_s)));
        QCOMPARE(clock.time(), QTime::currentTime().toString(u"HH:mm:ss"_s));
    }

private:
    static QStringList primary(const Orla::OutputModel &model)
    {
        QStringList result;
        for (int row = 0; row < model.rowCount(); ++row) {
            const QModelIndex index = model.index(row);
            if (model.data(index, Orla::OutputModel::Primary).toBool()) {
                result.append(model.data(index, Orla::OutputModel::Name).toString());
            }
        }
        return result;
    }
};

QTEST_GUILESS_MAIN(ModelsTest)

#include "tst_models.moc"
